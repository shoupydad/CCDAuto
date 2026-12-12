#ifndef AUTOFOCUSSETTINGSDIALOG_H
#define AUTOFOCUSSETTINGSDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class AutoFocusSettingsDialog;
}

class AutoFocusSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AutoFocusSettingsDialog(QWidget *parent = nullptr);
    ~AutoFocusSettingsDialog();

    void ShowTheDialog(AUTOFOCUSSETTINGS *settings);

private slots:
    void on_MainButtonBox_accepted();

    void on_MainButtonBox_rejected();

private:
    Ui::AutoFocusSettingsDialog *ui;

    AUTOFOCUSSETTINGS *settingsPtr;
};

#endif // AUTOFOCUSSETTINGSDIALOG_H
