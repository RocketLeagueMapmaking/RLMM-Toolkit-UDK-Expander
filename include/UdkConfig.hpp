#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

// The settings of UDK's editor that the tab offers, all in UDKEditorUserSettings.ini. To offer another one, add
// it to the list in UdkConfig.cpp.
namespace UdkConfig {

struct IniValue {
    QString section;
    QString key;
    QString value;
};

// What users can select, and what that means in the file
struct Choice {
    QString name;
    QList<IniValue> values;
};

struct Setting {
    QString name;
    QString description;
    QList<Choice> choices;
    int defaultChoice;    // That of UDK
};

const QList<Setting>& settings();

// The choice that the file has, or -1 if it has another value
int currentChoice(const Setting& setting, const QByteArray& ini);

// What the file has if it is none of the choices
QString customValue(const Setting& setting, const QByteArray& ini);

QByteArray withChoice(const QByteArray& ini, const Choice& choice);

}
