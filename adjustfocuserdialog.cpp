#include "adjustfocuserdialog.h"
#include "ui_adjustfocuserdialog.h"
#include "externs.h"
#include "zwoeaf.h"
#include "mainwindow.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

AdjustFocuserDialog::AdjustFocuserDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AdjustFocuserDialog)
{
    ui->setupUi(this);
}


AdjustFocuserDialog::~AdjustFocuserDialog()
{
    delete ui;
}


void AdjustFocuserDialog::HideTheDialog() {

    hide();
}


void AdjustFocuserDialog::ShowTheDialog(FOCUSERSETTINGS *settings) {

    char text[160];
//    QElapsedTimer myTimer;
//    bool gotIt = false;

    settingsPtr = settings;

    // Get current focuser position

        // Grab control of focuser if available

//    myTimer.start();
//    do {
//        if ((gotIt = mainWindow->zwoEAFFocuser->Grab(false))) break;
//        DoMainEvents();
//    } while (myTimer.elapsed() < 5000.0);

//    if (! gotIt) {
//        mainWindow->StatusPrint("*** Warning - focuser busy, can't get current values (ShowTheDialog).");
//        return;
//    }

    if (! doFocuserGetPosition(&settings->currentPosition)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position (AdjustFocuserDialog::ShowTheDialog).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }
    if (! doFocuserGetTemperature(&settings->Temperature)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser temperature (AdjustFocuserDialog::ShowTheDialog).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }
//    mainWindow->zwoEAFFocuser->Release();

    sprintf(text, "%d", settings->currentPosition);
    ui->PositionLabel->setText(text);
    ui->AbsolutePositionSpinBox->setValue(settings->currentPosition);
    sprintf(text, "%lf", settings->Temperature);
    ui->TemperatureLabel->setText(text);

    // Set combobox with list of focus positions

    ui->PositionComboBox->clear();
    for (int i=0; i<settings->numFocusPositions; i++) {
        sprintf(text, "%s - %d %5.1lf", settings->FocusPositionNames[i], settings->FocusPositionValues[i], settings->FocusPositionTemps[i]);
        ui->PositionComboBox->addItem(text);
    }

    // Show the dialog

    show();
}


