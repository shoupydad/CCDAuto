#ifndef SORTIMAGESDIALOG_H
#define SORTIMAGESDIALOG_H

#include <QDialog>

namespace Ui {
class SortImagesDialog;
}

class SortImagesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SortImagesDialog(QWidget *parent = nullptr);
    ~SortImagesDialog();

    void ShowTheDialog();

private slots:
    void on_CloseButton_clicked();

    void on_StartButton_clicked();

    void on_AbortButton_clicked();

    void on_SelectDirButton_clicked();

private:
    Ui::SortImagesDialog *ui;

    bool AbortButtonClicked;
};

#endif // SORTIMAGESDIALOG_H
