#include "UdkBuild.hpp"

#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QRegularExpression>

#include "PluginManifest.hpp"

namespace {

Q_LOGGING_CATEGORY(pluginLog, PluginManifest::ID)

const int MAX_LAST_LINES = 10;

}

UdkBuild::UdkBuild(QObject* parent) :
    QObject(parent)
{
    mProcess.setProcessChannelMode(QProcess::MergedChannels);
    mProcess.setStandardInputFile(QProcess::nullDevice());    // Nobody could answer
    connect(&mProcess, &QProcess::readyReadStandardOutput, this, &UdkBuild::readOutput);
    connect(&mProcess, &QProcess::finished, this, &UdkBuild::onFinished);
    connect(&mProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finish(false, "UDK could not be started: " + mProcess.errorString());
        }
        });
}

UdkBuild::~UdkBuild() {
    mProcess.disconnect(this);
    if (mProcess.state() != QProcess::NotRunning) {
        stopProcesses();
        mProcess.waitForFinished();
    }
}

void UdkBuild::start(const QString& compiler) {
    mLastLines.clear();
    mResult.clear();
    mIsRunning = true;
    mIsCanceled = false;
    qCInfo(pluginLog).noquote() << "Compiling scripts with" << QDir::toNativeSeparators(compiler);
    mProcess.setWorkingDirectory(QFileInfo(compiler).path());
    mProcess.start(compiler, { "make", "-auto" });    // auto answers all questions with yes
}

void UdkBuild::cancel() {
    mIsCanceled = true;
    stopProcesses();
}

// UDK.com only passes on what UDK.exe writes, and that would go on without it.
void UdkBuild::stopProcesses() {
#ifdef Q_OS_WIN
    QProcess::execute("taskkill", { "/PID", QString::number(mProcess.processId()), "/T", "/F" });
#endif
    mProcess.kill();
}

void UdkBuild::readOutput() {
    while (mProcess.canReadLine()) {
        readLine(QString::fromLocal8Bit(mProcess.readLine()).trimmed());
    }
}

void UdkBuild::readLine(const QString& line) {
    static const QRegularExpression package("-{5,}\\s*(\\w+) - \\w+\\s*-{5,}");
    static const QRegularExpression result("(Success|Failure) - \\d+ error.*");
    static const QRegularExpression problem(":\\s*(Error|Warning),", QRegularExpression::CaseInsensitiveOption);

    if (line.isEmpty()) {
        return;
    }
    mLastLines.append(line);
    if (mLastLines.size() > MAX_LAST_LINES) {
        mLastLines.removeFirst();
    }

    const QRegularExpressionMatch packageMatch = package.match(line);
    const QRegularExpressionMatch resultMatch = result.match(line);
    if (packageMatch.hasMatch()) {
        emit packageStarted(packageMatch.captured(1));
    }
    else if (resultMatch.hasMatch()) {
        mResult = resultMatch.captured();
    }
    else if (problem.match(line).hasMatch()) {
        qCWarning(pluginLog).noquote() << line;
    }
}

void UdkBuild::onFinished() {
    readOutput();
    readLine(QString::fromLocal8Bit(mProcess.readAll()).trimmed());    // A last line without an end

    if (mIsCanceled) {
        finish(false, "Compilation canceled");
    }
    else if (mResult.startsWith("Success")) {
        finish(true, "Compilation complete: " + mResult);
    }
    else if (!mResult.isEmpty()) {
        finish(false, "Compilation failed: " + mResult + ", see File > View Log");
    }
    else {
        for (const QString& line : mLastLines) {
            qCWarning(pluginLog).noquote() << line;
        }
        finish(false, "Compilation failed: UDK exited unexpectedly. Verify that UDK is closed, and see File > View Log");
    }
}

void UdkBuild::finish(bool succeeded, const QString& result) {
    if (!mIsRunning) {
        return;
    }
    mIsRunning = false;
    qCInfo(pluginLog).noquote() << result;
    emit finished(succeeded, result);
}
