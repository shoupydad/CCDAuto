#ifndef ADJUSTFOCUSERDIALOG_H
#define ADJUSTFOCUSERDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class AdjustFocuserDialog;
}

class AdjustFocuserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AdjustFocuserDialog(QWidget *parent = nullptr);
    ~AdjustFocuserDialog();

    void ShowTheDialog(FOCUSERSETTINGS *settings);
    void HideTheDialog();

private slots:

    void on_StepButton_clicked();

    void on_PositionComboBox_currentIndexChanged(int index);

    void on_AbsoluteGotoButton_clicked();

    void on_NewButton_clicked();

    void on_SetButton_clicked();

    void on_DeleteButton_clicked();

    void on_SaveButtonBox_accepted();

    void on_CloseButton_clicked();

    void on_ResetPositionButton_clicked();

private:
    Ui::AdjustFocuserDialog *ui;
    FOCUSERSETTINGS *settingsPtr;
};

#endif // ADJUSTFOCUSERDIALOG_H
