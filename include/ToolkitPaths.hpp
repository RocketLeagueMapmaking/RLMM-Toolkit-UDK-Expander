#pragma once

#include <QDir>
#include <QSettings>
#include <QString>

// The folders that the user sets on the toolkit's Home tab. The toolkit and all plugins share them, so
// that nobody has to enter them more than once. They are empty if they are not set.
namespace ToolkitPaths {

constexpr char ROCKET_LEAGUE[] = "rocketLeaguePath";    // Has TAGame in it
constexpr char UDK[] = "udkPath";                       // Has UDKGame in it
constexpr char BLENDER[] = "blenderPath";               // Has blender.exe in it

inline QSettings settings() {
    return QSettings("RLMM", "RLMMToolkit");
}

inline QString read(const char* name) {
    return settings().value(name).toString();
}

// Check the folder first, because everything else uses it from now on. An empty one removes the setting.
inline void write(const char* name, const QString& folder) {
    if (folder.isEmpty()) {
        settings().remove(name);
    }
    else {
        settings().setValue(name, QDir(folder).absolutePath());
    }
}

}
