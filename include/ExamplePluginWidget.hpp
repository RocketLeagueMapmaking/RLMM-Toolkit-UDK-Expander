#pragma once

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>
#include <QWidget>

#include <memory>

// The content of the plugin's tab. Every group box is an example of its own: keep what you need,
// and delete the rest along with its members.
class ExamplePluginWidget : public QWidget {
    Q_OBJECT
public:
    explicit ExamplePluginWidget(QWidget* parent = nullptr);
    ~ExamplePluginWidget();

    // Users can change it on the toolkit's Home tab at any time
    void updateRocketLeaguePath();

signals:
    void workProgressed(int percent);

private:
    QGroupBox* createButtonExample();
    QGroupBox* createSettingExample();
    QGroupBox* createFileExample();
    QGroupBox* createRocketLeagueExample();
    QGroupBox* createWorkerExample();

    void onChooseFileClicked();
    void onStartWorkClicked();

    // Button
    QPushButton mCountButton;
    int mCount = 0;

    // Setting
    QLineEdit mNameEdit;

    // File
    QPushButton mFileButton;
    QLabel mFileLabel;

    // Rocket League
    QPushButton mGameButton;
    QLabel mGameLabel;

    // Work in the background
    QPushButton mWorkButton;
    QProgressBar mWorkProgress;
    std::unique_ptr<QThread> mWorker;
};
