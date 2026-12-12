#ifndef DEFINELISTDIALOG_H
#define DEFINELISTDIALOG_H

#include <QDialog>

namespace Ui {
class DefineListDialog;
}

class DefineListDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DefineListDialog(QWidget *parent = nullptr);
    ~DefineListDialog();

    void ShowTheDialog();
    void HideTheDialog();
    bool doAutoDefine(int *numStarsFound);

    bool StarListDefinedFromStandard;
    int currentStarNum;

private slots:
    void on_AddStarButton_clicked();

    void on_DeleteStarButton_clicked();

    void on_FromFileButton_clicked();

    void on_ClearListButton_clicked();

    void on_AutoDefineButton_clicked();

    void on_StopAutoButton_clicked();

    void on_ToFileButton_clicked();

    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

    void on_DiffPhotButton_clicked();

    void on_FromAAVSOButton_clicked();

    void on_FromStandardsButton_clicked();

private:
    Ui::DefineListDialog *ui;
    bool StopAutoDefine;
    int numBStars;
    int numVStars;
};

#endif // DEFINELISTDIALOG_H
