#include "ElaTabWidget.h"

#include "ElaTabBar.h"
#include "ElaTabWidgetPrivate.h"
#include <QDebug>
#include <QDrag>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include "ElaToolButton.h"

#include <QHBoxLayout>
#include <QResizeEvent>
#include <QToolButton>
Q_PROPERTY_CREATE_Q_CPP(ElaTabWidget, bool, IsTabTransparent);
Q_PROPERTY_CREATE_Q_CPP(ElaTabWidget, bool, IsContainerAcceptDrops);
Q_PROPERTY_CREATE_Q_CPP(ElaTabWidget, QSize, FloatWidgetSize)
ElaTabWidget::ElaTabWidget(QWidget* parent)
    : QTabWidget(parent), d_ptr(new ElaTabWidgetPrivate())
{
    Q_D(ElaTabWidget);
    d->q_ptr = this;
    d->_pIsContainerAcceptDrops = false;
    d->_pIsTabTransparent = false;
    d->_pFloatWidgetSize = QSize(700, 500);
    setObjectName("ElaTabWidget");
    setAcceptDrops(true);
    d->_tabBar = new ElaTabBar(this);
    setTabBar(d->_tabBar);
    d->_tabDragCreateConnection = connect(d->_tabBar, &ElaTabBar::tabDragCreate, d, &ElaTabWidgetPrivate::onTabDragCreate);
    connect(d->_tabBar, &ElaTabBar::tabDragEnter, d, &ElaTabWidgetPrivate::onTabDragEnter);
    connect(d->_tabBar, &ElaTabBar::tabDragLeave, d, &ElaTabWidgetPrivate::onTabDragLeave);
    connect(d->_tabBar, &ElaTabBar::tabDragDrop, d, &ElaTabWidgetPrivate::onTabDragDrop);
    connect(d->_tabBar, &ElaTabBar::tabCloseRequested, d, &ElaTabWidgetPrivate::onTabCloseRequested);
    d->_tabBar->installEventFilter(this);
    connect(d->_tabBar, &ElaTabBar::currentChanged, this, [=](int index) {
        if (index < 0)
        {
            return;
        }
        Q_EMIT currentWidgetChanged(widget(index));
    });
}

ElaTabWidget::~ElaTabWidget()
{
    Q_D(ElaTabWidget);
    d->_clearAllTabWidgetList();
}

void ElaTabWidget::setTabSize(QSize tabSize)
{
    Q_D(ElaTabWidget);
    d->_tabBar->setTabSize(tabSize);
}

QSize ElaTabWidget::getTabSize() const
{
    Q_D(const ElaTabWidget);
    return d->_tabBar->getTabSize();
}

void ElaTabWidget::setTabPosition(TabPosition position)
{
    if (position == QTabWidget::North || position == QTabWidget::South)
    {
        QTabWidget::setTabPosition(position);
    }
}

void ElaTabWidget::setTabsDragCreated(bool enabled)
{
    Q_D(ElaTabWidget);
    if (!d->_tabBar)
    {
        return;
    }
    if (d->_isTabDragCreateEnabled == enabled)
    {
        return;
    }
    d->_isTabDragCreateEnabled = enabled;
    if (enabled)
    {
        d->_tabDragCreateConnection = connect(d->_tabBar, &ElaTabBar::tabDragCreate, d, &ElaTabWidgetPrivate::onTabDragCreate);
    }
    else
    {
        disconnect(d->_tabDragCreateConnection);
    }
}

