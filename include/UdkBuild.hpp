#pragma once

#include <QObject>
#include <QProcess>
#include <QString>

// Compiles the packages of UDK whose scripts have changed, like "UDK.com make" does. The errors and warnings go
// to the log.
class UdkBuild : public QObject {
    Q_OBJECT
public:
    explicit UdkBuild(QObject* parent = nullptr);
    ~UdkBuild();

    void start(const QString& compiler);
    void cancel();

signals:
    void packageStarted(const QString& name);
    void finished(bool succeeded, const QString& result);

private:
    void readOutput();
    void readLine(const QString& line);
    void onFinished();
    void finish(bool succeeded, const QString& result);
    void stopProcesses();

    QProcess mProcess;
    QStringList mLastLines;    // In case that it ends without a result
    QString mResult;           // UDK's last line, such as: Success - 0 error(s), 2 warning(s)
    bool mIsRunning = false;
    bool mIsCanceled = false;
};
