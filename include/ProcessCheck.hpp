#pragma once

#include <QObject>
#include <QProcess>
#include <QStringList>

// Looks whether programs are running, without blocking the UI.
class ProcessCheck : public QObject {
    Q_OBJECT
public:
    static const QStringList UDK;    // The editor, the game and the script compiler

    explicit ProcessCheck(QObject* parent = nullptr);
    ~ProcessCheck();

    // Names such as UDK.exe. finished() follows with those that run
    void start(const QStringList& programs);

signals:
    void finished(const QStringList& running);

private:
    void finish(const QByteArray& list);

    QProcess mProcess;
    QStringList mPrograms;
};
