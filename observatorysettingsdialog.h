#ifndef OBSERVATORYSETTINGSDIALOG_H
#define OBSERVATORYSETTINGSDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class ObservatorySettingsDialog;
}

class ObservatorySettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ObservatorySettingsDialog(QWidget *parent = nullptr);
    ~ObservatorySettingsDialog();

    void ShowThisDialog(OBSSETTINGS *settings);
    void HideThisDialog();

private slots:
    void on_ObservatorySettingsDialogOkayButton_clicked();

    void on_ObservatorySettingsDialogCancelButton_clicked();

    void on_ObservatorySettingsScopeComboBox_currentIndexChanged(int index);

private:
    Ui::ObservatorySettingsDialog *ui;
    OBSSETTINGS *settingsSavePtr;
};

#endif // OBSERVATORYSETTINGSDIALOG_H
