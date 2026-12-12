#ifndef EXECUTESINGLEFRAMEDIALOG_H
#define EXECUTESINGLEFRAMEDIALOG_H

#include <QDialog>

namespace Ui {
class ExecuteSingleFrameDialog;
}

class ExecuteSingleFrameDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ExecuteSingleFrameDialog(QWidget *parent = nullptr);
    ~ExecuteSingleFrameDialog();

private slots:
    void on_ExecuteSingleFrameSelectDarkFolderButton_clicked();

    void on_ExecuteSingleFrameSelectImageFolderButton_clicked();

    void on_ExecuteSingleFrameOkayButton_clicked();

    void on_ExecuteSingleFrameExecuteButton_clicked();

    void on_ExecuteSingleFrameCancelButton_clicked();

private:
    Ui::ExecuteSingleFrameDialog *ui;
};

#endif // EXECUTESINGLEFRAMEDIALOG_H
