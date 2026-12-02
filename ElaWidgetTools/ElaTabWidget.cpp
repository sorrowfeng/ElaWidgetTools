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
        // 角控件在不同平台的默认对齐不一致(Windows 偏下、macOS 偏上),
        // 这里用一层容器:高度=页签栏高度,内部垂直居中 → 各平台都是"靠右居中"。
        d->_collapsibleToggleHost = new QWidget(this);
        d->_collapsibleToggleHost->setObjectName("ElaTabWidgetCollapseHost");
        d->_collapsibleToggleHost->setAutoFillBackground(false);
        auto* hostLayout = new QHBoxLayout(d->_collapsibleToggleHost);
        hostLayout->setContentsMargins(0, 0, 6, 0);
        hostLayout->setSpacing(0);
        hostLayout->addStretch();
        hostLayout->addWidget(d->_collapsibleToggleButton, 0, Qt::AlignVCenter);
        setCornerWidget(d->_collapsibleToggleHost, Qt::TopRightCorner);
        d->_updateCollapsibleToggleHost();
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

void ElaTabWidgetPrivate::_updateCollapsibleToggleHost()
{
    if (!_collapsibleToggleHost || !_tabBar)
    {
        return;
    }
    // 角控件所在区域的高度就是页签栏高度;容器取同样高度,内部 AlignVCenter 即垂直居中
    _collapsibleToggleHost->setFixedHeight(qMax(22, _tabBar->height()));
}

void ElaTabWidget::resizeEvent(QResizeEvent* event)
{
    QTabWidget::resizeEvent(event);
    Q_D(ElaTabWidget);
    d->_updateCollapsibleToggleHost();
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
