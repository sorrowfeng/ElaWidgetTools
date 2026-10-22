#ifndef ELAPOPUPPOSITION_H
#define ELAPOPUPPOSITION_H

#include <QGuiApplication>
#include <QPoint>
#include <QRect>
#include <QScreen>
#include <QSize>
#include <QWidget>

// 下拉弹层通用的屏幕坐标计算:锚定在控件下方(默认留 3px 间距),下方空间不够
// 则翻到控件上方,再按屏幕可用区域把弹层左右夹在屏内。
//
// 为什么不能直接用基类算出来的位置:下拉弹层的矩形来自样式
// (QStyle::SC_ComboBoxListBoxPopup),QWindowsStyle / QMacStyle / QFusionStyle
// 三者算法不同。Linux 默认 Fusion 下基类给出的 y 落在控件顶部,弹层会把控件
// 本体整个盖住(表现为"下拉框位置不对"),只做几像素微调救不回来,因此
// 非 Windows 平台一律自己锚定。
inline QPoint elaPopupPosBelowWidget(const QWidget* anchor_widget,
                                     int popup_height,
                                     int popup_width,
                                     int gap = 3)
{
    if (!anchor_widget)
    {
        return QPoint(0, 0);
    }
    const QPoint anchor = anchor_widget->mapToGlobal(QPoint(0, 0));
    const QScreen* screen = QGuiApplication::screenAt(anchor);
    if (!screen)
    {
        screen = QGuiApplication::primaryScreen();
    }
    const QRect area = screen ? screen->availableGeometry() : QRect(anchor, QSize(1024, 768));

    int y = anchor.y() + anchor_widget->height() + gap;
    if (y + popup_height > area.bottom() + 1)
    {
        const int above = anchor.y() - popup_height - gap;
        // 上方放得下就翻上去;上下都放不下则贴住屏幕底部,交给视图内部滚动
        y = (above >= area.top()) ? above : qMax(area.top(), area.bottom() + 1 - popup_height);
    }
    const int max_x = qMax(area.left(), area.right() + 1 - popup_width);
    const int x = qBound(area.left(), anchor.x(), max_x);
    return QPoint(x, y);
}

#endif  // ELAPOPUPPOSITION_H
