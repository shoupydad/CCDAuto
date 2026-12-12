#ifndef SPECTRASETTINGSDIALOG_H
#define SPECTRASETTINGSDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class SpectraSettingsDialog;
}

class SpectraSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SpectraSettingsDialog(QWidget *parent = nullptr);
    ~SpectraSettingsDialog();

    void ShowTheDialog();
    void GetTheSettings(SPECTRASETTINGS *settings);
    void SetTheSettings(SPECTRASETTINGS *settings);

private slots:
    void on_MainButtonBox_accepted();

    void on_MainButtonBox_rejected();

private:
    Ui::SpectraSettingsDialog *ui;
};

#endif // SPECTRASETTINGSDIALOG_H
