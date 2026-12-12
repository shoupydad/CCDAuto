#ifndef ANALYZEFOCUSDATADIALOG_H
#define ANALYZEFOCUSDATADIALOG_H

#include <QDialog>

namespace Ui {
class AnalyzeFocusDataDialog;
}

class AnalyzeFocusDataDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AnalyzeFocusDataDialog(QWidget *parent = nullptr);
    ~AnalyzeFocusDataDialog();

    void ShowTheDialog();

private:

    void ProcessExistingImages();
    void ProcessNewImages();

private slots:
    void on_CloseButton_clicked();

    void on_StartButton_clicked();

    void on_AbortButton_clicked();

    void on_SelectDirButton_clicked();

private:
    Ui::AnalyzeFocusDataDialog *ui;

    bool AbortButtonClicked;
};

#endif // ANALYZEFOCUSDATADIALOG_H
