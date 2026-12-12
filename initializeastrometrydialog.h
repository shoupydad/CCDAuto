#ifndef INITIALIZEASTROMETRYDIALOG_H
#define INITIALIZEASTROMETRYDIALOG_H

#include <QDialog>

namespace Ui {
class InitializeAstrometryDialog;
}

class InitializeAstrometryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit InitializeAstrometryDialog(QWidget *parent = nullptr);
    ~InitializeAstrometryDialog();

    void SetRATextEdit(const char *text);
    void GetRATextEdit(char *text, size_t len);
    void SetDECTextEdit(const char *text);
    void GetDECTextEdit(char *text, size_t len);
    void SetScaleTextEdit(const char *text);
    void GetScaleTextEdit(char *text, size_t len);
    bool ShowTheDialog();
    bool HideTheDialog();

private slots:
    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

private:
    Ui::InitializeAstrometryDialog *ui;
    bool OkayButtonClicked;
};

#endif // INITIALIZEASTROMETRYDIALOG_H
