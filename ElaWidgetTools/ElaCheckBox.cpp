#include "ElaCheckBox.h"

#include "ElaApplication.h"
#include "ElaCheckBoxStyle.h"
ElaCheckBox::ElaCheckBox(QWidget* parent)
    : QCheckBox(parent)
{
    _pBorderRadius = 3;
    setMouseTracking(true);
    setObjectName("ElaCheckBox");
    setStyle(new ElaCheckBoxStyle(style()));
    QFont font = this->font();
    font.setPixelSize(eApp->getFontPixelSize() + 2);
    setFont(font);
}

ElaCheckBox::ElaCheckBox(const QString& text, QWidget* parent)
    : ElaCheckBox(parent)
{
    setText(text);
}

ElaCheckBox::~ElaCheckBox()
{
    delete this->style();
}

// 悬停视觉由 ElaCheckBoxStyle 依据 QStyle::State_MouseOver(或 underMouse())绘制;
// Qt 不会因鼠标进出自动重绘,必须在 Enter/Leave 里 update()。
void ElaCheckBox::enterEvent(QEnterEvent* event)
{
    QCheckBox::enterEvent(event);
    update();
}

void ElaCheckBox::leaveEvent(QEvent* event)
{
    update();
    QCheckBox::leaveEvent(event);
}
