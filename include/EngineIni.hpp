#pragma once

#include <QByteArray>
#include <QString>

// UDK's DefaultEngine.ini lists the packages that it compiles and loads in the editor (EditPackages). These
// functions keep everything else as it is, and return the same bytes if there is nothing to do.
namespace EngineIni {

// Whether the package is listed
bool hasPackage(const QByteArray& ini, const QString& package);

// Lists the package once, behind all others, so that its scripts can use their classes
QByteArray withPackage(const QByteArray& ini, const QString& package);

QByteArray withoutPackage(const QByteArray& ini, const QString& package);

}
