#pragma once

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QPushButton>
#include <QTreeWidget>
#include <QWidget>

#include "ToolScripts.hpp"

// The content of the plugin's tab
class UdkExpanderWidget : public QWidget {
    Q_OBJECT
public:
    explicit UdkExpanderWidget(QWidget* parent = nullptr);

    // Looks for what has changed outside of the plugin. Called every time that the tab is opened
    void refresh();

private:
    QGroupBox* createUdkBox();
    QGroupBox* createScriptsBox();

    void setUdkFolder(const QString& folder);

    void updateScripts();
    QList<ToolScript> checkedScripts() const;
    void onInstallClicked();
    void onUninstallClicked();
    void onScriptsChanged(const QString& action, const QList<ToolScript>& scripts, const QString& error, const QString& backup);

    void updateState();

    // UDK
    QLineEdit mUdkEdit;
    QPushButton mUdkButton;
    QLabel mUdkStatus;
    QString mUdkProblem;

    // UnrealScript tools
    QList<ToolScript> mScripts;    // In the order of the list
    QTreeWidget mScriptList;
    QPushButton mInstallButton;
    QPushButton mUninstallButton;
    QPushButton mFolderButton;
    QLabel mScriptStatus;
    QString mScriptResult;         // Of the last action
};
