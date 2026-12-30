#include "ScriptRepository.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

#include "PluginManifest.hpp"
#include "ToolScripts.hpp"

const QUrl ScriptRepository::WEBSITE("https://github.com/RocketLeagueMapmaking/UnrealScript");

namespace {

Q_LOGGING_CATEGORY(pluginLog, PluginManifest::ID)

const QString API = "https://api.github.com/repos/RocketLeagueMapmaking/UnrealScript";
const QString FILES = "https://raw.githubusercontent.com/RocketLeagueMapmaking/UnrealScript";

const char* const COMMIT_FILE = "commit.txt";    // Next to the scripts, says which commit they are from
const int TIMEOUT_MS = 30000;

QByteArray savedCommit() {
    QFile file(QDir(ToolScripts::folder()).filePath(COMMIT_FILE));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeFile(const QString& path, const QByteArray& content) {
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size() && file.commit();
}

}

ScriptRepository::ScriptRepository(QObject* parent) :
    QObject(parent)
{
}

// GitHub only allows 60 of the API's requests per hour, so without a new commit, this is the only one.
void ScriptRepository::update() {
    if (mIsUpdating) {
        return;
    }
    mIsUpdating = true;
    mRemaining.clear();
    mScripts.clear();
    get(API + "/commits/HEAD", "application/vnd.github.sha", [this](const QByteArray& commit) {
        static const QRegularExpression hash("^[0-9a-f]{40,64}$");
        mCommit = QString::fromLatin1(commit.trimmed());
        if (!hash.match(mCommit).hasMatch()) {
            finish("GitHub's answer is invalid");
        }
        else if (savedCommit() == mCommit.toLatin1()) {
            finish({});
        }
        else {
            get(API + "/git/trees/" + mCommit + "?recursive=1", "application/vnd.github+json", [this](const QByteArray& json) {
                readFileList(json);
                });
        }
        });
}

// Scripts can be in any folder of the repository, and end in .uc or .us.
void ScriptRepository::readFileList(const QByteArray& json) {
    static const QRegularExpression pattern("(?:^|/)([A-Za-z_]\\w*)\\.u[cs]$", QRegularExpression::CaseInsensitiveOption);

    const QJsonObject root = QJsonDocument::fromJson(json).object();
    if (!root.value("tree").isArray()) {
        finish("GitHub's answer is invalid");
        return;
    }
    QSet<QString> names;
    for (const QJsonValue& value : root.value("tree").toArray()) {
        const QJsonObject entry = value.toObject();
        const QString path = entry.value("path").toString();
        const QRegularExpressionMatch match = pattern.match(path);
        if (entry.value("type").toString() != "blob" || !match.hasMatch()) {
            continue;
        }
        const QString name = match.captured(1).toLower();
        if (names.contains(name)) {
            qCWarning(pluginLog).noquote() << "Skipped a second script with the same name:" << path;
            continue;
        }
        names.insert(name);
        mRemaining.append(path);
    }
    downloadNext();
}

void ScriptRepository::downloadNext() {
    if (mRemaining.isEmpty()) {
        finish(save());
        return;
    }
    const QString path = mRemaining.takeFirst();
    const QByteArray encoded = QUrl::toPercentEncoding(path, "/");
    get(QUrl::fromEncoded((FILES + "/" + mCommit + "/").toLatin1() + encoded), "*/*", [this, path](const QByteArray& content) {
        mScripts.insert(QFileInfo(path).completeBaseName(), content);
        downloadNext();
        });
}

// Returns what went wrong, or an empty string.
QString ScriptRepository::save() const {
    const QDir folder(ToolScripts::folder());
    const QString error = "Could not write to " + QDir::toNativeSeparators(folder.path());
    if (!folder.mkpath(".")) {
        return error;
    }
    // Without this file, the next update downloads everything again. So it must not exist while they change
    if (folder.exists(COMMIT_FILE) && !QFile::remove(folder.filePath(COMMIT_FILE))) {
        return error;
    }
    for (const QFileInfo& file : folder.entryInfoList({ "*.uc" }, QDir::Files)) {
        if (!mScripts.contains(file.completeBaseName()) && !QFile::remove(file.filePath())) {
            return error;
        }
    }
    // Always .uc, because UDK does not compile other files
    for (auto script = mScripts.begin(); script != mScripts.end(); ++script) {
        if (!writeFile(folder.filePath(script.key() + ".uc"), *script)) {
            return error;
        }
    }
    if (!writeFile(folder.filePath(COMMIT_FILE), mCommit.toLatin1())) {
        return error;
    }
    qCInfo(pluginLog).noquote() << "Scripts downloaded:" << mScripts.size() << "from commit" << mCommit.left(7);
    return {};
}

void ScriptRepository::get(const QUrl& url, const QByteArray& accept, const std::function<void(const QByteArray&)>& succeeded) {
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "RLMM-Toolkit");
    request.setRawHeader("Accept", accept);
    request.setTransferTimeout(TIMEOUT_MS);

    QNetworkReply* reply = mNetwork.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, succeeded]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() == QNetworkReply::NoError) {
            succeeded(reply->readAll());
        }
        else if (status == 403 || status == 429) {
            finish("GitHub's hourly request limit was reached, try again later");
        }
        else {
            finish(reply->errorString());
        }
        });
}

void ScriptRepository::finish(const QString& error) {
    mIsUpdating = false;
    if (!error.isEmpty()) {
        qCWarning(pluginLog).noquote() << "Could not update the scripts:" << error;
    }
    emit finished(error);
}
