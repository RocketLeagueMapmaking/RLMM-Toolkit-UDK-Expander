#include "UdkExpanderWidget.hpp"

#include <QVBoxLayout>

UdkExpanderWidget::UdkExpanderWidget(QWidget* parent) :
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addStretch();
}

void UdkExpanderWidget::refresh() {
}
