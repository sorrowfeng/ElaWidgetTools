#ifndef ELAWORKSPACE_ELAWIDGETTOOLS_ELACHECKBOX_H_
#define ELAWORKSPACE_ELAWIDGETTOOLS_ELACHECKBOX_H_

#include <QCheckBox>

#include "ElaWidgetToolsExport.h"
#include "ElaPropertyMacro.h"
class ELA_EXPORT ElaCheckBox : public QCheckBox
{
    Q_OBJECT
    Q_PROPERTY_CREATE(int, BorderRadius)
public:
    explicit ElaCheckBox(QWidget* parent = nullptr);
    explicit ElaCheckBox(const QString& text, QWidget* parent = nullptr);
    ~ElaCheckBox() override;
protected:
    virtual void enterEvent(QEnterEvent* event) override;
    virtual void leaveEvent(QEvent* event) override;
};


#endif // ELAWORKSPACE_ELAWIDGETTOOLS_ELACHECKBOX_H_
