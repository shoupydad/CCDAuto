#include "zwoeaf.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "externs.h"

extern MainWindow *mainWindow;

ZwoEAF::ZwoEAF() {

    accessSemaphore = new QSemaphore(0);
    Connected = false;
}


bool ZwoEAF::Connect() {

    char Message[400];
    EAF_ERROR_CODE err;

    // Get number of focuses attached (as if we have more than one...)

    int EAF_count = EAFGetNum();
    if (EAF_count <= 0) {
        mainWindow->StatusPrint("*** Warning - No EAF focuser connected (ZwoEAF::Connect)");
        return false;
    }

    // Choose the first focuser (again, as if we have more than one)

    err = EAFGetID(0, &EAFInfo.ID);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Failed to get focuser ID, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    err = EAFGetProperty(EAFInfo.ID, &EAFInfo);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Failed to get focuser properties, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
//        printf("index %d: %s\n",i, EAFInfo.Name);

    // Open connection to driver

    err = EAFOpen(EAFInfo.ID);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't open focuser: %s, %d", EAFInfo.Name, EAFInfo.ID);
        mainWindow->StatusPrint(Message);
        return false;
    }
    sprintf(Message, "*** Info - Connected to focuser: %s", EAFInfo.Name);
    mainWindow->StatusPrint(Message);
    sprintf(Message, "*** Info - Max position: %d", EAFInfo.MaxStep);
    mainWindow->StatusPrint(Message);

    // Get current parameters

        // Temperature

    float fTemp;
    err = EAFGetTemp(EAFInfo.ID, &fTemp);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get focuser temp, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    curTemp = fTemp;
    sprintf(Message, "*** Info - Curent focuser temperature: %lf", curTemp);
    mainWindow->StatusPrint(Message);

        // Current position

    err = EAFGetPosition(EAFInfo.ID, &curPosition);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get focuser position, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    sprintf(Message, "*** Info - Current focuser position: %d", curPosition);
    mainWindow->StatusPrint(Message);

    // Backlash

    err = EAFGetBacklash(EAFInfo.ID, &backlash);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get focuser backlash, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    sprintf(Message, "*** Info - Current focuser backlash: %d", backlash);
    mainWindow->StatusPrint(Message);

    // Set operating modes

        // Set reverse direction

    err = EAFSetReverse(EAFInfo.ID, true);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't set focuser to reverse, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    mainWindow->StatusPrint("*** Info - Reversed EAF focuser direction");

        // Set maximum position based on our physical focuser

    err = EAFSetMaxStep(EAFInfo.ID, EAF_FOCUSER_MAX_STEP);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't set focuser max step, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    sprintf(Message, "*** Info - Set EAF focuser max position to: %d", EAF_FOCUSER_MAX_STEP);
    mainWindow->StatusPrint(Message);

        // Set backlash value

    err = EAFSetBacklash(EAFInfo.ID, EAF_FOCUSER_BACKLASH);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't set focuser backlash, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    sprintf(Message, "*** Info - Set EAF focuser backlash to: %d", EAF_FOCUSER_BACKLASH);
    mainWindow->StatusPrint(Message);


    Connected = true;
    accessSemaphore->release(1);
    mainWindow->DontUpdateFocuser = false;

    return true;
}


bool ZwoEAF::Disconnect() {

    EAFClose(EAFInfo.ID);
    Connected = false;
    return true;
}


bool ZwoEAF::GetPosition(int *position) {

    EAF_ERROR_CODE err;
    char Message[400];

    err = EAFGetPosition(EAFInfo.ID, &curPosition);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get focuser position, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    *position = curPosition;

    return true;
}


bool ZwoEAF::GetTemperature(double *temperature) {

    float fTemp;
    EAF_ERROR_CODE err;
    char Message[400];

    err = EAFGetTemp(EAFInfo.ID, &fTemp);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get focuser temp, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }
    curTemp = fTemp;
    *temperature = curTemp;

    return true;
}


