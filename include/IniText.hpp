#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <functional>

// Reads and changes the content of UDK's .ini files. Everything else in them stays as it is: comments, order,
// line ends and encoding.
namespace IniText {

QStringList lines(const QByteArray& ini);

// Returns the same bytes if the function changes nothing
QByteArray edit(const QByteArray& ini, const std::function<void(QStringList&)>& change);

// The section is without its brackets. A null string if there is no such key
QString value(const QByteArray& ini, const QString& section, const QString& key);

// Adds the key, and the section, if they do not exist
QByteArray withValue(const QByteArray& ini, const QString& section, const QString& key, const QString& value);

}
