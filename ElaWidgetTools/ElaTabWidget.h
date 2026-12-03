#ifndef ELAWORKSPACE_ELAWIDGETTOOLS_ELATABWIDGET_H_
#define ELAWORKSPACE_ELAWIDGETTOOLS_ELATABWIDGET_H_

#include <QTabWidget>

#include "ElaPropertyMacro.h"
#include "ElaWidgetToolsExport.h"

class ElaTabWidgetPrivate;
class ELA_EXPORT ElaTabWidget : public QTabWidget
{
    Q_OBJECT
    Q_Q_CREATE(ElaTabWidget)
    Q_PROPERTY_CREATE_Q_H(bool, IsTabTransparent);
    Q_PROPERTY_CREATE_Q_H(bool, IsContainerAcceptDrops);
    Q_PROPERTY_CREATE_Q_H(QSize, TabSize)
    Q_PROPERTY_CREATE_Q_H(QSize, FloatWidgetSize)
public:
    explicit ElaTabWidget(QWidget* parent = nullptr);
    ~ElaTabWidget() override;
    void setTabPosition(TabPosition position);
    // 控制拖出 tab 时是否创建浮动窗口(拖拽放下由 IsContainerAcceptDrops 控制)
    void setTabsDragCreated(bool enabled);
    // 收起/展开次要页签:默认收起 tabIndexes,并在页签栏右上角显示一个小箭头按钮,
    // 点击在"展开 / 收起"之间切换。索引须在页面创建后保持稳定(只隐藏,不删除)。
    void setCollapsibleTabs(const QList<int>& tabIndexes);
    // 箭头按钮在"收起 / 展开"两种状态下的提示文字(由调用方负责 tr())
    void setCollapsibleTabsToolTips(const QString& collapsedTip, const QString& expandedTip);
    bool isCollapsibleTabsExpanded() const;

Q_SIGNALS:
    Q_SIGNAL void currentWidgetChanged(QWidget* widget);

protected:
    void paintEvent(QPaintEvent* event) override;
    // 页签栏尺寸变化时重新把折叠箭头贴到右上角(跨平台一致)
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void tabInserted(int index) override;

private:
    friend class ElaCustomTabWidget;
};

#endif // ELAWORKSPACE_ELAWIDGETTOOLS_ELATABWIDGET_H_
