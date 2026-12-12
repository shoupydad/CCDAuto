#ifndef PICKALIGNSTARDIALOG_H
#define PICKALIGNSTARDIALOG_H

#include <QDialog>

namespace Ui {
class PickAlignStarDialog;
}

class PickAlignStarDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PickAlignStarDialog(QWidget *parent = nullptr);
    ~PickAlignStarDialog();

    void SetStarXText(const char *text);
    void SetStarYText(const char *text);
    void SetStarMaxText(const char *text);
    void SetBoxX1Text(const char *text);
    void SetBoxY1Text(const char *text);
    void SetBoxX2Text(const char *text);
    void SetBoxY2Text(const char *text);
    void ShowThisDialog();
    void HideThisDialog();
    void GetStarXText(char *text, size_t len);
    void GetStarYText(char *text, size_t len);

private slots:
    void on_OkayButton_clicked();

    void on_ApplyButton_clicked();

    void on_CancelButton_clicked();

private:
    Ui::PickAlignStarDialog *ui;
};

#endif // PICKALIGNSTARDIALOG_H
