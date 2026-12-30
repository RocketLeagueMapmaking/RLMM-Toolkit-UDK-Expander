#include "UdkExpanderWidget.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLoggingCategory>
#include <QSettings>
#include <QSet>
#include <QSignalBlocker>
#include <QStringList>
#include <QUrl>
#include <QVBoxLayout>

#include <initializer_list>

#include "icons.hpp"
#include "PluginManifest.hpp"
#include "UdkFolder.hpp"

namespace {

// What is logged with this is in the toolkit's log (File > View Log)
Q_LOGGING_CATEGORY(pluginLog, PluginManifest::ID)

enum Column { NameColumn, DescriptionColumn, StateColumn };

// Not next to the DLL, because the toolkit deletes that folder when it updates the plugin.
QSettings settings() {
    return QSettings("RLMM", PluginManifest::ID);
}

// The UDK that the Dummy Classes plugin uses, or an empty string if it was never used
QString dummyClassesUdkFolder() {
    return QSettings("RLMM", "DummyClasses").value("udk").toString();
}

QString describe(UdkFolder::ScriptState state) {
    switch (state) {
    case UdkFolder::ScriptState::Installed:
        return "Installed";
    case UdkFolder::ScriptState::Different:
        return "Installed, modified";
    case UdkFolder::ScriptState::NotInstalled:
        break;
    }
    return "Not installed";
}

QString namesOf(const QList<ToolScript>& scripts) {
    QStringList names;
    for (const ToolScript& script : scripts) {
        names.append(script.name);
    }
    return names.join(", ");
}

}

UdkExpanderWidget::UdkExpanderWidget(QWidget* parent) :
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(createUdkBox());
    layout->addWidget(createScriptsBox(), 1);

    connect(&mBuild, &UdkBuild::packageStarted, this, &UdkExpanderWidget::onCompilePackageStarted);
    connect(&mBuild, &UdkBuild::finished, this, &UdkExpanderWidget::onCompileFinished);

    refresh();
}

void UdkExpanderWidget::refresh() {
    if (mIsCompiling) {
        return;
    }

    if (mUdkEdit.text().isEmpty()) {
        mUdkEdit.setText(dummyClassesUdkFolder());
    }
    mUdkProblem = UdkFolder(mUdkEdit.text()).problem();
    mUdkStatus.setText(mUdkProblem);
    mUdkStatus.setVisible(!mUdkProblem.isEmpty());
    updateScripts();
    updateState();
}

// ---------- UDK ----------

QGroupBox* UdkExpanderWidget::createUdkBox() {
    mUdkEdit.setPlaceholderText("UDK installation folder, e.g. C:\\UDK\\Custom");
    mUdkEdit.setText(settings().value("udk").toString());
    mUdkButton.setText("Browse...");
    connect(&mUdkEdit, &QLineEdit::editingFinished, this, [this]() {
        setUdkFolder(mUdkEdit.text());
        });
    connect(&mUdkButton, &QPushButton::clicked, this, [this]() {
        const QString folder = QFileDialog::getExistingDirectory(this, "Select UDK Folder", mUdkEdit.text());
        if (!folder.isEmpty()) {
            setUdkFolder(QDir::toNativeSeparators(folder));
        }
        });

    auto* icon = new IconLabel("file/folder");
    icon->setToolTip("Folder");
    auto* row = new QHBoxLayout();
    row->addWidget(icon);
    row->addWidget(&mUdkEdit, 1);
    row->addWidget(&mUdkButton);

    mUdkStatus.setWordWrap(true);
    auto* box = new QGroupBox("UDK");
    auto* layout = new QVBoxLayout(box);
    layout->addLayout(row);
    layout->addWidget(&mUdkStatus);
    return box;
}

void UdkExpanderWidget::setUdkFolder(const QString& folder) {
    mUdkEdit.setText(folder);
    settings().setValue("udk", folder);
    mScriptResult.clear();
    refresh();
}

// ---------- UnrealScript tools ----------

