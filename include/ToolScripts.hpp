#pragma once

#include <QList>
#include <QString>

// An UnrealScript file that adds something to UDK's editor.
struct ToolScript {
    QString name;           // Of its class
    QString description;    // The tooltip of its button in UDK
    QString path;           // Of the copy on this computer. Empty if only UDK has the script
};

// The scripts on this computer: text files that ScriptRepository has downloaded.
namespace ToolScripts {

// In the toolkit's folder for local data, because it deletes the plugin's own folder when it updates the plugin
QString folder();

// All scripts in the folder, by name
QList<ToolScript> load();

}
