#pragma once

#include <QIcon>
#include <QString>
#include <QWidget>

// The toolkit comes with these icons: https://oclero.github.io/qlementine-icons (the 16 px ones).
// It gives them the color of the text next to them on buttons.
QIcon toolkitIcon(const QString& name);

// An icon on its own, in the color of the text
class IconLabel : public QWidget {
public:
    explicit IconLabel(const QString& name, QWidget* parent = nullptr);

    void setIcon(const QString& name);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QIcon mIcon;
};
