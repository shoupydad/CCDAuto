#ifndef OBJECTLISTDIALOG_H
#define OBJECTLISTDIALOG_H

#include <QDialog>

namespace Ui {
class ObjectListDialog;
}

class ObjectListDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ObjectListDialog(QWidget *parent = nullptr);
    ~ObjectListDialog();

    void SetNameTextEdit(const char *text);
    void GetNameTextEdit(char *text, size_t len);
    void SetTypeTextEdit(const char *text);
    void GetTypeTextEdit(char *text, size_t len);
    void SetSpectralTypeTextEdit(const char *text);
    void GetSpectralTypeTextEdit(char *text, size_t len);
    void SetVarTypeTextEdit(const char *text);
    void GetVarTypeTextEdit(char *text, size_t len);
    void SetRATextEdit(const char *text);
    void GetRATextEdit(char *text, size_t len);
    void SetDECTextEdit(const char *text);
    void GetDECTextEdit(char *text, size_t len);
    void SetBTextEdit(const char *text);
    void GetBTextEdit(char *text, size_t len);
    void SetVTextEdit(const char *text);
    void GetVTextEdit(char *text, size_t len);
    void SetRTextEdit(const char *text);
    void GetRTextEdit(char *text, size_t len);
    void SetITextEdit(const char *text);
    void GetITextEdit(char *text, size_t len);
    void SetPeriodTextEdit(const char *text);
    void GetPeriodTextEdit(char *text, size_t len);
    void SetEpochTextEdit(const char *text);
    void GetEpochTextEdit(char *text, size_t len);
    void AddObjectNameToList(const char *name);
    void ClearObjectListComboBox();
    void SetEditCheckBox(bool state);
    void SetComboBoxSelectedText(const char *name);
    void ShowTheDialog();


private slots:
    void on_CloseButton_clicked();
    void on_NewButton_clicked();
    void on_ApplyButton_clicked();
    void on_SelectButton_clicked();
    void on_DeleteButton_clicked();
    void on_EditCheckBox_stateChanged(int arg1);

    void on_ObjectListComboBox_currentTextChanged(const QString &arg1);

    void on_ObjectListComboBox_currentIndexChanged(const QString &arg1);

    void on_ObjectListComboBox_currentIndexChanged(int index);

private:
    Ui::ObjectListDialog *ui;
    bool ObjectListEditable;
    char CurrentObjectName[80];
};

#endif // OBJECTLISTDIALOG_H
