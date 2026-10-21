#include "ElaDoubleSpinBox.h"

#include "ElaDoubleSpinBoxPrivate.h"
#include "ElaMenu.h"
#include "ElaSpinBoxStyle.h"
#include "ElaTheme.h"

#include <QContextMenuEvent>
#include <QLineEdit>
#include <QPainter>
#include <QPropertyAnimation>

namespace {
// macOS 的 QMacStyle 会给带样式表的 QLineEdit 仍画一层原生边框,显式去掉;
// 其它平台保持原样式。
QString lineEditStyleSheet(bool withLeftPadding)
{
#ifdef Q_OS_MACOS
    const QString base = QStringLiteral("background-color:transparent;border:none;");
#else
    const QString base = QStringLiteral("background-color:transparent;");
#endif
    return withLeftPadding ? base + QStringLiteral("padding-left:10px;padding-bottom:3px;")
                           : base + QStringLiteral("padding-bottom:3px;");
}
}  // namespace

ElaDoubleSpinBox::ElaDoubleSpinBox(QWidget* parent)
    : QDoubleSpinBox(parent), d_ptr(new ElaDoubleSpinBoxPrivate())
{
    Q_D(ElaDoubleSpinBox);
    d->q_ptr = this;
    d->_pExpandMarkWidth = 0;
    setFixedSize(115, 35);
    d->_style = new ElaSpinBoxStyle(style());
    setStyle(d->_style);
    lineEdit()->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
#ifdef Q_OS_MACOS
    // macOS 获得焦点时会画一层原生蓝色 focus ring,样式表 border 去不掉,
    // 显式关闭控件与内部 QLineEdit 的 focus rect。
    lineEdit()->setAttribute(Qt::WA_MacShowFocusRect, false);
    setAttribute(Qt::WA_MacShowFocusRect, false);
#endif
    lineEdit()->setStyleSheet(lineEditStyleSheet(true));
    d->onThemeChanged(eTheme->getThemeMode());
    connect(eTheme, &ElaTheme::themeModeChanged, d, &ElaDoubleSpinBoxPrivate::onThemeChanged);
}

ElaDoubleSpinBox::~ElaDoubleSpinBox()
{
    Q_D(ElaDoubleSpinBox);
    // 本控件自持样式,而应用/父级带样式表时 QWidget::setStyle 会用 QStyleSheetStyle
    // 代理包装它,并把本样式作为代理的 baseStyle 引用;~QWidget 期间的 clearFocus()
    // 仍会经由该代理访问样式对象,若在此处直接 delete 即访问已释放内存而崩溃,
    // 因此延后到事件循环、待代理释放后再销毁。
    if (d->_style)
    {
        d->_style->deleteLater();
        d->_style = nullptr;
    }
}

void ElaDoubleSpinBox::setButtonMode(ElaSpinBoxType::ButtonMode buttonMode)
{
    Q_D(ElaDoubleSpinBox);
    if (buttonMode != ElaSpinBoxType::NoButtons && minimumWidth() < 90)
    {
        setMinimumWidth(90);
    }
    d->_style->setButtonMode(buttonMode);
    switch (buttonMode)
    {
    case ElaSpinBoxType::Inline:
    {
        lineEdit()->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        lineEdit()->setStyleSheet(lineEditStyleSheet(true));
        break;
    }
    case ElaSpinBoxType::Compact:
    case ElaSpinBoxType::Side:
    case ElaSpinBoxType::PMSide:
    {
        lineEdit()->setAlignment(Qt::AlignCenter);
        lineEdit()->setStyleSheet(lineEditStyleSheet(false));
        break;
    }
    case ElaSpinBoxType::NoButtons:
    {
        break;
    }
    }
    d->onThemeChanged(eTheme->getThemeMode());
    setFrame(hasFrame());
    Q_EMIT pButtonModeChanged();
}

ElaSpinBoxType::ButtonMode ElaDoubleSpinBox::getButtonMode() const
{
    Q_D(const ElaDoubleSpinBox);
    return d->_style->getButtonMode();
}

void ElaDoubleSpinBox::focusInEvent(QFocusEvent* event)
{
    Q_D(ElaDoubleSpinBox);
    if (event->reason() == Qt::MouseFocusReason)
    {
        QPropertyAnimation* markAnimation = new QPropertyAnimation(d, "pExpandMarkWidth");
        connect(markAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
            update();
        });
        markAnimation->setDuration(300);
        markAnimation->setEasingCurve(QEasingCurve::InOutSine);
        markAnimation->setStartValue(d->_pExpandMarkWidth);
        markAnimation->setEndValue(width() / 2 - 3);
        markAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    }
    QDoubleSpinBox::focusInEvent(event);
}

void ElaDoubleSpinBox::focusOutEvent(QFocusEvent* event)
{
    Q_D(ElaDoubleSpinBox);
    if (event->reason() != Qt::PopupFocusReason)
    {
        QPropertyAnimation* markAnimation = new QPropertyAnimation(d, "pExpandMarkWidth");
        connect(markAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
            update();
        });
        markAnimation->setDuration(300);
        markAnimation->setEasingCurve(QEasingCurve::InOutSine);
        markAnimation->setStartValue(d->_pExpandMarkWidth);
        markAnimation->setEndValue(0);
        markAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    }
    QDoubleSpinBox::focusOutEvent(event);
}

void ElaDoubleSpinBox::paintEvent(QPaintEvent* event)
{
    Q_D(ElaDoubleSpinBox);
    QDoubleSpinBox::paintEvent(event);
    QPainter painter(this);
    painter.save();
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(ElaThemeColor(d->_themeMode, PrimaryNormal));
    painter.drawRoundedRect(QRectF(width() / 2 - d->_pExpandMarkWidth, height() - 2.5, d->_pExpandMarkWidth * 2, 2.5), 2, 2);
    painter.restore();
}

void ElaDoubleSpinBox::contextMenuEvent(QContextMenuEvent* event)
{
    Q_D(ElaDoubleSpinBox);
    ElaMenu* menu = d->_createStandardContextMenu();
    if (!menu)
    {
        return;
    }
    menu->addSeparator();
    const uint se = stepEnabled();
    QAction* up = menu->addElaIconAction(ElaIconType::Plus, tr("增加"));
    up->setEnabled(se & StepUpEnabled);
    QAction* down = menu->addElaIconAction(ElaIconType::Minus, tr("减少"));
    down->setEnabled(se & StepDownEnabled);
    menu->addSeparator();

    const QAbstractSpinBox* that = this;
    const QPoint pos = (event->reason() == QContextMenuEvent::Mouse)
                           ? event->globalPos()
                           : mapToGlobal(QPoint(event->pos().x(), 0)) + QPoint(width() / 2, height() / 2);
    const QAction* action = menu->exec(pos);
    delete menu;
    if (that && action)
    {
        if (action == up)
        {
            stepBy(1);
        }
        else if (action == down)
        {
            stepBy(-1);
        }
    }
    event->accept();
}

// 悬停视觉由 ElaDoubleSpinBoxStyle 依据 QStyle::State_MouseOver(或 underMouse())绘制;
// Qt 不会因鼠标进出自动重绘,必须在 Enter/Leave 里 update()。
void ElaDoubleSpinBox::enterEvent(QEnterEvent* event)
{
    QDoubleSpinBox::enterEvent(event);
    update();
}

void ElaDoubleSpinBox::leaveEvent(QEvent* event)
{
    update();
    QDoubleSpinBox::leaveEvent(event);
}
