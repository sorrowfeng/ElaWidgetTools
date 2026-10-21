#include "ElaTabBar.h"

#include <QApplication>
#include <QDrag>
#include <QMimeData>
#include <QMouseEvent>

#include "ElaTabBarPrivate.h"
#include "ElaTabBarStyle.h"
#include "private/qtabbar_p.h"
#include <QTimer>
ElaTabBar::ElaTabBar(QWidget* parent)
    : QTabBar(parent), d_ptr(new ElaTabBarPrivate())
{
    Q_D(ElaTabBar);
    d->q_ptr = this;
    setObjectName("ElaTabBar");
    setMouseTracking(true);
    setStyleSheet("#ElaTabBar{background-color:transparent;}");
    setTabsClosable(true);
    setMovable(true);
    setAcceptDrops(true);
    d->_style = new ElaTabBarStyle(style());
    setStyle(d->_style);

    d->_pTargetScrollOffset = 0;
    d->_tabBarPrivate = dynamic_cast<QTabBarPrivate*>(this->QTabBar::d_ptr.data());
    // 关闭自带滚动按钮，避免 layoutTabs 在 tab 溢出时重置 scrollOffset
    setUsesScrollButtons(false);
    connect(d, &ElaTabBarPrivate::pScrollOffsetChanged, this, [=]() {
        // 动画每帧将偏移应用到 QTabBar 官方滚动机制
        d->_tabBarPrivate->scrollOffset = qRound(d->getScrollOffset());
        update();
    });
    // Qt 内部(refresh/makeVisible 等)修改 scrollOffset 时同步动画状态
    connect(this, &QTabBar::currentChanged, this, [=]() {
        d->setTargetScrollOffset(d->_tabBarPrivate->scrollOffset);
        d->setScrollOffset(d->_tabBarPrivate->scrollOffset);
    });
}

