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
    // 承载折叠箭头的容器:高度跟随页签栏,内部垂直居中,
    // 避免 Windows(靠下)/macOS(靠上)两种角控件对齐差异
    QWidget* _collapsibleToggleHost{nullptr};
    bool _collapsibleExpanded{false};
    QString _collapsedTip;
    QString _expandedTip;
    QList<QWidget*> _allTabWidgetList;
    QMetaObject::Connection _tabDragCreateConnection;
    bool _isTabDragCreateEnabled{true};
    void _clearAllTabWidgetList();
    // 让折叠箭头容器高度与页签栏一致(实现"靠右居中")
    void _updateCollapsibleToggleHost();
};

#endif // ELAWORKSPACE_ELAWIDGETTOOLS_PRIVATE_ELATABWIDGETPRIVATE_H_
