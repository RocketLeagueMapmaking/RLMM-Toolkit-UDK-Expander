#pragma once

#include <QByteArray>
#include <QMap>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

// The GitHub repository with all available scripts. This keeps ToolScripts::folder() the same as its latest commit.
class ScriptRepository : public QObject {
    Q_OBJECT
public:
    static const QUrl WEBSITE;

    explicit ScriptRepository(QObject* parent = nullptr);

    // Downloads the scripts, but only if there is a new commit. Does nothing while it is already running
    void update();
    bool isUpdating() const { return mIsUpdating; }

signals:
    // With what went wrong, or an empty string. The scripts on this computer only change if everything worked
    void finished(const QString& error);

private:
    void get(const QUrl& url, const QByteArray& accept, const std::function<void(const QByteArray&)>& succeeded);
    void readFileList(const QByteArray& json);
    void downloadNext();
    QString save() const;
    void finish(const QString& error);

    QNetworkAccessManager mNetwork;
    bool mIsUpdating = false;
    QString mCommit;
    QStringList mRemaining;                // Paths in the repository that are not downloaded yet
    QMap<QString, QByteArray> mScripts;    // Downloaded ones, by the name of their class
};