ElaTabBar::~ElaTabBar()
{
    Q_D(ElaTabBar);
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

void ElaTabBar::setTabText(int index, const QString& text)
{
    QTabBar::setTabText(index, text);
    Q_EMIT tabBarTextChanged(index, text);
}

void ElaTabBar::setTabSize(QSize tabSize)
{
    Q_D(ElaTabBar);
    d->_style->setTabSize(tabSize);
}

QSize ElaTabBar::getTabSize() const
{
    Q_D(const ElaTabBar);
    return d->_style->getTabSize();
}

QSize ElaTabBar::sizeHint() const
{
    QSize oldSize = QTabBar::sizeHint();
    QSize newSize = oldSize;
    newSize.setWidth(parentWidget()->maximumWidth());
    return oldSize.expandedTo(newSize);
}

QSize ElaTabBar::minimumSizeHint() const
{
    // useScrollButtons=false 时基类会返回全部 tab 宽度总和，会撑大窗口，宽度最小设为 0 由布局分配
    return {0, QTabBar::minimumSizeHint().height()};
}

void ElaTabBar::tabInserted(int index)
{
    Q_D(ElaTabBar);
    // 基类 addTab 内部先执行 refresh/makeVisible 再调用本虚函数，
    // _tabBarPrivate->scrollOffset 已被重置，动画状态仍是插入前的值
    qreal preScrollOffset = d->getScrollOffset();
    QTabBar::tabInserted(index);
    d->restoreScrollOffset(preScrollOffset);
}

void ElaTabBar::tabRemoved(int index)
{
    Q_D(ElaTabBar);
    // 记录移除前的偏移，基类 removeTab 的 refresh/makeVisible 会把偏移重置回最左
    qreal preScrollOffset = d->getScrollOffset();
    QTabBar::tabRemoved(index);
    // 保留拖出前的偏移，但不超过移除后的最大偏移
    d->restoreScrollOffset(preScrollOffset);
}

void ElaTabBar::mouseMoveEvent(QMouseEvent* event)
{
    QTabBar::mouseMoveEvent(event);
    Q_D(ElaTabBar);
    if (d->_tabBarPrivate->pressedIndex >= 0)
    {
        QPoint currentPos = event->pos();
        if (objectName() == "ElaCustomTabBar" && count() == 1)
        {
            if (!d->_mimeData)
            {
                d->_mimeData = new QMimeData();
                d->_mimeData->setProperty("DragType", "ElaTabBarDrag");
                d->_mimeData->setProperty("ElaTabBarObject", QVariant::fromValue(this));
                d->_mimeData->setProperty("TabSize", d->_style->getTabSize());
                d->_mimeData->setProperty("IsFloatWidget", true);
                QRect currentTabRect = tabRect(currentIndex());
                d->_mimeData->setProperty("DragPos", QPoint(currentPos.x() - currentTabRect.x(), currentPos.y() - currentTabRect.y()));
                Q_EMIT tabDragCreate(d->_mimeData);
                d->_mimeData = nullptr;
            }
        }
        else
        {
            auto& pressTabData = d->_tabBarPrivate->tabList[d->_tabBarPrivate->pressedIndex];
            QRect firstTabRect = tabRect(0);
#if (QT_VERSION > QT_VERSION_CHECK(6, 0, 0))
            QRect pressTabRect = pressTabData->rect;
            if (pressTabRect.right() + pressTabData->dragOffset > width() - firstTabRect.x())
            {
                pressTabData->dragOffset = width() - pressTabRect.right() - firstTabRect.x();
            }
            if (pressTabRect.x() + pressTabData->dragOffset < -firstTabRect.x())
            {
                pressTabData->dragOffset = -pressTabRect.x() - firstTabRect.x();
            }
#else
            QRect pressTabRect = pressTabData.rect;
            if (pressTabRect.right() + pressTabData.dragOffset > width() - firstTabRect.x())
            {
                pressTabData.dragOffset = width() - pressTabRect.right() - firstTabRect.x();
            }
            if (pressTabRect.x() + pressTabData.dragOffset < -firstTabRect.x())
            {
                pressTabData.dragOffset = -pressTabRect.x() - firstTabRect.x();
            }
#endif

            QRect moveRect = rect();
            moveRect.adjust(0, -height(), 0, height());
            if (currentPos.x() < 0 || currentPos.x() > width() || currentPos.y() > moveRect.bottom() || currentPos.y() < moveRect.y())
            {
                if (!d->_mimeData)
                {
                    d->_mimeData = new QMimeData();
                    d->_mimeData->setProperty("DragType", "ElaTabBarDrag");
                    d->_mimeData->setProperty("ElaTabBarObject", QVariant::fromValue(this));
                    d->_mimeData->setProperty("TabSize", d->_style->getTabSize());
                    Q_EMIT tabDragCreate(d->_mimeData);
                    d->_mimeData = nullptr;
                }
            }
        }
    }
}

void ElaTabBar::dragEnterEvent(QDragEnterEvent* event)
{
    Q_D(ElaTabBar);
    if (event->mimeData()->property("DragType").toString() == "ElaTabBarDrag")
    {
        event->acceptProposedAction();
        auto mimeData = const_cast<QMimeData*>(event->mimeData());
        d->_mimeData = mimeData;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        mimeData->setProperty("TabDropIndex", tabAt(event->position().toPoint()));
#else
        mimeData->setProperty("TabDropIndex", tabAt(event->pos()));
#endif
        Q_EMIT tabDragEnter(mimeData);
        qApp->processEvents();
        QMouseEvent pressEvent(QEvent::MouseButtonPress, QPoint(tabRect(currentIndex()).x() + d->_style->getTabSize().width() / 2, 0), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(this, &pressEvent);
        QMouseEvent moveEvent(QEvent::MouseMove, QPoint(event->pos().x(), 0), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(this, &moveEvent);
    }
    QTabBar::dragEnterEvent(event);
}

void ElaTabBar::dragMoveEvent(QDragMoveEvent* event)
{
    Q_D(ElaTabBar);
    if (event->mimeData()->property("DragType").toString() == "ElaTabBarDrag")
    {
        QMouseEvent moveEvent(QEvent::MouseMove, QPoint(event->pos().x(), 0), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(this, &moveEvent);
    }
    QWidget::dragMoveEvent(event);
}

void ElaTabBar::dragLeaveEvent(QDragLeaveEvent* event)
{
    Q_D(ElaTabBar);
    if (d->_mimeData)
    {
        Q_EMIT tabDragLeave(d->_mimeData);
        d->_mimeData = nullptr;
    }
    QMouseEvent releaseEvent(QEvent::MouseButtonRelease, QPoint(-1, -1), QPoint(-1, -1), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(this, &releaseEvent);
    QTabBar::dragLeaveEvent(event);
}

void ElaTabBar::dropEvent(QDropEvent* event)
{
    Q_D(ElaTabBar);
    d->_mimeData = nullptr;
    QMouseEvent releaseEvent(QEvent::MouseButtonRelease, QPoint(-1, -1), QPoint(-1, -1), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(this, &releaseEvent);
    if (objectName() != "ElaCustomTabBar")
    {
        QMimeData* data = const_cast<QMimeData*>(event->mimeData());
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        data->setProperty("TabDropIndex", tabAt(event->position().toPoint()));
#else
        data->setProperty("TabDropIndex", tabAt(event->pos()));
#endif
        Q_EMIT tabDragDrop(data);
    }
    QTabBar::dropEvent(event);
}

void ElaTabBar::wheelEvent(QWheelEvent* event)
{
    Q_D(ElaTabBar);
    // 滚轮平滑横向滚动，不切换 tab
    int maxOffset = qMax(0, d->_tabBarPrivate->tabList.size() * d->_style->getTabSize().width() - width());
    int step = qMax(1, d->_style->getTabSize().width() / 4);
    d->setTargetScrollOffset(qBound(0.0, d->getTargetScrollOffset() - event->angleDelta().y() / 120.0 * step, qreal(maxOffset)));
    d->startScrollAnimation();
    event->accept();
}

void ElaTabBar::resizeEvent(QResizeEvent* event)
{
    QTabBar::resizeEvent(event);
    Q_D(ElaTabBar);
    // 窗口变宽时收敛超出的滚动偏移
    int maxOffset = qMax(0, d->_tabBarPrivate->tabList.size() * d->_style->getTabSize().width() - width());
    d->setTargetScrollOffset(qMin(d->getTargetScrollOffset(), qreal(maxOffset)));
    d->setScrollOffset(qMin(d->getScrollOffset(), qreal(maxOffset)));
    d->_tabBarPrivate->scrollOffset = qRound(d->getScrollOffset());
}

void ElaTabBar::paintEvent(QPaintEvent* event)
{
    Q_D(ElaTabBar);
    // 兜底同步: Qt 内部(moveTab/makeVisible 等)可能已修改 scrollOffset。
    //
    // 这里必须带"值不同才写"的守卫, 否则会退化成 0 延迟自激重绘:
    //   setScrollOffset() 由 Q_PROPERTY_CREATE 宏生成, 是"无条件 Q_EMIT"的;
    //   而本类对 pScrollOffsetChanged 的处理器会调用 update()。Qt 在 paintEvent
    //   内部遇到 update() 时会改为投递 QEvent::UpdateLater(见 qwidget.cpp 的
    //   QWidgetPrivate::update(): WA_WState_InPaintEvent 为真时 postEvent
    //   QUpdateLaterEvent), 于是形成闭环:
    //     paintEvent -> setScrollOffset() -> pScrollOffsetChanged -> update()
    //       -> UpdateLater -> update() -> markDirty -> paintEvent -> ...
    //   实测约 2800 次/秒, 且每一轮都把整个窗口重绘一遍(含 DirectWrite 文字布局),
    //   GUI 线程被占满 ~0.9 核。它的迷惑性在于: Windows 消息队列始终为空
    //   (Qt 的 posted event 被即时消费、不产生 Win32 消息), Resize/Move 也几乎
    //   为零, 所以从"消息洪水/重绘活锁"或"几何抖动"两个方向都查不出来。
    //   QTabBarPrivate::scrollOffset 是 int, 信号处理器正是把它写成
    //   qRound(getScrollOffset()), 因此按同一口径比较即可: 相等就说明已经同步,
    //   不需要再发一次信号。
    if (qRound(d->getScrollOffset()) != d->_tabBarPrivate->scrollOffset)
    {
        d->setScrollOffset(qreal(d->_tabBarPrivate->scrollOffset));
    }
    QSize tabSize = d->_style->getTabSize();
    for (int i = 0; i < d->_tabBarPrivate->tabList.size(); i++)
    {
#if (QT_VERSION > QT_VERSION_CHECK(6, 0, 0))
        d->_tabBarPrivate->tabList[i]->rect = QRect(tabSize.width() * i, d->_tabBarPrivate->tabList[i]->rect.y(), tabSize.width(), tabSize.height());
#else
        d->_tabBarPrivate->tabList[i].rect = QRect(tabSize.width() * i, d->_tabBarPrivate->tabList[i].rect.y(), tabSize.width(), tabSize.height());
#endif
    }
    d->_tabBarPrivate->layoutWidgets();
    QTabBar::paintEvent(event);
}

// 悬停视觉由 ElaTabBarStyle 依据 QStyle::State_MouseOver(或 underMouse())绘制;
// Qt 不会因鼠标进出自动重绘,必须在 Enter/Leave 里 update()。
void ElaTabBar::enterEvent(QEnterEvent* event)
{
    QTabBar::enterEvent(event);
    update();
}

void ElaTabBar::leaveEvent(QEvent* event)
{
    update();
    QTabBar::leaveEvent(event);
}