void AdjustFocuserDialog::on_StepButton_clicked() {

    int curPos, stepSize, newPos;
    char Message[160], text[80];
    QElapsedTimer myTimer;

    // Get step size

    stepSize = ui->StepSizeSpinBox->value();

    // Get direction to step (in/out)

    if (ui->InRadioButton->isChecked()) {
        stepSize = - stepSize;
    }

    // Compute new position

        // Grab control of focuser if available

//    bool gotIt = false;
//    myTimer.start();
//    do {
//        if ((gotIt = mainWindow->zwoEAFFocuser->Grab(false))) break;
//        DoMainEvents();
//    } while (myTimer.elapsed() < 5000.0);

//    if (! gotIt) {
//        mainWindow->StatusPrint("*** Warning - focuser busy, can't get access. (on_StepButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
//        return;
//    }

        // Get Current Position

    if (! doFocuserGetPosition(&curPos)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position (AdjustFocuserDialog::StepButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }

    newPos = curPos + stepSize;
    if ((newPos < 0) || (newPos > ESATTO_FOCUSER_MAX_STEP)) {
        mainWindow->StatusPrint("*** Warning - Step would move focuser outside of range (AdjustFocuserDialog::StepButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }

    // Step focuser

    if (! doFocuserMoveAbs(newPos)) {
        sprintf(Message, "*** Warning - Can't move focuser by %d steps (on_StepButton_clicked)", stepSize);
        mainWindow->StatusPrint(Message);
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }


    // Wait for focuser to stop

    myTimer.restart();
    do {
        if (! doFocuserIsMoving()) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 20000.0);


    // Get new position & inform user

    if (! doFocuserGetPosition(&curPos)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position (on_StepButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }
    sprintf(Message, "*** Info - New focuser position: %d (on_StepButton_clicked).", curPos);
    mainWindow->StatusPrint(Message);

    // Set new position/temperature in dialog box too

    sprintf(text, "%d", curPos);
    ui->PositionLabel->setText(text);
    if (! doFocuserGetTemperature(&settingsPtr->Temperature)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser temperature (on_StepButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }
    sprintf(text, "%lf", settingsPtr->Temperature);
    ui->TemperatureLabel->setText(text);

//    mainWindow->zwoEAFFocuser->Release();
    return;
}


void AdjustFocuserDialog::on_PositionComboBox_currentIndexChanged(int index) {

    // Set absolute goto position spin box to "new" selected focus set

    ui->AbsolutePositionSpinBox->setValue(mainWindow->FocuserSettings.FocusPositionValues[index]);
}


void AdjustFocuserDialog::on_AbsoluteGotoButton_clicked() {

    char Message[160];
    QElapsedTimer myTimer;

    // Get new position

    int position = ui->AbsolutePositionSpinBox->value();

    // Grab control of focuser if available

//    bool gotIt = false;
//    myTimer.start();
//    do {
//        if ((gotIt = mainWindow->zwoEAFFocuser->Grab(false))) break;
//        DoMainEvents();
//    } while (myTimer.elapsed() < 5000.0);

//    if (! gotIt) {
//        mainWindow->StatusPrint("*** Warning - focuser busy, can't get access. (on_AbsoluteGotoButton_clicked).");
//        return;
//    }

    // Move focuser to new position

    if (! doFocuserMoveAbs(position)) {
        sprintf(Message, "*** Warning - Can't move focuser to new position: %d (on_AbsoluteGotoButton_clicked).", position);
        mainWindow->StatusPrint(Message);
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }

//    mainWindow->zwoEAFFocuser->Release();

    return;
}


void AdjustFocuserDialog::on_NewButton_clicked() {

    char Message[200], posName[MAX_FOCUS_POSITION_NAME_LENGTH];
    int position;
    double temperature;
    QElapsedTimer myTimer;

    // Check if there is room in focus position list

    if (mainWindow->FocuserSettings.numFocusPositions >= MAX_NUM_FOCUS_POSITIONS) {
        sprintf(Message, "*** Warning - Focus Position list is full, increase MAX_NUM_FOCUS_POSITIONS (on_NewButton_Clicked)");
        mainWindow->StatusPrint(Message);
        return;
    }

    // Ask user for Name of focus position

    if (querySDialog == nullptr) {
        querySDialog = new QuerySDialog();
    }
    strncpy(posName, "New Position", sizeof(posName)-1);
    if (! querySDialog->ExecTheDialog("Please enter name of new focus position:", posName, sizeof(posName)-1)) {
        return;
    }

    // Get current focus position as value for this named focus.

        // Grab control of focuser if available

//    bool gotIt = false;
//    myTimer.start();
//    do {
//        if ((gotIt = mainWindow->zwoEAFFocuser->Grab(false))) break;
//        DoMainEvents();
//    } while (myTimer.elapsed() < 5000.0);

//    if (! gotIt) {
//        mainWindow->StatusPrint("*** Warning - Robofocuser busy, can't get current values (on_NewButton_clicked).");
//        return;
//    }

    if (! doFocuserGetPosition(&position)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position (on_NewButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }

    if (! doFocuserGetTemperature(&temperature)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser temperature (on_NewButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }

    // Save info to named focus list, and update combobox

    int i = mainWindow->FocuserSettings.numFocusPositions;
    mainWindow->FocuserSettings.FocusPositionValues[i] = position;
    strncpy(mainWindow->FocuserSettings.FocusPositionNames[i], posName, sizeof(posName));
    mainWindow->FocuserSettings.FocusPositionTemps[i] = mainWindow->FocuserSettings.Temperature;
    mainWindow->FocuserSettings.numFocusPositions++;
    sprintf(Message, "%s - %05d %5.1lf", posName, position, temperature);
    ui->PositionComboBox->addItem(Message);

//    mainWindow->zwoEAFFocuser->Release();
}


void AdjustFocuserDialog::on_SetButton_clicked() {

    QElapsedTimer myTimer;
    char text[160];

    // Get current focus set index from combo box

    int index = ui->PositionComboBox->currentIndex();

    // Get current focus position & temperature

        // Grab control of focuser if available

//    bool gotIt = false;
//    myTimer.start();
//    do {
//        if ((gotIt = mainWindow->zwoEAFFocuser->Grab(true))) break;
//        DoMainEvents();
//    } while (myTimer.elapsed() < 5000.0);

//    if (! gotIt) {
//        mainWindow->StatusPrint("*** Warning - focuser busy, can't get access. (on_SetButton_clicked).");
//        return;
//    }

    int curPos;
    double curTemp;
    if (! doFocuserGetPosition(&curPos)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position (on_NewButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }
    if (! doFocuserGetTemperature(&curTemp)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position (on_NewButton_clicked).");
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }

    // Update current focus set with current focus position

    mainWindow->FocuserSettings.FocusPositionValues[index] = curPos;
    mainWindow->FocuserSettings.FocusPositionTemps[index] = curTemp;
    sprintf(text, "%s: %05d", mainWindow->FocuserSettings.FocusPositionNames[index],
            mainWindow->FocuserSettings.FocusPositionValues[index]);
    ui->PositionComboBox->setItemText(index, text);

//    mainWindow->zwoEAFFocuser->Release();
    return;
}


void AdjustFocuserDialog::on_DeleteButton_clicked() {

    // Get current focus set index from combo box

    int index = ui->PositionComboBox->currentIndex();

    // If its the last set, just decrement # of focus sets, else move later ones up

    if (index != mainWindow->FocuserSettings.numFocusPositions) {
        for (int i=index; i<mainWindow->FocuserSettings.numFocusPositions-1; i++) {
            strncpy(&mainWindow->FocuserSettings.FocusPositionNames[i][0],
                    &mainWindow->FocuserSettings.FocusPositionNames[i+1][0],
                    sizeof(mainWindow->FocuserSettings.FocusPositionNames[i])-1);
            mainWindow->FocuserSettings.FocusPositionTemps[i] = mainWindow->FocuserSettings.FocusPositionTemps[i+1];
            mainWindow->FocuserSettings.FocusPositionValues[i] = mainWindow->FocuserSettings.FocusPositionValues[i+1];
        }
    }
    mainWindow->FocuserSettings.numFocusPositions--;
    ui->PositionComboBox->removeItem(index);
}


void AdjustFocuserDialog::on_SaveButtonBox_accepted() {

}

void AdjustFocuserDialog::on_CloseButton_clicked() {

    hide();
}

void AdjustFocuserDialog::on_ResetPositionButton_clicked() {

    int answer, newPos;
    double fValue;
    QElapsedTimer myTimer;

    // Grab control of focuser if available

//    bool gotIt = false;
//    myTimer.start();
//    do {
//        if ((gotIt = mainWindow->zwoEAFFocuser->Grab(true))) break;
//        DoMainEvents();
//    } while (myTimer.elapsed() < 5000.0);

//    if (! gotIt) {
//        mainWindow->StatusPrint("*** Warning - focuser busy, can't get access. (on_SetButton_clicked).");
//        return;
//    }

    // Check to make sure user really wants to reset position

    if (yesNoDialog == nullptr)
        yesNoDialog = new YesNoDialog();

    answer = yesNoDialog->ShowTheDialog("Sure you want to reset focuser's absolute position value?");
    if (answer != YES) {
//        mainWindow->zwoEAFFocuser->Release();
        return;
    }

    // Ask user for new focuser position value (does not move focuser, just reassign position value

    if (queryRDialog == nullptr)
        queryRDialog = new QueryRDialog();

    bool success = queryRDialog->QueryR("Enter new value for current focuser position", &fValue, "", 0.0, 65000.0);
    if (success) {
        newPos = int(fValue);
        doFocuserSyncPosition(newPos);
    }
//    mainWindow->zwoEAFFocuser->Release();

}