QGroupBox* UdkExpanderWidget::createScriptsBox() {
    mScriptList.setHeaderLabels({ "Script", "Description", "Status" });
    mScriptList.setRootIsDecorated(false);
    mScriptList.header()->setStretchLastSection(false);
    mScriptList.header()->setSectionResizeMode(NameColumn, QHeaderView::ResizeToContents);
    mScriptList.header()->setSectionResizeMode(DescriptionColumn, QHeaderView::Stretch);
    mScriptList.header()->setSectionResizeMode(StateColumn, QHeaderView::ResizeToContents);
    connect(&mScriptList, &QTreeWidget::itemChanged, this, &UdkExpanderWidget::updateState);

    mInstallButton.setText("Install");
    mInstallButton.setIcon(toolkitIcon("action/download"));
    mInstallButton.setToolTip("Copy the checked scripts to UDK and update DefaultEngine.ini. UDK must be closed");
    mInstallButton.setDefault(true);
    connect(&mInstallButton, &QPushButton::clicked, this, &UdkExpanderWidget::onInstallClicked);
    mUninstallButton.setText("Uninstall");
    mUninstallButton.setIcon(toolkitIcon("action/trash"));
    mUninstallButton.setToolTip("Remove the checked scripts from UDK. UDK must be closed");
    connect(&mUninstallButton, &QPushButton::clicked, this, &UdkExpanderWidget::onUninstallClicked);
    mCompileButton.setText("Compile Scripts");
    mCompileButton.setIcon(toolkitIcon("action/build"));
    mCompileButton.setToolTip("Compile all modified scripts of UDK. UDK must be closed");
    connect(&mCompileButton, &QPushButton::clicked, this, &UdkExpanderWidget::onCompileClicked);
    mCompileProgress.setRange(0, 0);    // UDK does not say how far it is
    mCancelButton.setText("Cancel");
    connect(&mCancelButton, &QPushButton::clicked, this, [this]() {
        mCancelButton.setEnabled(false);
        mBuild.cancel();
        });
    mFolderButton.setText("Open Folder");
    mFolderButton.setIcon(toolkitIcon("file/folder-open"));
    mFolderButton.setToolTip("Open the plugin's folder containing the scripts");
    connect(&mFolderButton, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(ToolScripts::folder()));
        });

    auto* buttons = new QHBoxLayout();
    buttons->addWidget(&mInstallButton);
    buttons->addWidget(&mUninstallButton);
    buttons->addWidget(&mCompileButton);
    buttons->addWidget(&mCompileProgress, 1);
    buttons->addWidget(&mCancelButton);
    buttons->addStretch();
    buttons->addWidget(&mFolderButton);

    mScriptStatus.setWordWrap(true);
    auto* box = new QGroupBox("UnrealScript Tools");
    auto* layout = new QVBoxLayout(box);
    layout->addWidget(&mScriptList, 1);
    layout->addLayout(buttons);
    layout->addWidget(&mScriptStatus);
    return box;
}

// Lists the plugin's scripts, and whether UDK has them. The same ones stay checked.
void UdkExpanderWidget::updateScripts() {
    QSet<QString> checked;
    for (const ToolScript& script : checkedScripts()) {
        checked.insert(script.name);
    }

    const QSignalBlocker blocker(mScriptList);
    mScriptList.clear();
    mScripts = ToolScripts::load();
    const UdkFolder udk(mUdkEdit.text());
    for (const ToolScript& script : mScripts) {
        const auto state = mUdkProblem.isEmpty() ? udk.state(script) : UdkFolder::ScriptState::NotInstalled;
        auto* item = new QTreeWidgetItem({ script.name, script.description, mUdkProblem.isEmpty() ? describe(state) : QString() });
        item->setCheckState(NameColumn, checked.contains(script.name) ? Qt::Checked : Qt::Unchecked);
        item->setToolTip(DescriptionColumn, script.description);
        if (state == UdkFolder::ScriptState::Different) {
            item->setToolTip(StateColumn, "The script in UDK differs from the plugin's. Install and Uninstall create a backup of it");
        }
        mScriptList.addTopLevelItem(item);
    }
}

QList<ToolScript> UdkExpanderWidget::checkedScripts() const {
    QList<ToolScript> scripts;
    for (int i = 0; i < mScriptList.topLevelItemCount(); ++i) {
        if (mScriptList.topLevelItem(i)->checkState(NameColumn) == Qt::Checked) {
            scripts.append(mScripts[i]);
        }
    }
    return scripts;
}

