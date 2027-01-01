#include "UdkConfig.hpp"

#include <algorithm>

#include "IniText.hpp"

namespace {

using UdkConfig::Choice;
using UdkConfig::Setting;

Choice undoBuffer(int megabytes) {
    return { QString("%1 MB").arg(megabytes), { { "Undo", "UndoBufferSize", QString::number(megabytes) } } };
}

Choice autosave(int minutes) {
    const QString section = "UnrealEd.EditorUserSettings";
    return { QString("%1 minutes").arg(minutes), {
        { section, "bAutoSaveEnable", "True" },
        { section, "AutoSaveTimeMinutes", QString::number(minutes) } } };
}

Choice noAutosave() {
    return { "Off", { { "UnrealEd.EditorUserSettings", "bAutoSaveEnable", "False" } } };
}

Choice lightingQuality(const QString& name, int level) {
    return { name, { { "LightingBuildOptions", "QualityLevel", QString::number(level) } } };
}

}

const QList<Setting>& UdkConfig::settings() {
    static const QList<Setting> list = {
        {
            "Undo Buffer Size",
            "Memory for the undo history. A larger buffer allows more steps to be undone",
            // No more, because UDK may calculate the size in bytes with 32 bits
            { undoBuffer(16), undoBuffer(32), undoBuffer(64), undoBuffer(128), undoBuffer(256), undoBuffer(512), undoBuffer(1024) },
            0
        },
        {
            "Autosave Interval",
            "Time between automatic backups of modified maps and packages",
            { noAutosave(), autosave(5), autosave(10), autosave(15), autosave(20), autosave(30), autosave(60) },
            2
        },
        {
            "Default Lightmap Quality",
            "Initial quality for building lighting. Higher qualities take longer. Only Preview and Medium mark lightmap errors with colors",
            { lightingQuality("Preview", 0), lightingQuality("Medium", 1), lightingQuality("High", 2), lightingQuality("Production", 3) },
            0
        }
    };
    return list;
}

int UdkConfig::currentChoice(const Setting& setting, const QByteArray& ini) {
    for (int i = 0; i < setting.choices.size(); ++i) {
        const QList<IniValue>& values = setting.choices[i].values;
        const bool isCurrent = std::all_of(values.begin(), values.end(), [&ini](const IniValue& value) {
            return IniText::value(ini, value.section, value.key).compare(value.value, Qt::CaseInsensitive) == 0;
            });
        if (isCurrent) {
            return i;
        }
    }
    return -1;
}

QString UdkConfig::customValue(const Setting& setting, const QByteArray& ini) {
    const IniValue& main = setting.choices[setting.defaultChoice].values.last();
    const QString value = IniText::value(ini, main.section, main.key);
    return value.isEmpty() ? "Not set" : "Custom: " + value;
}

QByteArray UdkConfig::withChoice(const QByteArray& ini, const Choice& choice) {
    QByteArray result = ini;
    for (const IniValue& value : choice.values) {
        result = IniText::withValue(result, value.section, value.key, value.value);
    }
    return result;
}