void ElaTabWidget::setCollapsibleTabs(const QList<int>& tabIndexes)
{
    Q_D(ElaTabWidget);
    d->_collapsibleTabIndexes = tabIndexes;
    if (!d->_collapsibleToggleButton)
    {
        // 用 ElaToolButton 而不是裸 QToolButton:悬停/按下底色、图标颜色都由
        // Ela 主题绘制,和页签栏其它控件风格一致。
        d->_collapsibleToggleButton = new ElaToolButton(this);
        d->_collapsibleToggleButton->setObjectName("ElaTabWidgetCollapseButton");
        d->_collapsibleToggleButton->setIsTransparent(true);
        d->_collapsibleToggleButton->setBorderRadius(6);
        d->_collapsibleToggleButton->setPopupMode(QToolButton::DelayedPopup);
        d->_collapsibleToggleButton->setCursor(Qt::PointingHandCursor);
        d->_collapsibleToggleButton->setIconSize(QSize(14, 14));
        d->_collapsibleToggleButton->setFixedSize(24, 22);
        d->_collapsibleToggleButton->setElaIcon(ElaIconType::AngleRight);
        connect(d->_collapsibleToggleButton, &QToolButton::clicked, this, [this]() {
            Q_D(ElaTabWidget);
            d->_collapsibleExpanded = !d->_collapsibleExpanded;
            for (int index : d->_collapsibleTabIndexes)
            {
                if (index >= 0 && index < count())
                {
                    setTabVisible(index, d->_collapsibleExpanded);
                }
            }
            if (!d->_collapsibleExpanded && d->_collapsibleTabIndexes.contains(currentIndex()))
            {
                // 当前页恰好被收起:切到第一个可见页
                for (int i = 0; i < count(); ++i)
                {
                    if (isTabVisible(i))
                    {
                        setCurrentIndex(i);
                        break;
                    }
                }
            }
            d->_collapsibleToggleButton->setElaIcon(d->_collapsibleExpanded
                                                        ? ElaIconType::AngleLeft
                                                        : ElaIconType::AngleRight);
            d->_collapsibleToggleButton->setToolTip(d->_collapsibleExpanded ? d->_expandedTip : d->_collapsedTip);
        });
        // 角控件在各平台的垂直对齐不一致(Windows 偏下、macOS 偏上),
        // 所以角上只放一个透明占位块给箭头留位置,箭头自己显式定位到"右上角":
        // 既不会盖住最后一个页签,两端位置也完全一致。
        d->_collapsibleCornerSpacer = new QWidget(this);
        d->_collapsibleCornerSpacer->setObjectName("ElaTabWidgetCollapseSpacer");
        d->_collapsibleCornerSpacer->setAutoFillBackground(false);
        d->_collapsibleCornerSpacer->setFixedWidth(30);
        setCornerWidget(d->_collapsibleCornerSpacer, Qt::TopRightCorner);
        d->_collapsibleToggleButton->setParent(this);
        d->_updateCollapsibleToggleGeometry();
    }

    // 初始收起
    d->_collapsibleExpanded = false;
    for (int index : tabIndexes)
    {
        if (index >= 0 && index < count())
        {
            setTabVisible(index, false);
        }
    }
    d->_collapsibleToggleButton->setElaIcon(ElaIconType::AngleRight);
    d->_collapsibleToggleButton->setToolTip(d->_collapsedTip);
    d->_collapsibleToggleButton->show();
}

void ElaTabWidgetPrivate::_updateCollapsibleToggleGeometry()
{
    if (!_collapsibleToggleButton || !_tabBar)
    {
        return;
    }
    // 贴本控件右边 4px、贴页签栏顶边 2px → 固定"靠右上",
    // 与平台样式对 corner widget 的垂直对齐差异无关。
    const QRect barRect = _tabBar->geometry();
    const QSize buttonSize = _collapsibleToggleButton->size();
    const int x = qMax(0, q_ptr->width() - buttonSize.width() - 4);
    const int y = qMax(0, barRect.top() + 2);
    _collapsibleToggleButton->move(x, y);
    _collapsibleToggleButton->raise();
}

void ElaTabWidget::resizeEvent(QResizeEvent* event)
{
    QTabWidget::resizeEvent(event);
    Q_D(ElaTabWidget);
    d->_updateCollapsibleToggleGeometry();
}

bool ElaTabWidget::eventFilter(QObject* watched, QEvent* event)
{
    Q_D(ElaTabWidget);
    // 页签增删/换尺寸时页签栏几何会变,跟着把箭头重新贴到右上角
    if (watched == d->_tabBar && event->type() == QEvent::Resize)
    {
        d->_updateCollapsibleToggleGeometry();
    }
    return QTabWidget::eventFilter(watched, event);
}

void ElaTabWidget::setCollapsibleTabsToolTips(const QString& collapsedTip, const QString& expandedTip)
{
    Q_D(ElaTabWidget);
    d->_collapsedTip = collapsedTip;
    d->_expandedTip = expandedTip;
    if (d->_collapsibleToggleButton)
    {
        d->_collapsibleToggleButton->setToolTip(d->_collapsibleExpanded ? expandedTip : collapsedTip);
    }
}

bool ElaTabWidget::isCollapsibleTabsExpanded() const
{
    Q_D(const ElaTabWidget);
    return d->_collapsibleExpanded;
}

void ElaTabWidget::paintEvent(QPaintEvent* event)
{
    Q_D(ElaTabWidget);
    if (!d->_pIsTabTransparent)
    {
        QTabWidget::paintEvent(event);
    }
}

void ElaTabWidget::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->property("DragType").toString() == "ElaTabBarDrag")
    {
        event->acceptProposedAction();
    }
    QTabWidget::dragEnterEvent(event);
}

void ElaTabWidget::dropEvent(QDropEvent* event)
{
    Q_D(ElaTabWidget);
    if (d->_pIsContainerAcceptDrops && event->mimeData()->property("ElaTabWidgetObject").value<ElaTabWidget*>() != this)
    {
        QMimeData* data = const_cast<QMimeData*>(event->mimeData());
        data->setProperty("TabDropIndex", count());
        d->onTabDragDrop(data);
        event->accept();
    }
    QTabWidget::dropEvent(event);
}

void ElaTabWidget::tabInserted(int index)
{
    Q_D(ElaTabWidget);
    QWidget* tabWidget = widget(index);
    if (!tabWidget->property("IsMetaWidget").toBool() && !tabWidget->property("ElaOriginTabWidget").isValid())
    {
        d->_allTabWidgetList.append(widget(index));
    }
    QTabWidget::tabInserted(index);
}
