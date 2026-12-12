#ifndef SLEWSCOPEDIALOG_H
#define SLEWSCOPEDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class SlewScopeDialog;
}

class SlewScopeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SlewScopeDialog(QWidget *parent = nullptr);
    ~SlewScopeDialog();

    void ShowTheDialog(OBJECT *objptr);

private slots:
    void on_CloseButton_clicked();

    void on_RADECSlewButton_clicked();

    void on_AzAltSlewButton_clicked();

    void on_ObjectSlewButton_clicked();

private:
    Ui::SlewScopeDialog *ui;
};

#endif // SLEWSCOPEDIALOG_H
