#include "objectlistdialog.h"
#include "ui_objectlistdialog.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "externs.h"

extern MainWindow *mainWindow;

ObjectListDialog::ObjectListDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ObjectListDialog)
{
    ui->setupUi(this);
}

ObjectListDialog::~ObjectListDialog()
{
    delete ui;
}

void ObjectListDialog::on_CloseButton_clicked() {

    hide();
}

void ObjectListDialog::on_NewButton_clicked() {

    char buffer[160];

    // New object, so need to make editable

    ObjectListEditable = true;
    ui->ObjectNameTextEdit->setReadOnly(!ObjectListEditable);
    ui->ObjectTypeTextEdit->setReadOnly(!ObjectListEditable);
    ui->VariableTypeTextEdit->setReadOnly(!ObjectListEditable);
    ui->SpectralTypeTextEdit->setReadOnly(!ObjectListEditable);
    ui->RATextEdit->setReadOnly(!ObjectListEditable);
    ui->DECTextEdit->setReadOnly(!ObjectListEditable);
    ui->BTextEdit->setReadOnly(!ObjectListEditable);
    ui->VTextEdit->setReadOnly(!ObjectListEditable);
    ui->RTextEdit->setReadOnly(!ObjectListEditable);
    ui->ITextEdit->setReadOnly(!ObjectListEditable);

    // Start with strings that show info formats

    strncpy(buffer, "unknown", sizeof(buffer)-1);
    SetNameTextEdit("ObjectName");
    strncpy(CurrentObjectName, "ObjectName", sizeof(CurrentObjectName)-1);
    SetTypeTextEdit(buffer);
    SetSpectralTypeTextEdit(buffer);
    SetVarTypeTextEdit(buffer);
    SetRATextEdit("99:99:99.9");
    SetDECTextEdit("+99:99:99");
    strncpy(buffer, "00.000", sizeof(buffer)-1);
    SetBTextEdit(buffer);
    SetVTextEdit(buffer);
    SetRTextEdit(buffer);
    SetITextEdit(buffer);
    SetPeriodTextEdit(buffer);
    SetEpochTextEdit(buffer);
}

void ObjectListDialog::on_ApplyButton_clicked() {

    OBJECT obj, newObj;
    char name[80], buffer[160];

    // Get new edits into newObj

    GetNameTextEdit(name, sizeof(name));
    strncpy(newObj.name, name, sizeof(newObj.name)-1);
    GetTypeTextEdit(buffer, sizeof(buffer)-1);
    strncpy(newObj.objectType, buffer, sizeof(newObj.objectType)-1);
    GetSpectralTypeTextEdit(buffer, sizeof(buffer)-1);
    strncpy(newObj.specType, buffer, sizeof(newObj.specType)-1);
    GetVarTypeTextEdit(buffer, sizeof(buffer)-1);
    strncpy(newObj.varType, buffer, sizeof(newObj.varType)-1);
    GetRATextEdit(buffer, sizeof(buffer)-1);
    strncpy(newObj.ra, buffer, sizeof(newObj.ra)-1);
    GetDECTextEdit(buffer, sizeof(buffer)-1);
    strncpy(newObj.dec, buffer, sizeof(newObj.dec)-1);
    GetBTextEdit(buffer, sizeof(buffer)-1);
    sscanf(buffer, "%lf", &newObj.Mags[B_FILTER_INDEX]);
    GetVTextEdit(buffer, sizeof(buffer)-1);
    sscanf(buffer, "%lf", &newObj.Mags[V_FILTER_INDEX]);
    GetRTextEdit(buffer, sizeof(buffer)-1);
    sscanf(buffer, "%lf", &newObj.Mags[R_FILTER_INDEX]);
    GetITextEdit(buffer, sizeof(buffer)-1);
    sscanf(buffer, "%lf", &newObj.Mags[I_FILTER_INDEX]);
    GetPeriodTextEdit(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &newObj.Period);
    GetEpochTextEdit(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &newObj.Epoch);

    // Check if applying edits to old object or saving new object

    if (GetObjectInfo(name, &obj)) {  // Old object, same name

        SetObjectInfo(name, &newObj);

    } else if (GetObjectInfo(CurrentObjectName, &obj)) { // Old object, new name

        DeleteObject(CurrentObjectName);
        AddObject(&obj);

    } else { // New object
        AddObject(&newObj);
    }

    WriteObjectList();
    InitObjectList(OBJECT_LIST_FILE_NAME);

    // Combo box

    objectListDialog->ClearObjectListComboBox();
    OBJNODE *optr = ObjectListHead;
    while (optr != nullptr) {
        objectListDialog->AddObjectNameToList(optr->obj.name);
        optr = optr->next;
    }

}

