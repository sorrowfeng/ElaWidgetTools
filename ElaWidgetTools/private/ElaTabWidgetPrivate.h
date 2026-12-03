#ifndef ELAWORKSPACE_ELAWIDGETTOOLS_PRIVATE_ELATABWIDGETPRIVATE_H_
#define ELAWORKSPACE_ELAWIDGETTOOLS_PRIVATE_ELATABWIDGETPRIVATE_H_

#include "ElaPropertyMacro.h"
#include "ElaSingletonMacro.h"
#include "ElaWidgetToolsExport.h"
#include <QDrag>
#include <QObject>
#include <QPixmap>
class ElaDragMonitor : public QObject
{
    Q_OBJECT
    Q_PRIVATE_CREATE(bool, IsInDrag)
    Q_SINGLETON_CREATE(ElaDragMonitor)
private:
    explicit ElaDragMonitor(QObject* parent = nullptr);
    ~ElaDragMonitor() override;
};

class ElaTabWidget;
class ElaTabBar;
class ElaToolButton;
class ElaTabWidgetPrivate : public QObject
{
    Q_OBJECT
    Q_D_CREATE(ElaTabWidget)
    Q_PROPERTY_CREATE_D(bool, IsTabTransparent)
    Q_PROPERTY_CREATE_D(bool, IsContainerAcceptDrops);
    Q_PROPERTY_CREATE_D(QSize, TabSize)
    Q_PROPERTY_CREATE_D(QSize, FloatWidgetSize)
public:
    explicit ElaTabWidgetPrivate(QObject* parent = nullptr);
    ~ElaTabWidgetPrivate() override;
    Q_SLOT void onTabDragCreate(QMimeData* mimeData);
    Q_SLOT void onTabDragEnter(QMimeData* mimeData);
    Q_SLOT void onTabDragLeave(QMimeData* mimeData);
    Q_SLOT void onTabDragDrop(QMimeData* mimeData);
    Q_SLOT void onTabCloseRequested(int index);

private:
    friend class ElaCustomTabWidget;
    ElaTabBar* _tabBar{nullptr};
    ElaTabBar* _customTabBar{nullptr};
    // 次要页签折叠:页签栏右上角的小箭头按钮
    QList<int> _collapsibleTabIndexes;
    ElaToolButton* _collapsibleToggleButton{nullptr};
    // 角上只放一个透明占位块:给箭头留位置(避免页签被盖住),
    // 箭头本身显式定位,保证跨平台都是"靠右上"
    QWidget* _collapsibleCornerSpacer{nullptr};
    bool _collapsibleExpanded{false};
    QString _collapsedTip;
    QString _expandedTip;
    QList<QWidget*> _allTabWidgetList;
    QMetaObject::Connection _tabDragCreateConnection;
    bool _isTabDragCreateEnabled{true};
    void _clearAllTabWidgetList();
    // 把折叠箭头定位到页签栏右上角(跨平台一致)
    void _updateCollapsibleToggleGeometry();
};

#endif // ELAWORKSPACE_ELAWIDGETTOOLS_PRIVATE_ELATABWIDGETPRIVATE_H_
