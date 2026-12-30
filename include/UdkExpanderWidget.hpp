#pragma once

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QWidget>

// The content of the plugin's tab
class UdkExpanderWidget : public QWidget {
    Q_OBJECT
public:
    explicit UdkExpanderWidget(QWidget* parent = nullptr);

    // Looks for what has changed outside of the plugin. Called every time that the tab is opened
    void refresh();

private:
    QGroupBox* createUdkBox();

    void setUdkFolder(const QString& folder);

    // UDK
    QLineEdit mUdkEdit;
    QPushButton mUdkButton;
    QLabel mUdkStatus;
};
