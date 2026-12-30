#include "ExamplePluginWidget.hpp"
#include "PluginManifest.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QLoggingCategory>
#include <QSettings>
#include <QUrl>
#include <QVBoxLayout>

namespace {

// What is logged with this is in the toolkit's log (File > View Log), with this name in front of it:
//
//   qCInfo(pluginLog)       something that is worth knowing afterwards
//   qCWarning(pluginLog)    something went wrong, but the plugin can go on
//   qCCritical(pluginLog)   something failed
//   qCDebug(pluginLog)      not in the log, only in the console or the debugger
Q_LOGGING_CATEGORY(pluginLog, PluginManifest::ID)

QSettings settings() {
    return QSettings("RLMM", PluginManifest::ID);
}

// The folder that has TAGame in it. Users set it on the toolkit's Home tab, until then it is empty.
QString rocketLeaguePath() {
    return QSettings("RLMM", "RLMMToolkit").value("rocketLeaguePath").toString();
}

// The toolkit comes with these icons: https://oclero.github.io/qlementine-icons (the 16 px ones)
QIcon toolkitIcon(const QString& name) {
    QIcon icon(":/qlementine/icons/16/" + name + ".svg");
    icon.setIsMask(true);    // The toolkit gives it the color of the text next to it
    return icon;
}

}

ExamplePluginWidget::ExamplePluginWidget(QWidget* parent) :
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(createButtonExample());
    layout->addWidget(createSettingExample());
    layout->addWidget(createFileExample());
    layout->addWidget(createRocketLeagueExample());
    layout->addWidget(createWorkerExample());
    layout->addStretch();
}

// Uninstalling a plugin deletes its widget while the toolkit keeps running, so stop everything
// that still uses the widget here.
ExamplePluginWidget::~ExamplePluginWidget() {
    if (mWorker) {
        mWorker->requestInterruption();
        mWorker->wait();
    }
}

// ---------- example: react to a button ----------

QGroupBox* ExamplePluginWidget::createButtonExample() {
    mCountButton.setText("Click me");
    connect(&mCountButton, &QPushButton::clicked, this, [this]() {
        ++mCount;
        mCountButton.setText(QString("Clicks: %1").arg(mCount));
        qCInfo(pluginLog) << "The button was clicked, clicks:" << mCount;
        });

    auto* box = new QGroupBox("Button");
    auto* layout = new QHBoxLayout(box);
    layout->addWidget(&mCountButton);
    layout->addStretch();
    return box;
}

// ---------- example: remember a setting ----------

QGroupBox* ExamplePluginWidget::createSettingExample() {
    mNameEdit.setPlaceholderText("Text in here is remembered after a restart");
    mNameEdit.setText(settings().value("name").toString());
    connect(&mNameEdit, &QLineEdit::editingFinished, this, [this]() {
        settings().setValue("name", mNameEdit.text());
        });

    auto* box = new QGroupBox("Setting");
    auto* layout = new QHBoxLayout(box);
    layout->addWidget(&mNameEdit);
    return box;
}

// ---------- example: choose a file ----------

QGroupBox* ExamplePluginWidget::createFileExample() {
    mFileButton.setText("Choose a map...");
    mFileButton.setIcon(toolkitIcon("file/folder-open"));
    mFileLabel.setText("No file chosen");
    connect(&mFileButton, &QPushButton::clicked, this, &ExamplePluginWidget::onChooseFileClicked);

    auto* box = new QGroupBox("File");
    auto* layout = new QHBoxLayout(box);
    layout->addWidget(&mFileButton);
    layout->addWidget(&mFileLabel, 1);
    return box;
}

void ExamplePluginWidget::onChooseFileClicked() {
    const QString path = QFileDialog::getOpenFileName(this, "Choose a map", {}, "Maps (*.udk *.upk);;All files (*)");
    if (path.isEmpty()) {
        return;    // Canceled
    }
    mFileLabel.setText(QDir::toNativeSeparators(path));
    qCInfo(pluginLog).noquote() << "Chose" << QDir::toNativeSeparators(path);
}

// ---------- example: use the path of Rocket League ----------

QGroupBox* ExamplePluginWidget::createRocketLeagueExample() {
    mGameButton.setText("Open CookedPCConsole");
    mGameButton.setIcon(toolkitIcon("action/external-link"));
    connect(&mGameButton, &QPushButton::clicked, this, []() {
        const QString folder = rocketLeaguePath() + "/TAGame/CookedPCConsole";
        if (!QDir(folder).exists() || !QDesktopServices::openUrl(QUrl::fromLocalFile(folder))) {
            qCWarning(pluginLog).noquote() << "Could not open" << QDir::toNativeSeparators(folder);
        }
        });

    auto* box = new QGroupBox("Rocket League");
    auto* layout = new QHBoxLayout(box);
    layout->addWidget(&mGameButton);
    layout->addWidget(&mGameLabel, 1);
    return box;
}

// The plugin calls this whenever its tab is opened.
void ExamplePluginWidget::updateRocketLeaguePath() {
    const QString path = rocketLeaguePath();
    mGameButton.setEnabled(!path.isEmpty());
    mGameLabel.setText(path.isEmpty() ? "Set the Rocket League File Path on the Home tab first" : QDir::toNativeSeparators(path));
}

// ---------- example: work in the background ----------

QGroupBox* ExamplePluginWidget::createWorkerExample() {
    mWorkButton.setText("Start");
    mWorkButton.setIcon(toolkitIcon("media/play"));
    mWorkButton.setDefault(true);    // The toolkit makes the main button green
    connect(&mWorkButton, &QPushButton::clicked, this, &ExamplePluginWidget::onStartWorkClicked);
    connect(this, &ExamplePluginWidget::workProgressed, &mWorkProgress, &QProgressBar::setValue);

    auto* box = new QGroupBox("Work in the background");
    auto* layout = new QHBoxLayout(box);
    layout->addWidget(&mWorkButton);
    layout->addWidget(&mWorkProgress, 1);
    return box;
}

// Slow work freezes the whole toolkit unless it runs in a thread of its own.
void ExamplePluginWidget::onStartWorkClicked() {
    mWorkButton.setEnabled(false);

    mWorker.reset(QThread::create([this]() {
        // Do not touch widgets in here. Emit signals instead, Qt delivers them to the UI thread.
        // Logging is fine from any thread.
        qCInfo(pluginLog) << "Work started";
        for (int percent = 0; percent <= 100; percent += 5) {
            if (QThread::currentThread()->isInterruptionRequested()) {
                qCWarning(pluginLog) << "Work was canceled at" << percent << "percent";
                return;
            }
            QThread::msleep(100);    // Your work goes here
            emit workProgressed(percent);
        }
        qCInfo(pluginLog) << "Work finished";
        }));
    connect(mWorker.get(), &QThread::finished, this, [this]() {
        mWorkButton.setEnabled(true);
        });
    mWorker->start();
}
