#ifndef AAVSOPHOTODIALOG_H
#define AAVSOPHOTODIALOG_H

#include <QDialog>

namespace Ui {
class AAVSOPhotoDialog;
}

class AAVSOPhotoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AAVSOPhotoDialog(QWidget *parent = nullptr);
    ~AAVSOPhotoDialog();

    void GetVarStarIDTextEdit(char *text, size_t len);
    void GetCompStarIDTextEdit(char *text, size_t len);
    void GetCheckStarIDTextEdit(char *text, size_t len);
    void GetChartDateTextEdit(char *text, size_t len);
    void SetVarStarIDTextEdit(const char *text);
    void SetCompStarIDTextEdit(const char *text);
    void SetCheckStarIDTextEdit(const char *text);
    void SetChartDateTextEdit(const char *text);
    bool ShowTheDialog();
    void HideTheDialog();

private slots:
    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

private:
    Ui::AAVSOPhotoDialog *ui;
    bool OkayButtonClicked;
};

#endif // AAVSOPHOTODIALOG_H
