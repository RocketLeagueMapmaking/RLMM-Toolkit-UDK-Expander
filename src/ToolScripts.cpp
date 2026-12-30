#include "ToolScripts.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#include <string>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace {

const char* const FOLDER = "scripts";

// The path of the plugin's DLL. Qt only knows that of the toolkit.
QString libraryPath() {
#ifdef Q_OS_WIN
    const int MAX_LENGTH = 32768;    // Of any path in Windows

    HMODULE library = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&libraryPath), &library);
    std::wstring path(MAX_LENGTH, L'\0');
    path.resize(GetModuleFileNameW(library, path.data(), MAX_LENGTH));
    return QString::fromStdWString(path);
#else
    Dl_info info{};
    dladdr(reinterpret_cast<const void*>(&libraryPath), &info);
    return QFile::decodeName(info.dli_fname);
#endif
}

QString readToolTip(const QString& path) {
    static const QRegularExpression pattern("^\\s*ToolTip\\s*=\\s*\"([^\"\\r\\n]*)\"",
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption);

    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? pattern.match(QString::fromLatin1(file.readAll())).captured(1) : QString();
}

}

QString ToolScripts::folder() {
    return QFileInfo(libraryPath()).dir().filePath(FOLDER);
}

QList<ToolScript> ToolScripts::load() {
    QList<ToolScript> scripts;
    for (const QFileInfo& file : QDir(folder()).entryInfoList({ "*.uc" }, QDir::Files, QDir::Name | QDir::IgnoreCase)) {
        scripts.append(ToolScript{ file.completeBaseName(), readToolTip(file.filePath()), file.filePath() });
    }
    return scripts;
}
