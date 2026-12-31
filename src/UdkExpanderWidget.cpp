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

#include <algorithm>
#include <initializer_list>

#include "icons.hpp"
#include "PluginManifest.hpp"
#include "ToolkitPaths.hpp"
#include "UdkFolder.hpp"

namespace {

// What is logged with this is in the toolkit's log (File > View Log)
Q_LOGGING_CATEGORY(pluginLog, PluginManifest::ID)

enum Column { NameColumn, DescriptionColumn, StateColumn };

// Not next to the DLL, because the toolkit deletes that folder when it updates the plugin.
QSettings settings() {
    return QSettings("RLMM", PluginManifest::ID);
}

// Earlier versions had a UDK folder of their own
void moveUdkSetting() {
    const QString folder = settings().value("udk").toString();
    if (ToolkitPaths::read(ToolkitPaths::UDK).isEmpty() && UdkFolder(folder).problem().isEmpty()) {
        ToolkitPaths::write(ToolkitPaths::UDK, folder);
    }
    settings().remove("udk");
}

QString describe(UdkFolder::ScriptState state) {
    switch (state) {
    case UdkFolder::ScriptState::Installed:
        return "Installed";
    case UdkFolder::ScriptState::Different:
        return "Different version";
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

    connect(&mRepository, &ScriptRepository::finished, this, &UdkExpanderWidget::onRepositoryUpdated);
    connect(&mBuild, &UdkBuild::packageStarted, this, &UdkExpanderWidget::onCompilePackageStarted);
    connect(&mBuild, &UdkBuild::finished, this, &UdkExpanderWidget::onCompileFinished);

    moveUdkSetting();
    refresh();
}

void UdkExpanderWidget::refresh() {
    if (mIsCompiling) {
        return;
    }

    updateUdkFolder();
    mUdkProblem = UdkFolder(mUdkEdit.text()).problem();
    mUdkStatus.setText(mUdkProblem);
    mUdkStatus.setVisible(!mUdkProblem.isEmpty());
    updateScripts();
    updateState();
}

// ---------- UDK ----------

QGroupBox* UdkExpanderWidget::createUdkBox() {
    mUdkEdit.setPlaceholderText("UDK installation folder, e.g. C:\\UDK\\Custom");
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
    // The toolkit and other plugins only get folders that work
    if (folder.isEmpty() || UdkFolder(folder).problem().isEmpty()) {
        ToolkitPaths::write(ToolkitPaths::UDK, folder);
        mSharedUdk = ToolkitPaths::read(ToolkitPaths::UDK);
    }
    mScriptResult.clear();
    refresh();
}

// Shows the toolkit's folder if it was changed on the Home tab or by another plugin.
void UdkExpanderWidget::updateUdkFolder() {
    const QString folder = ToolkitPaths::read(ToolkitPaths::UDK);
    if (folder != mSharedUdk) {
        mSharedUdk = folder;
        mUdkEdit.setText(QDir::toNativeSeparators(folder));
    }
}

// ---------- UnrealScript tools ----------

void UdkExpanderWidget::updateRepositoryOnce() {
    if (!mWasRepositoryUpdated) {
        updateRepository();
    }
}

void UdkExpanderWidget::updateRepository() {
    mWasRepositoryUpdated = true;
    mRepository.update();
    updateState();
}

void UdkExpanderWidget::onRepositoryUpdated(const QString& error) {
    mRepositoryProblem = error;
    refresh();
}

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
    mRefreshButton.setText("Refresh");
    mRefreshButton.setIcon(toolkitIcon("action/refresh"));
    mRefreshButton.setToolTip("Download new and updated scripts from " + ScriptRepository::WEBSITE.toString());
    connect(&mRefreshButton, &QPushButton::clicked, this, &UdkExpanderWidget::updateRepository);
    mFolderButton.setText("Open Folder");
    mFolderButton.setIcon(toolkitIcon("file/folder-open"));
    mFolderButton.setToolTip("Open the folder containing the downloaded scripts");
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
    buttons->addWidget(&mRefreshButton);
    buttons->addWidget(&mFolderButton);

    mScriptStatus.setWordWrap(true);
    auto* box = new QGroupBox("UnrealScript Tools");
    auto* layout = new QVBoxLayout(box);
    layout->addWidget(&mScriptList, 1);
    layout->addLayout(buttons);
    layout->addWidget(&mScriptStatus);
    return box;
}

// Lists the scripts of the repository, and whether UDK has them, then the others that UDK has. The same ones
// stay checked.
void UdkExpanderWidget::updateScripts() {
    QSet<QString> checked;
    for (const ToolScript& script : checkedScripts()) {
        checked.insert(script.name);
    }

    const QSignalBlocker blocker(mScriptList);
    mScriptList.clear();
    mScripts = ToolScripts::load();
    const UdkFolder udk(mUdkEdit.text());
    if (mUdkProblem.isEmpty()) {
        for (const QString& name : udk.scriptNames()) {
            const bool isListed = std::any_of(mScripts.begin(), mScripts.end(), [&name](const ToolScript& script) {
                return script.name.compare(name, Qt::CaseInsensitive) == 0;
                });
            if (!isListed) {
                mScripts.append(ToolScript{ name, "Not in the repository", {} });
            }
        }
    }
    for (const ToolScript& script : mScripts) {
        const auto state = mUdkProblem.isEmpty() ? udk.state(script) : UdkFolder::ScriptState::NotInstalled;
        auto* item = new QTreeWidgetItem({ script.name, script.description, mUdkProblem.isEmpty() ? describe(state) : QString() });
        item->setCheckState(NameColumn, checked.contains(script.name) ? Qt::Checked : Qt::Unchecked);
        item->setToolTip(DescriptionColumn, script.description);
        if (script.path.isEmpty()) {
            item->setText(StateColumn, describe(UdkFolder::ScriptState::Installed));
        }
        else if (state == UdkFolder::ScriptState::Different) {
            item->setToolTip(StateColumn, "The script in UDK is another version, or was modified. Install replaces it and creates a backup");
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
    QList<ToolScript> scripts = checkedScripts();
    scripts.removeIf([](const ToolScript& script) { return script.path.isEmpty(); });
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
    mRefreshButton.setEnabled(!mIsCompiling && !mRepository.isUpdating());
    if (mIsCompiling) {
        mInstallButton.setEnabled(false);
        mUninstallButton.setEnabled(false);
        mCompileButton.setEnabled(false);
        return;
    }

    const bool isUdkValid = mUdkProblem.isEmpty();
    const UdkFolder udk(mUdkEdit.text());
    const QList<ToolScript> checked = checkedScripts();
    bool isAnyAvailable = false;
    bool isAnyInstalled = false;
    for (const ToolScript& script : checked) {
        isAnyAvailable = isAnyAvailable || !script.path.isEmpty();
        isAnyInstalled = isAnyInstalled || (isUdkValid && udk.state(script) != UdkFolder::ScriptState::NotInstalled);
    }
    mInstallButton.setEnabled(isUdkValid && isAnyAvailable);
    mUninstallButton.setEnabled(isAnyInstalled);
    mCompileButton.setEnabled(isUdkValid && !udk.compiler().isEmpty());
    mFolderButton.setEnabled(QDir(ToolScripts::folder()).exists());

    QStringList status;
    if (!mScriptResult.isEmpty()) {
        status.append(mScriptResult);
    }
    if (mRepository.isUpdating()) {
        status.append("Checking for new scripts...");
    }
    else if (!mRepositoryProblem.isEmpty()) {
        status.append("Could not update the scripts: " + mRepositoryProblem);
    }
    if (isUdkValid && !udk.scriptNames().isEmpty()) {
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
