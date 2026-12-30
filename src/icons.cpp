#include "icons.hpp"

#include <QPainter>
#include <QPalette>
#include <QPixmap>

QIcon toolkitIcon(const QString& name) {
    QIcon icon(":/qlementine/icons/16/" + name + ".svg");
    icon.setIsMask(true);
    return icon;
}

IconLabel::IconLabel(const QString& name, QWidget* parent) :
    QWidget(parent),
    mIcon(toolkitIcon(name))
{
    setFixedSize(16, 16);
}

void IconLabel::setIcon(const QString& name) {
    mIcon = toolkitIcon(name);
    update();
}

void IconLabel::paintEvent(QPaintEvent*) {
    QPixmap pixmap = mIcon.pixmap(size(), devicePixelRatioF());
    if (pixmap.isNull()) {
        return;    // Older versions of the toolkit do not have icons
    }
    {
        QPainter painter(&pixmap);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(rect(), palette().color(QPalette::WindowText));
    }
    QPainter(this).drawPixmap(rect(), pixmap);
}
