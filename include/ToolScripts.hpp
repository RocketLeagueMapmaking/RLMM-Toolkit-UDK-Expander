#pragma once

#include <QList>
#include <QString>

// An UnrealScript file that adds something to UDK's editor.
struct ToolScript {
    QString name;           // Of the file and its class
    QString description;    // The tooltip of its button in UDK
    QString path;
};

// The scripts come with the plugin as text files, so that users can read and edit them, and add their own.
namespace ToolScripts {

// Next to the plugin's DLL
QString folder();

// All .uc files in the folder, by name
QList<ToolScript> load();

}
