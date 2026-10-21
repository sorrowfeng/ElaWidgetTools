#include "ElaToolButton.h"

#include <QApplication>
#include <QDebug>
#include <QEvent>
#include <QMouseEvent>
#include <QPropertyAnimation>

#include "ElaIcon.h"
#include "ElaMenu.h"
#include "ElaToolButtonPrivate.h"
#include "ElaToolButtonStyle.h"
ElaToolButton::ElaToolButton(QWidget* parent)
    : QToolButton(parent), d_ptr(new ElaToolButtonPrivate())
{
    Q_D(ElaToolButton);
    d->q_ptr = this;
    setObjectName("ElaToolButton");
    setStyleSheet("#ElaToolButton{background-color:transparent;}");
    setIconSize(QSize(22, 22));
    setPopupMode(QToolButton::InstantPopup);
    d->_toolButtonStyle = new ElaToolButtonStyle(style());
    setStyle(d->_toolButtonStyle);
}

ElaToolButton::~ElaToolButton()
{
    Q_D(ElaToolButton);
    // 本控件自持样式,而应用/父级带样式表时 QWidget::setStyle 会用 QStyleSheetStyle
    // 代理包装它,并把本样式作为代理的 baseStyle 引用;~QWidget 期间的 clearFocus()
    // 仍会经由该代理访问样式对象,若在此处直接 delete 即访问已释放内存而崩溃,
    // 因此延后到事件循环、待代理释放后再销毁。
    if (d->_toolButtonStyle)
    {
        d->_toolButtonStyle->deleteLater();
        d->_toolButtonStyle = nullptr;
    }
}

void ElaToolButton::setBorderRadius(int borderRadius)
{
    Q_D(ElaToolButton);
    d->_toolButtonStyle->setBorderRadius(borderRadius);
    Q_EMIT pBorderRadiusChanged();
}

int ElaToolButton::getBorderRadius() const
{
    Q_D(const ElaToolButton);
    return d->_toolButtonStyle->getBorderRadius();
}

void ElaToolButton::setIsSelected(bool isSelected)
{
    Q_D(ElaToolButton);
    d->_toolButtonStyle->setIsSelected(isSelected);
    Q_EMIT pIsSelectedChanged();
}

bool ElaToolButton::getIsSelected() const
{
    Q_D(const ElaToolButton);
    return d->_toolButtonStyle->getIsSelected();
}

void ElaToolButton::setIsTransparent(bool isTransparent)
{
    Q_D(ElaToolButton);
    d->_toolButtonStyle->setIsTransparent(isTransparent);
    update();
}

bool ElaToolButton::getIsTransparent() const
{
    Q_D(const ElaToolButton);
    return d->_toolButtonStyle->getIsTransparent();
}

// 实例级自定义背景色转发(存于样式对象)
#define ELATOOLBUTTON_FORWARD_COLOR(M)                            \
    void ElaToolButton::set##M(const QColor& color)               \
    {                                                             \
        Q_D(ElaToolButton);                                       \
        d->_toolButtonStyle->set##M(color);                       \
        update();                                                 \
    }                                                             \
    QColor ElaToolButton::get##M() const                          \
    {                                                             \
        Q_D(const ElaToolButton);                                 \
        return d->_toolButtonStyle->get##M();                     \
    }

ELATOOLBUTTON_FORWARD_COLOR(LightDefaultColor)
ELATOOLBUTTON_FORWARD_COLOR(LightHoverColor)
ELATOOLBUTTON_FORWARD_COLOR(LightPressColor)
ELATOOLBUTTON_FORWARD_COLOR(DarkDefaultColor)
ELATOOLBUTTON_FORWARD_COLOR(DarkHoverColor)
ELATOOLBUTTON_FORWARD_COLOR(DarkPressColor)

void ElaToolButton::setMenu(ElaMenu* menu)
{
    if (!menu || menu == this->menu())
    {
        return;
    }
    menu->setMenuItemHeight(27);
    QToolButton::setMenu(menu);
    // 预 polish:让菜单在首次弹出前完成字体/尺寸计算,避免首帧尺寸异常
    // (macOS 上表现为第一次弹出偏大,第二次才正常)
    menu->ensurePolished();
    menu->installEventFilter(this);
}

void ElaToolButton::setElaIcon(ElaIconType::IconName icon)
{
    setProperty("ElaIconType", QChar((unsigned short)icon));
    setIcon(ElaIcon::getInstance()->getElaIcon(ElaIconType::Broom, 1));
}

void ElaToolButton::setElaIcon(ElaIconType::IconName icon, int rotate)
{
    setElaIcon(icon);
    setProperty("ElaIconRotate", rotate);
}

// 悬停底色由 ElaToolButtonStyle 依据 QStyle::State_MouseOver 绘制,而该状态来自
// underMouse();Qt 不会因鼠标进出自动重绘,必须在 Enter/Leave 里 update()。
// (ElaToolButton 继承的是 QToolButton,不是 ElaPushButton,需单独处理)
void ElaToolButton::enterEvent(QEnterEvent* event)
{
    QToolButton::enterEvent(event);
    update();
}

void ElaToolButton::leaveEvent(QEvent* event)
{
    update();
    QToolButton::leaveEvent(event);
}

bool ElaToolButton::eventFilter(QObject* watched, QEvent* event)
{
    Q_D(ElaToolButton);
    if (watched == menu())
    {
        switch (event->type())
        {
        case QEvent::Show:
        {
            //指示器动画
            QPropertyAnimation* rotateAnimation = new QPropertyAnimation(d->_toolButtonStyle, "pExpandIconRotate");
            connect(rotateAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
                update();
            });
            rotateAnimation->setDuration(300);
            rotateAnimation->setEasingCurve(QEasingCurve::InOutSine);
            rotateAnimation->setStartValue(d->_toolButtonStyle->getExpandIconRotate());
            rotateAnimation->setEndValue(-180);
            rotateAnimation->start(QAbstractAnimation::DeleteWhenStopped);
            break;
        }
        case QEvent::Hide:
        {
            //指示器动画
            QPropertyAnimation* rotateAnimation = new QPropertyAnimation(d->_toolButtonStyle, "pExpandIconRotate");
            connect(rotateAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
                update();
            });
            rotateAnimation->setDuration(300);
            rotateAnimation->setEasingCurve(QEasingCurve::InOutSine);
            rotateAnimation->setStartValue(d->_toolButtonStyle->getExpandIconRotate());
            rotateAnimation->setEndValue(0);
            rotateAnimation->start(QAbstractAnimation::DeleteWhenStopped);
            QMouseEvent focusEvent(QEvent::MouseButtonPress, QPoint(-1, -1), QPoint(-1, -1), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(parentWidget(), &focusEvent);
            break;
        }
        default:
        {
            break;
        }
        }
    }
    return QObject::eventFilter(watched, event);
}