bool ZwoEAF::MoveAbs(int position) {

    char Message[400];
    EAF_ERROR_CODE err;

    // Check if target position valid

    if (position > EAFInfo.MaxStep) {
        sprintf(Message, "*** Warning - Target focuser position (%d) is > max position (%d). Aborted", position, EAFInfo.MaxStep);
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (position < 0) {
        sprintf(Message, "*** Warning - Target focuser position (%d) is negative. Aborted", position);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Command the move

    err = EAFMove(EAFInfo.ID, position);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Error moving focuser to: %d, err: %d", position, err);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Let user know move was commanded

    sprintf(Message, "*** Info - Moving focuser to new position:  %d", position);
    mainWindow->StatusPrint(Message);

    // Wait for move to complete

//    while (isMoving()) {
//        DoMainEvents();
//    }

    return true;
}


bool ZwoEAF::MoveRel(int numSteps) {

    int newPos;
    char Message[400];
    EAF_ERROR_CODE err;

    // Check if new position is invalid

    newPos = curPosition + numSteps;
    if (newPos > EAFInfo.MaxStep) {
        sprintf(Message, "*** Warning - # of steps (%d) would move focuser beyond max position (%d). Aborted", numSteps, EAFInfo.MaxStep);
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (newPos < 0) {
        sprintf(Message, "*** Warning - # of steps (%d) would move focuser to negative position. Aborted", numSteps);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Command the move

    err = EAFMove(EAFInfo.ID, newPos);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Error moving focuser %d steps, err: %d", numSteps, err);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Wait for move to complete

//    while (isMoving()) {
//        DoMainEvents();
//    }

    return true;
}


bool ZwoEAF::Stop() {

    EAF_ERROR_CODE err;
    char Message[400];

    // Command stop

    err = EAFStop(EAFInfo.ID);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Error stopping focuser, err: %d", err);
        mainWindow->StatusPrint(Message);
        return false;
    }

    return true;
}


bool ZwoEAF::isMoving() {

    char Message[400];
    EAF_ERROR_CODE err;
    bool bMoving, pbHandControl;

    // Check if focuser moving

    err = EAFIsMoving(EAFInfo.ID, &bMoving, &pbHandControl);
    if (err != EAF_SUCCESS) {
        sprintf(Message, "*** Warning - Error checking focuser's movement %d", err);
        mainWindow->StatusPrint(Message);
        return false;
     }

    return bMoving;
}


bool ZwoEAF::Grab(bool wait) {

    bool GotIt;
//    char Message[200];

    if (! Connected) return false;

//    sprintf(Message, "*** DEBUG - Someone is trying to grab focuser (%d)", accessSemaphore->available());
//    mainWindow->StatusPrint(Message);
    if (! wait) {
        GotIt = accessSemaphore->tryAcquire(1);
        if (GotIt) {
//            sprintf(Message, "*** DEBUG - Someone just grabbed focuser (%d)", accessSemaphore->available());
//            mainWindow->StatusPrint(Message);
        }
        return GotIt;
    }

//    sprintf(Message, "*** DEBUG - Someone is trying to grab focuser (with wait) (%d)", accessSemaphore->available());
//    mainWindow->StatusPrint(Message);
    accessSemaphore->acquire(1);

    return true;
}


bool ZwoEAF::Release() {

//    char Message[200];

//    sprintf(Message, "*** DEBUG - Someone is trying to release focuser (%d)", accessSemaphore->available());
//    mainWindow->StatusPrint(Message);
    if (! Connected) return false;
    accessSemaphore->release(1);
//    sprintf(Message, "*** DEBUG - Someone just released focuser (%d)", accessSemaphore->available());
//    mainWindow->StatusPrint(Message);

    return true;
}

bool ZwoEAF::ResetCurPosValue(int newPosValue) {

    if ((newPosValue >= 0) && (newPosValue <= EAFInfo.MaxStep)) {
        EAFResetPostion(EAFInfo.ID, newPosValue);
        return true;
    }

    return false;
}


bool ZwoEAF::isConnected() {

    return Connected;
}