void ObjectListDialog::on_SelectButton_clicked() {

    OBJECT obj;
    char name[80], buffer[160];

    GetNameTextEdit(name, sizeof(name));
//    strncpy(name, qPrintable(ui->ObjectListComboBox->currentText()), sizeof(name));

    if (GetObjectInfo(name, &obj)) {
//        strncpy(CurrentObjectName, name, sizeof(CurrentObjectName)-1);
//        SetNameTextEdit(obj.name);
//        SetTypeTextEdit(obj.objectType);
//        SetSpectralTypeTextEdit(obj.specType);
//        SetVarTypeTextEdit(obj.varType);
//        SetRATextEdit(obj.ra);
//        SetDECTextEdit(obj.dec);
//        sprintf(buffer, "%6.3f", obj.Mags[B_FILTER_INDEX]);
//        SetBTextEdit(buffer);
//        sprintf(buffer, "%6.3f", obj.Mags[V_FILTER_INDEX]);
//        SetVTextEdit(buffer);
//        sprintf(buffer, "%6.3f", obj.Mags[R_FILTER_INDEX]);
//        SetRTextEdit(buffer);
//        sprintf(buffer, "%6.3f", obj.Mags[I_FILTER_INDEX]);
//        SetITextEdit(buffer);
//        repaint();
        strncpy(singleSettings.ObjectName, obj.name, sizeof(singleSettings.ObjectName));
        strncpy(seriesSettings.objectName, obj.name, sizeof(seriesSettings.objectName));
<<<<<<< HEAD
        strncpy(spectraSeriesSettings.objectName, obj.name, sizeof(spectraSeriesSettings.objectName));
=======
>>>>>>> 76b5ed7e130f4a6dd3d4020b58dd31b235e7dd39
        strncpy(stackSettings.ObjectName, obj.name, sizeof(stackSettings.ObjectName));
        strncpy(photometrySettings.logBaseName, obj.name, sizeof(photometrySettings.logBaseName));
        sprintf(buffer, "*** Info - Object %s selected for single, series and stack exposures\n",
        obj.name);
        mainWindow->StatusPrint(buffer);
    } else {
        sprintf(buffer, "*** Warning - Couldn't find object %s in list (on_SelectButton_clicked)", name);
        mainWindow->StatusPrint(buffer);
    }
}

void ObjectListDialog::on_DeleteButton_clicked() {

    char name[MAX_OBJECT_NAME_CHARS], buffer[160];

    strncpy(name, qPrintable(ui->ObjectListComboBox->currentText()), sizeof(name)-1);

    if (DeleteObject(name)) {
        sprintf(buffer, "*** INFO - Object %s was delete\n", name);
        mainWindow->StatusPrint(buffer);
        for (int i=0; i<ui->ObjectListComboBox->count(); i++) {
            if (ui->ObjectListComboBox->itemText(i) == name) {
                ui->ObjectListComboBox->removeItem(i);
            }
        }
        WriteObjectList();
    } else {
        sprintf(buffer, "*** Warning - Couldn't find object %s to delete\n", name);
        mainWindow->StatusPrint(buffer);
    }
}

