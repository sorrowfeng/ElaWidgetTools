#include "ElaComboBox.h"

#include "ElaComboBoxStyle.h"
#include "ElaScrollBar.h"
#include "ElaTheme.h"
#include "private/ElaComboBoxPrivate.h"
#include <QAbstractItemView>
#include <QApplication>
#include <QFrame>
#include <QLayout>
#include <QLineEdit>
#include <QListView>
#include <QMouseEvent>
#include <QPalette>
#include <QPropertyAnimation>
#include <QGuiApplication>
#include <QScreen>
namespace
{
// 下拉弹层的屏幕坐标:锚定在控件下方(留 3px 间距),下方不够则翻到上方,
// 再按屏幕可用区域把左右夹在屏内。
// 为什么不直接用基类算出来的位置:弹层矩形来自样式(SC_ComboBoxListBoxPopup),
// QWindowsStyle / QMacStyle / QFusionStyle 三家算法不同。Linux 默认 Fusion 下
// 基类给出的 y 落在控件顶部,表现为下拉框把控件本体整个盖住,而这里只 +3 的
// 微调根本救不回来,因此非 Windows 平台一律自己锚定。
QPoint elaComboBoxPopupPos(const QWidget* combo, int popupHeight, int popupWidth)
{
    const QPoint anchor = combo->mapToGlobal(QPoint(0, 0));
    const QScreen* screen = QGuiApplication::screenAt(anchor);
    if (!screen)
    {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect area = screen ? screen->availableGeometry() : QRect(anchor, QSize(1024, 768));
    const int gap = 3;

    int y = anchor.y() + combo->height() + gap;
    if (y + popupHeight > area.bottom() + 1)
    {
        const int above = anchor.y() - popupHeight - gap;
        // 上方放得下就翻上去,上下都放不下就贴住屏幕底部(交给视图内部滚动)
        y = (above >= area.top()) ? above : qMax(area.top(), area.bottom() + 1 - popupHeight);
    }
    const int maxX = qMax(area.left(), area.right() + 1 - popupWidth);
    const int x = qBound(area.left(), anchor.x(), maxX);
    return QPoint(x, y);
}
}  // namespace

Q_PROPERTY_CREATE_Q_CPP(ElaComboBox, int, BorderRadius)
ElaComboBox::ElaComboBox(QWidget* parent)
    : QComboBox(parent), d_ptr(new ElaComboBoxPrivate())
{
    Q_D(ElaComboBox);
    d->q_ptr = this;
    d->_pBorderRadius = 3;
    d->_themeMode = eTheme->getThemeMode();
    setObjectName("ElaComboBox");
    setFixedHeight(35);
    d->_comboBoxStyle = new ElaComboBoxStyle(style());
    setStyle(d->_comboBoxStyle);

    //调用view 让container初始化
    setView(new QListView(this));
    QAbstractItemView* comboBoxView = this->view();
    comboBoxView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    ElaScrollBar* scrollBar = new ElaScrollBar(this);
    comboBoxView->setVerticalScrollBar(scrollBar);
    ElaScrollBar* floatVScrollBar = new ElaScrollBar(scrollBar, comboBoxView);
    floatVScrollBar->setIsAnimation(true);
    comboBoxView->setAutoScroll(false);
    comboBoxView->setSelectionMode(QAbstractItemView::NoSelection);
    comboBoxView->setObjectName("ElaComboBoxView");
#ifdef Q_OS_MACOS
    // macOS:不要给下拉视图设样式表——否则整棵子树被 QStyleSheetStyle 接管,
    // 下拉右侧的 ElaScrollBar 会退化成系统默认滚动条(带箭头,与 ScrollPage 不一致)。
    // 改用调色板把视图背景设为透明。
    comboBoxView->setFrameShape(QFrame::NoFrame);
    comboBoxView->setAutoFillBackground(false);
    comboBoxView->viewport()->setAutoFillBackground(false);
    {
        QPalette vp = comboBoxView->palette();
        vp.setColor(QPalette::Base, Qt::transparent);
        vp.setColor(QPalette::Window, Qt::transparent);
        comboBoxView->setPalette(vp);
        comboBoxView->viewport()->setPalette(vp);
    }
#else
    comboBoxView->setStyleSheet("#ElaComboBoxView{background-color:transparent;}");
#endif
    comboBoxView->setStyle(d->_comboBoxStyle);
    QWidget* container = this->findChild<QFrame*>();
    if (container)
    {
        container->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
        container->setAttribute(Qt::WA_TranslucentBackground);
        container->setAutoFillBackground(false);
        container->setObjectName("ElaComboBoxContainer");
        container->setStyle(d->_comboBoxStyle);
        QLayout* layout = container->layout();
        while (layout->count())
        {
            layout->takeAt(0);
        }
        layout->addWidget(view());
#ifdef Q_OS_MACOS
        // macOS:顶部边距与底部一致(原来顶部为 0,视觉上偏上)
        layout->setContentsMargins(6, 6, 6, 6);
#else
        layout->setContentsMargins(6, 0, 6, 6);
#endif
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        container->setStyleSheet("background-color:transparent;");
#endif
#endif
    }
    QComboBox::setMaxVisibleItems(5);
    connect(eTheme, &ElaTheme::themeModeChanged, d, &ElaComboBoxPrivate::onThemeChanged);
}

ElaComboBox::~ElaComboBox()
{
    Q_D(ElaComboBox);
    // 本控件自持样式,而应用/父级带样式表时 QWidget::setStyle 会用 QStyleSheetStyle
    // 代理包装它,并把本样式作为代理的 baseStyle 引用;~QWidget 期间的 clearFocus()
    // 仍会经由该代理访问样式对象,若在此处直接 delete 即访问已释放内存而崩溃,
    // 因此延后到事件循环、待代理释放后再销毁。
    if (d->_comboBoxStyle)
    {
        d->_comboBoxStyle->deleteLater();
        d->_comboBoxStyle = nullptr;
    }
}

void ElaComboBox::setEditable(bool editable)
{
    Q_D(ElaComboBox);
    QComboBox::setEditable(editable);
    if (editable)
    {
        lineEdit()->setStyle(d->_comboBoxStyle);
        d->onThemeChanged(d->_themeMode);
    }
}

void ElaComboBox::showPopup()
{
    Q_D(ElaComboBox);
    bool oldAnimationEffects = qApp->isEffectEnabled(Qt::UI_AnimateCombo);
    qApp->setEffectEnabled(Qt::UI_AnimateCombo, false);
    QComboBox::showPopup();
    qApp->setEffectEnabled(Qt::UI_AnimateCombo, oldAnimationEffects);
    // 隐藏 QComboBox 私有的上下滚动按钮(QComboBoxPrivateScroller):
    // 在 Ela 自绘弹层里它位置/样式错乱,表现为顶部的"白色方块 + 箭头"。
    if (QWidget* container = this->findChild<QFrame*>())
    {
        const auto children = container->findChildren<QWidget*>();
        for (QWidget* w : children)
        {
            if (w->inherits("QComboBoxPrivateScroller"))
            {
                w->hide();
            }
        }
    }
    if (count() > 0)
    {
        QWidget* container = this->findChild<QFrame*>();
        if (container)
        {
            int containerHeight = 0;
            if (count() >= maxVisibleItems())
            {
                containerHeight = maxVisibleItems() * 35 + 8;
            }
            else
            {
                containerHeight = count() * 35 + 8;
            }
            view()->resize(view()->width(), containerHeight - 8);
#if defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
            // QMacStyle / QFusionStyle 给出的 container 坐标都会错位
            // (Linux/Fusion 直接落在控件顶部),按控件自身位置锚定到下方
            const int popupWidth = container->width() > 0 ? container->width() : width();
            container->move(elaComboBoxPopupPos(this, containerHeight, popupWidth));
#else
            container->move(container->x(), container->y() + 3);
#endif
            QLayout* layout = container->layout();
            while (layout->count())
            {
                layout->takeAt(0);
            }
            QPropertyAnimation* fixedSizeAnimation = new QPropertyAnimation(container, "maximumHeight");
            connect(fixedSizeAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
                container->setFixedHeight(value.toUInt());
            });
            fixedSizeAnimation->setStartValue(1);
            fixedSizeAnimation->setEndValue(containerHeight);
            fixedSizeAnimation->setEasingCurve(QEasingCurve::OutCubic);
            fixedSizeAnimation->setDuration(400);
            fixedSizeAnimation->start(QAbstractAnimation::DeleteWhenStopped);

            QPropertyAnimation* viewPosAnimation = new QPropertyAnimation(view(), "pos");
            connect(viewPosAnimation, &QPropertyAnimation::finished, this, [=]() {
                d->_isAllowHidePopup = true;
                layout->addWidget(view());
            });
            QPoint viewPos = view()->pos();
            viewPosAnimation->setStartValue(QPoint(viewPos.x(), viewPos.y() - view()->height()));
            viewPosAnimation->setEndValue(viewPos);
            viewPosAnimation->setEasingCurve(QEasingCurve::OutCubic);
            viewPosAnimation->setDuration(400);
            viewPosAnimation->start(QAbstractAnimation::DeleteWhenStopped);
        }
        //指示器动画
        QPropertyAnimation* rotateAnimation = new QPropertyAnimation(d->_comboBoxStyle, "pExpandIconRotate");
        connect(rotateAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
            update();
        });
        rotateAnimation->setDuration(300);
        rotateAnimation->setEasingCurve(QEasingCurve::InOutSine);
        rotateAnimation->setStartValue(d->_comboBoxStyle->getExpandIconRotate());
        rotateAnimation->setEndValue(-180);
        rotateAnimation->start(QAbstractAnimation::DeleteWhenStopped);
        QPropertyAnimation* markAnimation = new QPropertyAnimation(d->_comboBoxStyle, "pExpandMarkWidth");
        markAnimation->setDuration(300);
        markAnimation->setEasingCurve(QEasingCurve::InOutSine);
        markAnimation->setStartValue(d->_comboBoxStyle->getExpandMarkWidth());
        markAnimation->setEndValue(width() / 2 - d->_pBorderRadius - 6);
        markAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void ElaComboBox::hidePopup()
{
    Q_D(ElaComboBox);
#ifdef Q_OS_MACOS
    if (d->_isAllowHidePopup)
    {
        QWidget* container = this->findChild<QFrame*>();
        if (container)
        {
            // 视图重新入布局并复原容器高度,避免下次弹出出现白色残块
            QLayout* layout = container->layout();
            while (layout->count())
                layout->takeAt(0);
            layout->addWidget(view());
            container->setMinimumHeight(0);
            container->setMaximumHeight(QWIDGETSIZE_MAX);
        }
        // 指示器复位动画(蓝色横条 + 箭头旋转),保留原 300ms 缓动
        QPropertyAnimation* rotateAnimation =
            new QPropertyAnimation(d->_comboBoxStyle, "pExpandIconRotate");
        connect(rotateAnimation, &QPropertyAnimation::valueChanged, this,
                [=](const QVariant&) { update(); });
        rotateAnimation->setDuration(300);
        rotateAnimation->setEasingCurve(QEasingCurve::InOutSine);
        rotateAnimation->setStartValue(d->_comboBoxStyle->getExpandIconRotate());
        rotateAnimation->setEndValue(0);
        rotateAnimation->start(QAbstractAnimation::DeleteWhenStopped);

        QPropertyAnimation* markAnimation =
            new QPropertyAnimation(d->_comboBoxStyle, "pExpandMarkWidth");
        connect(markAnimation, &QPropertyAnimation::valueChanged, this,
                [=](const QVariant&) { update(); });
        markAnimation->setDuration(300);
        markAnimation->setEasingCurve(QEasingCurve::InOutSine);
        markAnimation->setStartValue(d->_comboBoxStyle->getExpandMarkWidth());
        markAnimation->setEndValue(0);
        markAnimation->start(QAbstractAnimation::DeleteWhenStopped);

        d->_isAllowHidePopup = false;
    }
    // 不再走自定义收起动画(视图上移+容器压扁会在收起后二次闪现)
    QComboBox::hidePopup();
    return;
#endif
    if (d->_isAllowHidePopup)
    {
        QWidget* container = this->findChild<QFrame*>();
        int containerHeight = container->height();
        if (container)
        {
            QLayout* layout = container->layout();
            while (layout->count())
            {
                layout->takeAt(0);
            }
            QPropertyAnimation* viewPosAnimation = new QPropertyAnimation(view(), "pos");
            connect(viewPosAnimation, &QPropertyAnimation::finished, this, [=]() {
                layout->addWidget(view());
                QMouseEvent focusEvent(QEvent::MouseButtonPress, QPoint(-1, -1), QPoint(-1, -1), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
                QApplication::sendEvent(parentWidget(), &focusEvent);
                QComboBox::hidePopup();
                container->setFixedHeight(containerHeight);
            });
            QPoint viewPos = view()->pos();
            connect(viewPosAnimation, &QPropertyAnimation::finished, this, [=]() {
                view()->move(viewPos);
            });
            viewPosAnimation->setStartValue(viewPos);
            viewPosAnimation->setEndValue(QPoint(viewPos.x(), viewPos.y() - view()->height()));
            viewPosAnimation->setEasingCurve(QEasingCurve::InCubic);
            viewPosAnimation->start(QAbstractAnimation::DeleteWhenStopped);

            QPropertyAnimation* fixedSizeAnimation = new QPropertyAnimation(container, "maximumHeight");
            connect(fixedSizeAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
                container->setFixedHeight(value.toUInt());
            });
            fixedSizeAnimation->setStartValue(container->height());
            fixedSizeAnimation->setEndValue(1);
            fixedSizeAnimation->setEasingCurve(QEasingCurve::InCubic);
            fixedSizeAnimation->start(QAbstractAnimation::DeleteWhenStopped);
            d->_isAllowHidePopup = false;
        }
        //指示器动画
        QPropertyAnimation* rotateAnimation = new QPropertyAnimation(d->_comboBoxStyle, "pExpandIconRotate");
        connect(rotateAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) {
            update();
        });
        rotateAnimation->setDuration(300);
        rotateAnimation->setEasingCurve(QEasingCurve::InOutSine);
        rotateAnimation->setStartValue(d->_comboBoxStyle->getExpandIconRotate());
        rotateAnimation->setEndValue(0);
        rotateAnimation->start(QAbstractAnimation::DeleteWhenStopped);
        QPropertyAnimation* markAnimation = new QPropertyAnimation(d->_comboBoxStyle, "pExpandMarkWidth");
        markAnimation->setDuration(300);
        markAnimation->setEasingCurve(QEasingCurve::InOutSine);
        markAnimation->setStartValue(d->_comboBoxStyle->getExpandMarkWidth());
        markAnimation->setEndValue(0);
        markAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

// 同 ElaToolButton:hover 由 ElaComboBoxStyle 依 QStyle::State_MouseOver 绘制,
// 需要 Enter/Leave 主动重绘,否则鼠标悬停没有反馈。
void ElaComboBox::enterEvent(QEnterEvent* event)
{
    QComboBox::enterEvent(event);
    update();
}

void ElaComboBox::leaveEvent(QEvent* event)
{
    update();
    QComboBox::leaveEvent(event);
}

void ElaComboBox::paintEvent(QPaintEvent* event)
{
    Q_D(ElaComboBox);
    const QColor basicText = ElaThemeColor(d->_themeMode, BasicText);
    // 编辑态与选择态均需自愈:LineEdit 或控件 palette 的文字色落后于主题时同步刷新
    if ((lineEdit() && lineEdit()->palette().color(QPalette::Text) != basicText) ||
        (!lineEdit() && palette().color(QPalette::Text) != basicText))
    {
        d->onThemeChanged(d->_themeMode);
    }
    QComboBox::paintEvent(event);
}

// 实例级自定义背景色转发(存于样式对象)
#define ELACOMBOBOX_FORWARD_COLOR(M)                              \
    void ElaComboBox::set##M(const QColor& color)                 \
    {                                                             \
        Q_D(ElaComboBox);                                         \
        d->_comboBoxStyle->set##M(color);                         \
        update();                                                 \
    }                                                             \
    QColor ElaComboBox::get##M() const                            \
    {                                                             \
        Q_D(const ElaComboBox);                                   \
        return d->_comboBoxStyle->get##M();                       \
    }

ELACOMBOBOX_FORWARD_COLOR(LightDefaultColor)
ELACOMBOBOX_FORWARD_COLOR(LightHoverColor)
ELACOMBOBOX_FORWARD_COLOR(LightPressColor)
ELACOMBOBOX_FORWARD_COLOR(DarkDefaultColor)
ELACOMBOBOX_FORWARD_COLOR(DarkHoverColor)
ELACOMBOBOX_FORWARD_COLOR(DarkPressColor)

