#pragma once

#include <QByteArray>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QProgressBar>
#include <QPushButton>
#include <QTreeWidget>
#include <QWidget>

#include "ProcessCheck.hpp"
#include "ScriptRepository.hpp"
#include "ToolScripts.hpp"
#include "UdkBuild.hpp"

// The content of the plugin's tab
class UdkExpanderWidget : public QWidget {
    Q_OBJECT
public:
    explicit UdkExpanderWidget(QWidget* parent = nullptr);

    // Looks for what has changed outside of the plugin. Called every time that the tab is opened
    void refresh();

    // Looks for new scripts in the repository, but only once. After that, users can click Refresh
    void updateRepositoryOnce();

private:
    QGroupBox* createUdkBox();
    QGroupBox* createConfigBox();
    QGroupBox* createScriptsBox();

    void setUdkFolder(const QString& folder);
    void updateUdkFolder();

    void updateConfig();
    bool isConfigChanged(int setting) const;
    void onConfigSelected();
    void onApplyClicked();
    void onUdkChecked(const QStringList& running);

    void updateRepository();
    void onRepositoryUpdated(const QString& error);
    void updateScripts();
    QList<ToolScript> checkedScripts() const;
    void onInstallClicked();
    void onUninstallClicked();
    void onCompileClicked();
    void onScriptsChanged(const QString& action, const QList<ToolScript>& scripts, const QString& error, const QString& backup);

    void onCompilePackageStarted(const QString& name);
    void onCompileFinished(bool succeeded, const QString& result);

    void updateState();

    // UDK
    QString mSharedUdk;    // The toolkit's folder when it was last read or written
    QLineEdit mUdkEdit;
    QPushButton mUdkButton;
    QLabel mUdkStatus;
    QString mUdkProblem;

    // UDK config. The boxes and choices are in the order of UdkConfig::settings(). The data of a box's items is
    // the index of the choice, or -1 for another value that UDK has
    QList<QComboBox*> mConfigBoxes;
    QList<int> mConfigChoices;    // That UDK has
    QString mConfigUdk;           // The folder that they are from
    QPushButton mApplyButton;
    QLabel mConfigStatus;
    QString mConfigProblem;
    QString mConfigResult;        // Of the last time that Apply was clicked
    ProcessCheck mUdkCheck;
    bool mIsCheckingUdk = false;

    // UnrealScript tools
    QList<ToolScript> mScripts;    // In the order of the list
    QTreeWidget mScriptList;
    QPushButton mInstallButton;
    QPushButton mUninstallButton;
    QPushButton mCompileButton;
    QProgressBar mCompileProgress;    // Only visible while UDK compiles, like the button behind it
    QPushButton mCancelButton;
    QPushButton mRefreshButton;
    QPushButton mFolderButton;
    QLabel mScriptStatus;
    QString mScriptResult;         // Of the last action
    ScriptRepository mRepository;
    bool mWasRepositoryUpdated = false;
    QString mRepositoryProblem;
    UdkBuild mBuild;
    bool mIsCompiling = false;
};