void ObjectListDialog::on_EditCheckBox_stateChanged(int arg1) {

    if (arg1 > 0) {
    }
    if (ui->EditCheckBox->isChecked())
        ObjectListEditable = true;
    else
        ObjectListEditable = false;

    ui->ObjectNameTextEdit->setReadOnly(!ObjectListEditable);
    ui->ObjectTypeTextEdit->setReadOnly(!ObjectListEditable);
    ui->VariableTypeTextEdit->setReadOnly(!ObjectListEditable);
    ui->SpectralTypeTextEdit->setReadOnly(!ObjectListEditable);
    ui->RATextEdit->setReadOnly(!ObjectListEditable);
    ui->DECTextEdit->setReadOnly(!ObjectListEditable);
    ui->BTextEdit->setReadOnly(!ObjectListEditable);
    ui->VTextEdit->setReadOnly(!ObjectListEditable);
    ui->RTextEdit->setReadOnly(!ObjectListEditable);
    ui->ITextEdit->setReadOnly(!ObjectListEditable);
    ui->PeiodLineEdit->setReadOnly(!ObjectListEditable);
    ui->EpochLineEdit->setReadOnly(!ObjectListEditable);
}


void ObjectListDialog::AddObjectNameToList(const char *name) {

    ui->ObjectListComboBox->addItem(name);
}


void ObjectListDialog::SetComboBoxSelectedText(const char *name) {

    ui->ObjectListComboBox->currentText().asprintf("%s", name);
//    ui->ObjectListComboBox->currentText().clear();
//    ui->ObjectListComboBox->currentText().append(name);
}


void ObjectListDialog::SetEditCheckBox(bool state) {

    ui->EditCheckBox->setChecked(state);
}


void ObjectListDialog::ShowTheDialog() {

    show();
}


void ObjectListDialog::SetNameTextEdit(const char *text) {

    ui->ObjectNameTextEdit->clear();
    ui->ObjectNameTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetTypeTextEdit(const char *text) {

    ui->ObjectTypeTextEdit->clear();
    ui->ObjectTypeTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetVarTypeTextEdit(const char *text) {

    ui->VariableTypeTextEdit->clear();
    ui->VariableTypeTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetSpectralTypeTextEdit(const char *text) {

    ui->SpectralTypeTextEdit->clear();
    ui->SpectralTypeTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetRATextEdit(const char *text) {

    ui->RATextEdit->clear();
    ui->RATextEdit->appendPlainText(text);
}


void ObjectListDialog::SetDECTextEdit(const char *text) {

    ui->DECTextEdit->clear();
    ui->DECTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetBTextEdit(const char *text) {

    ui->BTextEdit->clear();
    ui->BTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetVTextEdit(const char *text) {

    ui->VTextEdit->clear();
    ui->VTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetRTextEdit(const char *text) {

    ui->RTextEdit->clear();
    ui->RTextEdit->appendPlainText(text);
}


void ObjectListDialog::SetITextEdit(const char *text) {

    ui->ITextEdit->clear();
    ui->ITextEdit->appendPlainText(text);
}


void ObjectListDialog::SetPeriodTextEdit(const char *text) {

    ui->PeiodLineEdit->setText(text);
}


void ObjectListDialog::SetEpochTextEdit(const char *text) {

    ui->EpochLineEdit->setText(text);
}

void ObjectListDialog::on_ObjectListComboBox_currentTextChanged(const QString &arg1) {

    if (arg1.size() > 0) {
    }
}


void ObjectListDialog::on_ObjectListComboBox_currentIndexChanged(const QString &arg1) {

    QByteArray ba = arg1.toLocal8Bit();
    char *name = ba.data();
    OBJECT obj;
    char buffer[320];

    if (GetObjectInfo(name, &obj)) {
        strncpy(CurrentObjectName, name, sizeof(CurrentObjectName)-1);
        SetNameTextEdit(obj.name);
        SetTypeTextEdit(obj.objectType);
        SetSpectralTypeTextEdit(obj.specType);
        SetVarTypeTextEdit(obj.varType);
        SetRATextEdit(obj.ra);
        SetDECTextEdit(obj.dec);
        sprintf(buffer, "%6.3f", obj.Mags[B_FILTER_INDEX]);
        SetBTextEdit(buffer);
        sprintf(buffer, "%6.3f", obj.Mags[V_FILTER_INDEX]);
        SetVTextEdit(buffer);
        sprintf(buffer, "%6.3f", obj.Mags[R_FILTER_INDEX]);
        SetRTextEdit(buffer);
        sprintf(buffer, "%6.3f", obj.Mags[I_FILTER_INDEX]);
        SetITextEdit(buffer);
        sprintf(buffer, "%15.10lf", obj.Period);
        SetPeriodTextEdit(buffer);
        sprintf(buffer, "%15.7lf", obj.Epoch);
        SetEpochTextEdit(buffer);
        repaint();
    } else {
        if (strlen(name) <= 0) return;
        sprintf(buffer, "*** Warning - Couldn't find object %s in list (on_ObjectListComboBox_currentIndexChanged)", name);
        mainWindow->StatusPrint(buffer);
    }
}


void ObjectListDialog::GetNameTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->ObjectNameTextEdit->toPlainText()), len);
}


void ObjectListDialog::GetTypeTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->ObjectTypeTextEdit->toPlainText()), len);
}

void ObjectListDialog::GetSpectralTypeTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SpectralTypeTextEdit->toPlainText()), len);
}

