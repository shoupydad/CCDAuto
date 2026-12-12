#ifndef STANDARDFIELDPARMSDIALOG_H
#define STANDARDFIELDPARMSDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class StandardFieldParmsDialog;
}

class StandardFieldParmsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StandardFieldParmsDialog(QWidget *parent = nullptr);
    ~StandardFieldParmsDialog();

    bool ShowTheDialog(STANDARDFIELD *fieldPtr);

private slots:
    void on_buttonBox_accepted();

    void on_buttonBox_rejected();

private:
    Ui::StandardFieldParmsDialog *ui;

    bool Accepted;
    bool Rejected;
};

#endif // STANDARDFIELDPARMSDIALOG_H