void UdkExpanderWidget::onInstallClicked() {
    UdkFolder udk(mUdkEdit.text());
    const QList<ToolScript> scripts = checkedScripts();
    const QString error = udk.install(scripts);
    onScriptsChanged("Installed", scripts, error, udk.backupPath());
}

void UdkExpanderWidget::onUninstallClicked() {
    UdkFolder udk(mUdkEdit.text());
    QList<ToolScript> scripts = checkedScripts();
    scripts.removeIf([&udk](const ToolScript& script) { return udk.state(script) == UdkFolder::ScriptState::NotInstalled; });
    const QString error = udk.uninstall(scripts);
    onScriptsChanged("Uninstalled", scripts, error, udk.backupPath());
}

void UdkExpanderWidget::onScriptsChanged(const QString& action, const QList<ToolScript>& scripts, const QString& error, const QString& backup) {
    mScriptResult = error.isEmpty() ? action + ": " + namesOf(scripts) : error;
    if (!backup.isEmpty()) {
        mScriptResult += "\nBackup: " + QDir::toNativeSeparators(backup);
    }
    if (error.isEmpty()) {
        qCInfo(pluginLog).noquote() << mScriptResult;
    }
    else {
        qCWarning(pluginLog).noquote() << mScriptResult;
    }
    refresh();
}

void UdkExpanderWidget::onCompileClicked() {
    mIsCompiling = true;
    updateState();
    mScriptStatus.setText("Compiling scripts...");
    mScriptStatus.show();
    mBuild.start(UdkFolder(mUdkEdit.text()).compiler());
}

void UdkExpanderWidget::onCompilePackageStarted(const QString& name) {
    mScriptStatus.setText("Compiling scripts: " + name);
}

void UdkExpanderWidget::onCompileFinished(bool, const QString& result) {
    mIsCompiling = false;
    mScriptResult = result;
    refresh();
}

// ---------- state ----------

// Enables what can be used, and says what is missing.
void UdkExpanderWidget::updateState() {
    for (QWidget* widget : std::initializer_list<QWidget*>{ &mUdkEdit, &mUdkButton, &mScriptList }) {
        widget->setEnabled(!mIsCompiling);
    }
    mCompileProgress.setVisible(mIsCompiling);
    mCancelButton.setVisible(mIsCompiling);
    mCancelButton.setEnabled(mIsCompiling);
    if (mIsCompiling) {
        mInstallButton.setEnabled(false);
        mUninstallButton.setEnabled(false);
        mCompileButton.setEnabled(false);
        return;
    }

    const bool isUdkValid = mUdkProblem.isEmpty();
    const UdkFolder udk(mUdkEdit.text());
    const QList<ToolScript> checked = checkedScripts();
    bool isAnyInstalled = false;
    for (const ToolScript& script : checked) {
        isAnyInstalled = isAnyInstalled || (isUdkValid && udk.state(script) != UdkFolder::ScriptState::NotInstalled);
    }
    mInstallButton.setEnabled(isUdkValid && !checked.isEmpty());
    mUninstallButton.setEnabled(isAnyInstalled);
    mCompileButton.setEnabled(isUdkValid && !udk.compiler().isEmpty());
    mFolderButton.setEnabled(QDir(ToolScripts::folder()).exists());

    QStringList status;
    if (!mScriptResult.isEmpty()) {
        status.append(mScriptResult);
    }
    if (mScripts.isEmpty()) {
        status.append("No scripts found in " + QDir::toNativeSeparators(ToolScripts::folder()) + ". Install the plugin from its zip file");
    }
    if (isUdkValid && udk.hasScripts()) {
        if (!udk.isListed()) {
            status.append(QString("DefaultEngine.ini does not list the package %1. Install a script again to add it").arg(UdkFolder::PACKAGE));
        }
        else if (!udk.isCompiled()) {
            status.append("The scripts must be compiled");
        }
    }
    mScriptStatus.setText(status.join("\n"));
    mScriptStatus.setVisible(!status.isEmpty());
}