void ObjectListDialog::GetVarTypeTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->VariableTypeTextEdit->toPlainText()), len);
}

void ObjectListDialog::GetRATextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->RATextEdit->toPlainText()), len);
}

void ObjectListDialog::GetDECTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->DECTextEdit->toPlainText()), len);
}

void ObjectListDialog::GetBTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->BTextEdit->toPlainText()), len);
}

void ObjectListDialog::GetVTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->VTextEdit->toPlainText()), len);
}

void ObjectListDialog::GetRTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->RTextEdit->toPlainText()), len);
}

void ObjectListDialog::GetITextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->ITextEdit->toPlainText()), len);
}

void ObjectListDialog::GetPeriodTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->PeiodLineEdit->text()), len);
}


void ObjectListDialog::GetEpochTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->EpochLineEdit->text()), len);
}


void ObjectListDialog::ClearObjectListComboBox() {

    ui->ObjectListComboBox->clear();
}

void ObjectListDialog::on_ObjectListComboBox_currentIndexChanged([[maybe_unused]] int index) {

    QString string = ui->ObjectListComboBox->currentText();

    QByteArray ba = string.toLocal8Bit();
    char *name = ba.data();

    OBJECT obj;
    char buffer[320];

    if (GetObjectInfo(name, &obj)) {
        strncpy(CurrentObjectName, name, sizeof(CurrentObjectName)-1);
        SetNameTextEdit(obj.name);
        SetTypeTextEdit(obj.objectType);
        SetSpectralTypeTextEdit(obj.specType);
        SetVarTypeTextEdit(obj.varType);
        SetRATextEdit(obj.ra);
        SetDECTextEdit(obj.dec);
        sprintf(buffer, "%6.3f", obj.Mags[B_FILTER_INDEX]);
        SetBTextEdit(buffer);
        sprintf(buffer, "%6.3f", obj.Mags[V_FILTER_INDEX]);
        SetVTextEdit(buffer);
        sprintf(buffer, "%6.3f", obj.Mags[R_FILTER_INDEX]);
        SetRTextEdit(buffer);
        sprintf(buffer, "%6.3f", obj.Mags[I_FILTER_INDEX]);
        SetITextEdit(buffer);
        sprintf(buffer, "%15.10lf", obj.Period);
        SetPeriodTextEdit(buffer);
        sprintf(buffer, "%15.7lf", obj.Epoch);
        SetEpochTextEdit(buffer);
        repaint();
    } else {
        if (strlen(name) <= 0) return;
        sprintf(buffer, "*** Warning - Couldn't find object %s in list (on_ObjectListComboBox_currentIndexChanged)", name);
        mainWindow->StatusPrint(buffer);
    }
}

