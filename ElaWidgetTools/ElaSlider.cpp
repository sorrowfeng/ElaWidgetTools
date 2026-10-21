#include "ElaSlider.h"

#include <QEvent>

#include "ElaSliderStyle.h"
ElaSlider::ElaSlider(QWidget* parent)
    : QSlider(parent)
{
    setOrientation(Qt::Horizontal);
    setStyle(new ElaSliderStyle(style()));
}

ElaSlider::ElaSlider(Qt::Orientation orientation, QWidget* parent)
    : QSlider(orientation, parent)
{
    setStyle(new ElaSliderStyle(style()));
}

ElaSlider::~ElaSlider()
{
    delete this->style();
}

// 悬停视觉由 ElaSliderStyle 依据 QStyle::State_MouseOver(或 underMouse())绘制;
// Qt 不会因鼠标进出自动重绘,必须在 Enter/Leave 里 update()。
void ElaSlider::enterEvent(QEnterEvent* event)
{
    QSlider::enterEvent(event);
    update();
}

void ElaSlider::leaveEvent(QEvent* event)
{
    update();
    QSlider::leaveEvent(event);
}
