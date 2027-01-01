#include "UdkFolder.hpp"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "EngineIni.hpp"

const QString UdkFolder::PACKAGE = "RLMMEditor";

namespace {

const char* const SCRIPTS = "UDKGame/Script";
const char* const SOURCES = "Development/Src";
const char* const BACKUPS = "Development/UdkExpanderBackup";
const char* const INI = "UDKGame/Config/DefaultEngine.ini";
const char* const USER_SETTINGS = "UDKGame/Config/UDKEditorUserSettings.ini";

QByteArray readFile(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeFile(const QString& path, const QByteArray& content) {
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size() && file.commit();
}

// Git changes the line ends of text files, so they depend on who has built the plugin
QByteArray withoutLineEnds(QByteArray text) {
    return text.replace("\r\n", "\n").trimmed();
}

QString couldNot(const QString& what, const QString& path) {
    return QString("Could not %1 %2").arg(what, QDir::toNativeSeparators(path));
}

}

UdkFolder::UdkFolder(const QString& path) :
    mDir(path)
{
}

QString UdkFolder::problem() const {
    if (mDir.path().isEmpty() || mDir.path() == "." || !mDir.exists()) {
        return "Select the UDK installation folder";
    }
    for (const char* const path : { SOURCES, INI }) {
        if (!mDir.exists(path)) {
            return "Invalid UDK folder. Not found: " + QDir::toNativeSeparators(path);
        }
    }
    return {};
}

// Not UDK.exe, because only UDK.com writes to its output what happens.
QString UdkFolder::compiler() const {
    for (const char* const path : { "Binaries/Win64/UDK.com", "Binaries/Win32/UDK.com" }) {
        if (mDir.exists(path)) {
            return mDir.absoluteFilePath(path);
        }
    }
    return {};
}

// Not DefaultEditorUserSettings.ini: if that changes, UDK creates this file again, without the user's other settings.
QByteArray UdkFolder::readUserSettings() const {
    return readFile(mDir.filePath(USER_SETTINGS));
}

QString UdkFolder::writeUserSettings(const QByteArray& content) const {
    const QString path = mDir.filePath(USER_SETTINGS);
    return writeFile(path, content) ? QString() : couldNot("write", path) + ". Verify that the file is not read-only";
}

QDir UdkFolder::classes() const {
    return QDir(mDir.filePath(QString(SOURCES) + "/" + PACKAGE + "/Classes"));
}

QString UdkFolder::compiledPath() const {
    return mDir.filePath(QString(SCRIPTS) + "/" + PACKAGE + ".u");
}

QByteArray UdkFolder::readIni() const {
    return readFile(mDir.filePath(INI));
}

UdkFolder::ScriptState UdkFolder::state(const ToolScript& script) const {
    const QString path = classes().filePath(script.name + ".uc");
    if (!QFile::exists(path)) {
        return ScriptState::NotInstalled;
    }
    const bool isSame = !script.path.isEmpty() && withoutLineEnds(readFile(path)) == withoutLineEnds(readFile(script.path));
    return isSame ? ScriptState::Installed : ScriptState::Different;
}

QStringList UdkFolder::scriptNames() const {
    QStringList names;
    for (const QFileInfo& file : classes().entryInfoList({ "*.uc" }, QDir::Files, QDir::Name | QDir::IgnoreCase)) {
        names.append(file.completeBaseName());
    }
    return names;
}

bool UdkFolder::isListed() const {
    return EngineIni::hasPackage(readIni(), PACKAGE);
}

bool UdkFolder::isCompiled() const {
    const QFileInfo compiled(compiledPath());
    if (!compiled.exists()) {
        return false;
    }
    for (const QFileInfo& file : classes().entryInfoList({ "*.uc" }, QDir::Files)) {
        if (file.lastModified() > compiled.lastModified()) {
            return false;
        }
    }
    return true;
}

// ---------- installing ----------

QString UdkFolder::install(const QList<ToolScript>& scripts) {
    // Read everything first, so that nothing changes if a file is missing
    QList<QByteArray> contents;
    for (const ToolScript& script : scripts) {
        contents.append(readFile(script.path));
        if (contents.last().isEmpty()) {
            return couldNot("read", script.path);
        }
    }

    mBackup.clear();
    const QString error = removeCompiled();
    if (!error.isEmpty()) {
        return error;
    }
    if (!classes().mkpath(".")) {
        return couldNot("create", classes().path());
    }
    for (int i = 0; i < scripts.size(); ++i) {
        const QString path = classes().filePath(scripts[i].name + ".uc");
        if (state(scripts[i]) == ScriptState::Different && !backUp(path)) {
            return couldNot("copy", path);
        }
        if (!writeFile(path, contents[i])) {
            return couldNot("write", path);
        }
    }
    return updateIni(true);
}

QString UdkFolder::uninstall(const QList<ToolScript>& scripts) {
    mBackup.clear();
    QString error = removeCompiled();
    if (!error.isEmpty()) {
        return error;
    }

    // UDK does not compile anything if a listed package has no scripts, so remove it from the list first
    QStringList remaining = classes().entryList({ "*.uc" }, QDir::Files);
    for (const ToolScript& script : scripts) {
        remaining.removeIf([&script](const QString& file) { return file.compare(script.name + ".uc", Qt::CaseInsensitive) == 0; });
    }
    if (remaining.isEmpty()) {
        error = updateIni(false);
        if (!error.isEmpty()) {
            return error;
        }
    }

    for (const ToolScript& script : scripts) {
        const ScriptState installed = state(script);
        const QString path = classes().filePath(script.name + ".uc");
        if (installed == ScriptState::Different && !backUp(path)) {
            return couldNot("copy", path);
        }
        if (installed != ScriptState::NotInstalled && !QFile::remove(path)) {
            return couldNot("delete", path);
        }
    }
    // Only deletes empty folders
    if (remaining.isEmpty()) {
        mDir.rmdir(QString(SOURCES) + "/" + PACKAGE + "/Classes");
        mDir.rmdir(QString(SOURCES) + "/" + PACKAGE);
    }
    return {};
}

// UDK only compares dates, and would not notice that a script is gone. Without the compiled package, it has to
// compile it again. This comes before all other changes, because it fails if UDK has the file open.
QString UdkFolder::removeCompiled() {
    const QString path = compiledPath();
    return !QFile::exists(path) || QFile::remove(path) ? QString() : couldNot("delete", path) + ". Verify that UDK is closed";
}

QString UdkFolder::updateIni(bool isListed) {
    const QString path = mDir.filePath(INI);
    const QByteArray before = readIni();
    if (before.isEmpty()) {
        return couldNot("read", path);
    }
    const QByteArray after = isListed ? EngineIni::withPackage(before, PACKAGE) : EngineIni::withoutPackage(before, PACKAGE);
    if (after == before) {
        return {};
    }
    if (!backUp(path)) {
        return couldNot("copy", path);
    }
    return writeFile(path, after) ? QString() : couldNot("write", path) + ". Verify that the file is not read-only";
}

// The backup has the same folders as UDK.
bool UdkFolder::backUp(const QString& path) {
    if (mBackup.isEmpty()) {
        const QString name = QDateTime::currentDateTime().toString("yyyy-MM-dd HH.mm.ss");
        mBackup = mDir.filePath(QString(BACKUPS) + "/" + name);
        for (int i = 2; QFile::exists(mBackup); ++i) {
            mBackup = mDir.filePath(QString("%1/%2 (%3)").arg(BACKUPS, name).arg(i));
        }
    }
    const QString copy = QDir(mBackup).filePath(mDir.relativeFilePath(path));
    return QDir().mkpath(QFileInfo(copy).path()) && QFile::copy(path, copy);
}
