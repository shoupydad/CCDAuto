#ifndef OPENCALIBRATEDIALOG_H
#define OPENCALIBRATEDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class OpenCalibrateDialog;
}

class OpenCalibrateDialog : public QDialog
{
    Q_OBJECT

public:
    explicit OpenCalibrateDialog(QWidget *parent = nullptr);
    ~OpenCalibrateDialog();

    bool ShowTheDialog(SINGLESETTINGS *settings);
    void HideTheDialog();
    void GetSettings(SINGLESETTINGS *settings);
    void SetSettings(SINGLESETTINGS *settings);

private slots:
    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

    void on_SelectBiasFolderButton_clicked();

    void on_SelectDarkFolderButton_clicked();

    void on_SelectFlatFolderButton_clicked();

private:
    Ui::OpenCalibrateDialog *ui;
    SINGLESETTINGS *settingsSavePtr;
    bool OkayClicked;
    bool CancelClicked;
};

#endif // OPENCALIBRATEDIALOG_H
