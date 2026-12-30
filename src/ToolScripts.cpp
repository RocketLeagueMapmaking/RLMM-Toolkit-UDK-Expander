#include "ToolScripts.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

namespace {

const char* const FOLDER = "/UdkExpander/scripts";

QString readToolTip(const QString& path) {
    static const QRegularExpression pattern("^\\s*ToolTip\\s*=\\s*\"([^\"\\r\\n]*)\"",
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption);

    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? pattern.match(QString::fromLatin1(file.readAll())).captured(1) : QString();
}

}

QString ToolScripts::folder() {
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + FOLDER;
}

QList<ToolScript> ToolScripts::load() {
    QList<ToolScript> scripts;
    for (const QFileInfo& file : QDir(folder()).entryInfoList({ "*.uc" }, QDir::Files, QDir::Name | QDir::IgnoreCase)) {
        scripts.append(ToolScript{ file.completeBaseName(), readToolTip(file.filePath()), file.filePath() });
    }
    return scripts;
}
