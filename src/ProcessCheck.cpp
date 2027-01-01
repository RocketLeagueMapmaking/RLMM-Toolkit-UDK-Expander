#include "ProcessCheck.hpp"

const QStringList ProcessCheck::UDK = { "UDK.exe", "UDK.com", "UDKLift.exe" };

ProcessCheck::ProcessCheck(QObject* parent) :
    QObject(parent)
{
    connect(&mProcess, &QProcess::finished, this, [this]() { finish(mProcess.readAllStandardOutput()); });
    connect(&mProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finish({});    // Without the list, users have to know it themselves
        }
        });
}

ProcessCheck::~ProcessCheck() {
    mProcess.disconnect(this);
    mProcess.kill();
    mProcess.waitForFinished();
}

void ProcessCheck::start(const QStringList& programs) {
    mPrograms = programs;
    mProcess.start("tasklist", { "/FO", "CSV", "/NH" });
}

// Every line starts with a name in quotes, in all languages of Windows.
void ProcessCheck::finish(const QByteArray& list) {
    QStringList running;
    for (const QByteArray& line : list.split('\n')) {
        const QString name = QString::fromLocal8Bit(line).section('"', 1, 1);
        if (mPrograms.contains(name, Qt::CaseInsensitive) && !running.contains(name, Qt::CaseInsensitive)) {
            running.append(name);
        }
    }
    emit finished(running);
}
