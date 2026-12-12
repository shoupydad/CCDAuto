#ifndef STACKSETTINGSDIALOG_H
#define STACKSETTINGSDIALOG_H

#include <QDialog>

namespace Ui {
class StackSettingsDialog;
}

class StackSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StackSettingsDialog(QWidget *parent = nullptr);
    ~StackSettingsDialog();

private:
    Ui::StackSettingsDialog *ui;
};

#endif // STACKSETTINGSDIALOG_H
