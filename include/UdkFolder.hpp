#pragma once

#include <QByteArray>
#include <QDir>
#include <QList>
#include <QString>
#include <QStringList>

#include "ToolScripts.hpp"

// A UDK installation: the folder that has Binaries, Development and UDKGame in it.
//
// The plugin's scripts are in a package of their own, so that UDK's packages and the Dummy Classes stay as
// they are: Development\Src\RLMMEditor, which UDK compiles to UDKGame\Script\RLMMEditor.u.
class UdkFolder {
public:
    static const QString PACKAGE;

    enum class ScriptState {
        NotInstalled,
        Installed,
        Different    // UDK has another version of the script, or it was edited there
    };

    explicit UdkFolder(const QString& path);

    // Why it cannot be used, or an empty string
    QString problem() const;

    // The program that compiles scripts, or an empty string
    QString compiler() const;

    // The content of UDKEditorUserSettings.ini, which UDK creates when it is first started. Empty until then
    QByteArray readUserSettings() const;

    // Returns what went wrong, or an empty string
    QString writeUserSettings(const QByteArray& content) const;

    ScriptState state(const ToolScript& script) const;

    // The names of all scripts in the package, also ones that are not from the plugin
    QStringList scriptNames() const;

    // Whether DefaultEngine.ini lists the package
    bool isListed() const;

    // Whether UDK has compiled the scripts since they were last changed
    bool isCompiled() const;

    // These copy scripts to the package or delete them from it, and update DefaultEngine.ini. They return what
    // went wrong, or an empty string.
    //
    // Different scripts and DefaultEngine.ini are copied to a new folder in Development\UdkExpanderBackup
    // before they change, which backupPath() returns afterwards. It is empty if there was nothing to copy.
    QString install(const QList<ToolScript>& scripts);
    QString uninstall(const QList<ToolScript>& scripts);
    QString backupPath() const { return mBackup; }

private:
    QDir classes() const;
    QString compiledPath() const;
    QByteArray readIni() const;

    QString removeCompiled();
    QString updateIni(bool isListed);
    bool backUp(const QString& path);

    QDir mDir;
    QString mBackup;
};
