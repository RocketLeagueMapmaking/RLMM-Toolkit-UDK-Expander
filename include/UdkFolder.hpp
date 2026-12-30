#pragma once

#include <QDir>
#include <QString>

// A UDK installation: the folder that has Binaries, Development and UDKGame in it.
class UdkFolder {
public:
    explicit UdkFolder(const QString& path);

    // Why it cannot be used, or an empty string
    QString problem() const;

private:
    QDir mDir;
};
