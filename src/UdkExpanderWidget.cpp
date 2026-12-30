#include "UdkExpanderWidget.hpp"

#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QSettings>
#include <QVBoxLayout>

#include "icons.hpp"
#include "PluginManifest.hpp"
#include "UdkFolder.hpp"

namespace {

// Not next to the DLL, because the toolkit deletes that folder when it updates the plugin.
QSettings settings() {
    return QSettings("RLMM", PluginManifest::ID);
}

// The UDK that the Dummy Classes plugin uses, or an empty string if it was never used
QString dummyClassesUdkFolder() {
    return QSettings("RLMM", "DummyClasses").value("udk").toString();
}

}

UdkExpanderWidget::UdkExpanderWidget(QWidget* parent) :
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(createUdkBox());
    layout->addStretch();

    refresh();
}

void UdkExpanderWidget::refresh() {
    if (mUdkEdit.text().isEmpty()) {
        mUdkEdit.setText(dummyClassesUdkFolder());
    }
    const QString problem = UdkFolder(mUdkEdit.text()).problem();
    mUdkStatus.setText(problem);
    mUdkStatus.setVisible(!problem.isEmpty());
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
    refresh();
}
