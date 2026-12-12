#ifndef GUIDINGPROGRESSDIALOG_H
#define GUIDINGPROGRESSDIALOG_H

#include <QDialog>

namespace Ui {
class GuidingProgressDialog;
}

class GuidingProgressDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GuidingProgressDialog(QWidget *parent = nullptr);
    ~GuidingProgressDialog();

    void SetProgressLabelText(const char *text);
    void SetProgressBarValue(int percent);
    void ShowTheDialog();
    void HideTheDialog();

private:
    Ui::GuidingProgressDialog *ui;
};

#endif // GUIDINGPROGRESSDIALOG_H
