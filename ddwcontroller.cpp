#include "ddwcontroller.h"
#include <QElapsedTimer>

#include "defines.h"
#include "externs.h"
#include "doroutines.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

DDWController::DDWController(QObject *parent) : QObject(parent) {

    serialPortPtr = nullptr;
    inputTimer = new QTimer(this);
    connect(inputTimer, &QTimer::timeout, this, &DDWController::processDDWText);
    watchDogTimer = new QTimer(this);
    connect(watchDogTimer, &QTimer::timeout, this, &DDWController::watchDog);
    Available = false;
    shutterOpenCloseTime = DDW_DEFAULT_SHUTTER_TIME;
    domeLinked = false;
}


DDWController::~DDWController() {

    if (serialPortPtr != nullptr) {
        serialPortPtr->close();
        delete serialPortPtr;
    }
    Available = false;
}


bool DDWController::Connect() {

    char ch;
    char buffer[160], Message[300];

    // Check if we are already connected

    if (isConnected()) {
        mainWindow->StatusPrint("*** Info - Already connected to dome (Connect).");
        return true;
    }

    // Get all serial ports available

    QList<QSerialPortInfo> serialPortInfoList = QSerialPortInfo::availablePorts();

    // Search through list to find one we need

    mainWindow->StatusPrint("*** Info - Searching for dome (Connect).");
    serialPortFound = false;
    for (int i=0; i<serialPortInfoList.length(); i++) {
        strncpy(buffer, qPrintable(serialPortInfoList.at(i).portName()), sizeof(buffer)-1);
        if (strstr(buffer, "USB") != nullptr) {
            serialPortInfo = QSerialPortInfo(serialPortInfoList.at(i));
            serialPortPtr = new QSerialPort(serialPortInfo);
            if (serialPortPtr->open(QSerialPort::ReadWrite)) {
                for (int iTry=1; iTry<=2; iTry++) {
                    sprintf(Message, "*** Info - Try #%i for port %s (ddwcontroller::connect)\n", iTry, buffer);
                    mainWindow->StatusPrint(Message);
                    while (serialPortPtr->bytesAvailable() > 0)
                        serialPortPtr->getChar(&ch);
                    serialPortPtr->write("GINF");
                    serialPortPtr->flush();
                    RunMainIteration(1.0);
                    QByteArray readData = serialPortPtr->readAll();
                    while (serialPortPtr->waitForReadyRead(10))
                        readData.append(serialPortPtr->readAll());
                    if (readData.length() != 0) {
                        if (readData.at(0) == 'V') {
                            serialPortFound = true;
                            break;
                        }
                    }
                    RunMainIteration(0.5);
                }
                if (serialPortFound) break;
                serialPortPtr->close();
            }
            delete serialPortPtr;
            serialPortPtr = nullptr;
        }
    }

    // If not found, warn user & exit

    if (! serialPortFound) {
        mainWindow->StatusPrint("*** Warning - Couldn't find ddw dome serial port (Connect).");
        return false;
    }

    sprintf(buffer, "*** Info - Found dome on serial port: %s (Connect)", qPrintable(serialPortInfo.portName()));
    mainWindow->StatusPrint(buffer);

    numLines = numChars = 0; // Init saved lines input from ddw
    inputTimer->start(100);

    Available = true;
    domeLinked = false;
    return true;
}


bool DDWController::Disconnect() {

    if (serialPortPtr != nullptr) {
        serialPortPtr->close();
        delete serialPortPtr;
        serialPortPtr = nullptr;
    }

    Available = false;
    inputTimer->stop();
    mainWindow->StatusPrint("*** Info - Disconnected from dome (Disconnect).");
    domeLinked = false;
    return true;
}


bool DDWController::Grab() {

    if (! Available) return false;

    Available = false;
    return true;
}


bool DDWController::Release() {

    Available = true;
    return true;
}


void DDWController::processDDWText() {

    char ch;
    char Message[500];

    // Check if serial port open

    if (! isConnected()) return;

    // Read any data available from ddw (serial port)

    QByteArray readData = serialPortPtr->readAll();
    if (readData.length() <= 0) return;
    while (serialPortPtr->waitForReadyRead(100))
        readData.append(serialPortPtr->readAll());

    // If not data read, then just return

    if (readData.length() <= 0) {
//        mainWindow->StatusPrint("*** DEBUG - No DDW data. (processDDWText)");
        return;
    } else {
//        sprintf(Message, "*** DEBUG - Got %d bytes from ddw (processDDWText)", readData.length());
//        mainWindow->StatusPrint(Message);
    }

    // If data read, store it into saved lines of ddw input

    for (int i=0; i<readData.length(); i++) {
        ch = readData.at(i);
        if (ch == '\r') { // end of line (<cr>)?
            readBuffer[numLines][numChars] = 0;
            numLines++;
            numChars = 0;
        } else {
            readBuffer[numLines][numChars++] = ch;
        }
    }

    // Process all complete lines of input

    for (int iline=0; iline<numLines; iline++) {

        char *cptr = readBuffer[iline];
//       sprintf(Message, "*** DEBUG - Processing ddw line %i: %s (processDDWText)", iline, cptr);
//        mainWindow->StatusPrint(Message);

        switch (*cptr) {
            case 'V':
                ParseDDWInfo(cptr, &ddwInfo);
                numChars = 0;
                readBuffer[numLines][0] = 0;
                DDWInfoUpdated = true;
                break;
            case 'P':
                int current;
                sscanf(cptr, "P%d", &current);
                ddwInfo.CurrentDomeAzimuth = current;
                sprintf(Message, "%4.0f", double(current)/domeCountsPerDegreeCW);
                mainWindow->SetDomeAzimuthLabel(Message);
                break;
            case 'S':
                sprintf(Message, "*** DEBUG - Processing ddw line %i: %s (processDDWText)", iline, cptr);
                mainWindow->StatusPrint(Message);
                sscanf(cptr, "SZ%d", &shutterCurrentValue);
                numChars = 0;
                readBuffer[numLines][0] = 0;
                break;
            default:
//                sprintf(Message, "*** Warning - Invalid input from DDW: %s", cptr);
//                mainWindow->StatusPrint(Message);
                break;
        }
    }
    numChars = 0;
    numLines = 0;
}


bool DDWController::isConnected() {

    if (serialPortPtr != nullptr)
        return serialPortPtr->isOpen();

    return false;
}


bool DDWController::SendDDWText(const char *text) {

    char ch;
    char Message[160];

    if (! isConnected()) {
        sprintf(Message, "*** Warning - Can't send ddw command. Connect first. (SendCommand).");
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Make sure COM port is open

    if (! this->serialPortPtr->isOpen()) {
        strncpy(Message, "*** Warning - Trying to write to unopened serial port (SendCommand)", sizeof(Message)-1);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Clear off any waiting "responses"

    while (serialPortPtr->bytesAvailable() > 0)
        serialPortPtr->getChar(&ch);

    // Send command to dome controller

    serialPortPtr->write(text, qint64(strlen(text)));
    serialPortPtr->flush();

    return true;
}


bool DDWController::ClearAllInput() {

    // Clear off any input from ddw

    if (isConnected()) {
        QByteArray readData = serialPortPtr->readAll();
        while (serialPortPtr->waitForReadyRead(10))
            readData.append(serialPortPtr->readAll());
    }

    // Clear off any saved ddw input

    for (int i=0; i<DDW_MAX_NUM_LINES; i++) {
        readBuffer[i][0] = 0;
    }

     return true;
}


bool DDWController::isDomeHome(bool *DomeHome) {

    // Get dome status

    if (! isConnected()) return false;

    ClearAllInput();
    DDWInfoUpdated = false;
    if (! SendDDWText("GINF")) {
        mainWindow->StatusPrint("*** Warning - Can't get dome status (isDomeHome).");
        return false;
    }

    QElapsedTimer myTimer;
    myTimer.start();
    while (! DDWInfoUpdated) {
        DoMainEvents();
        if (myTimer.elapsed() > 5000.0) break;
    }

    if (! DDWInfoUpdated) {
        mainWindow->StatusPrint("*** Warning - Can't get dome status (isDomeHome).");
        return false;
    }

    *DomeHome = (ddwInfo.Home == 0);
    return true;
}


bool DDWController::OpenDomeShutter() {

    double startPercent, percent, lapsedSeconds;
    char Message[320];

    // Check if serial port to DDW is open

    if (! isConnected()) return false;

    // Check if DSR is closed (must be closed to open shutter)

    if (! GetDomeStatus()) {
        mainWindow->StatusPrint("*** WARNING - Can't get dome status to check on DSR (OpenDomeShutter)\n");
        return false;
    }

    if (ddwInfo.DSRState != DDW_DSR_CLOSED) {
        mainWindow->StatusPrint("*** WARNING - DSR must be closed before opening shutter (OpenDomeShutter)!\n");
        return false;
    }

    // Send shutter open command to ddw

    ClearAllInput();
    DDWInfoUpdated = false;
    shutterCurrentValue = -999;
    usleep(1000000);
    if (! SendDDWText("GOPN")) return false;

    // Monitor shutter open process

    if (shutterPercentOpen < 0)
        shutterPercentOpen = 0;
    startPercent = shutterPercentOpen;
    if (progressDialog == nullptr)
        progressDialog = new ProgressDialog();
    progressDialog->SetProgressLabelText("Dome Shutter Opening Progress");
    progressDialog->SetProgressBarValue(int(startPercent));
    progressDialog->ShowTheDialog();
    QElapsedTimer myTimer;
    myTimer.start();
    do {
        if (DDWInfoUpdated) break; // Got INF, must be fully open
        if (shutterCurrentValue > 27) {
            SendDDWText("GSTP");
            sprintf(Message, "*** Warning - Stopped shutter open due to large current: %d\n", shutterCurrentValue);
            mainWindow->StatusPrint(Message);
            progressDialog->HideTheDialog();
            return false;
        }
        lapsedSeconds = myTimer.elapsed()/1000.0;
        if (lapsedSeconds > shutterOpenCloseTime) {
            SendDDWText("GSTP");
            mainWindow->StatusPrint("*** Warning - Timed out waiting from shutter to open (OpenDomeShutter)\n");
            progressDialog->HideTheDialog();
            return false;
        }
        percent = startPercent + lapsedSeconds/shutterOpenCloseTime*100.0;
        if (percent > 100.0) percent = 100.0;
        if (percent < 0.0) percent = 0.0;
        progressDialog->SetProgressBarValue(int(percent));
        shutterPercentOpen = percent;
        if (progressDialog->CancelRequested) {
            SendDDWText("GSTP");
            progressDialog->HideTheDialog();
            return false;
        }
        DoMainEvents();
    } while (true);

    progressDialog->HideTheDialog();
    return true;
}


bool DDWController::CloseDomeShutter() {

    double startPercent, lapsedSeconds, percent;
    char Message[320];

    // Check if serial port to DDW is open

    if (! serialPortPtr->isOpen()) return false;


    // Check if DSR is closed (must be closed to close shutter)

    if (! GetDomeStatus()) {
        mainWindow->StatusPrint("*** WARNING - Can't get dome status to check on DSR (CloseDomeShutter)\n");
        return false;
    }

    if (ddwInfo.DSRState != DDW_DSR_CLOSED) {
        mainWindow->StatusPrint("*** WARNING - DSR must be closed before closing shutter (CloseDomeShutter)!\n");
        return false;
    }

    // Send shutter open command to ddw

    ClearAllInput();
    DDWInfoUpdated = false;
    shutterCurrentValue = -999;
    usleep(1000000);
    if (! SendDDWText("GCLS")) return false;

    // Monitor shutter close process

    if (shutterPercentOpen < 0)
        shutterPercentOpen = 0;
    startPercent = shutterPercentOpen;
    if (progressDialog == nullptr)
        progressDialog = new ProgressDialog();
    progressDialog->SetProgressLabelText("Dome Shutter Closing Progress");
    progressDialog->SetProgressBarValue(int(startPercent));
    progressDialog->ShowTheDialog();
    QElapsedTimer myTimer;
    myTimer.start();
    do {
        if (DDWInfoUpdated) break; // Got INF, must be fully open
        if (shutterCurrentValue > 27) {
            SendDDWText("GSTP");
            sprintf(Message, "*** Warning - Stopped shutter close due to large current: %d\n", shutterCurrentValue);
            mainWindow->StatusPrint(Message);
            progressDialog->HideTheDialog();
            return false;
        }
        lapsedSeconds = myTimer.elapsed()/1000.0;
        if (lapsedSeconds > shutterOpenCloseTime) {
            SendDDWText("GSTP");
            mainWindow->StatusPrint("*** Warning - Timed out waiting from shutter to close (OpenDomeShutter)\n");
            progressDialog->HideTheDialog();
            return false;
        }
        percent = startPercent + lapsedSeconds/shutterOpenCloseTime*100.0;
        if (percent > 100.0) percent = 100.0;
        if (percent < 0.0) percent = 0.0;
        progressDialog->SetProgressBarValue(int(percent));
        shutterPercentOpen = percent;
        if (progressDialog->CancelRequested) {
            SendDDWText("GSTP");
            progressDialog->HideTheDialog();
            return false;
        }
        DoMainEvents();
    } while (true);

    progressDialog->HideTheDialog();
    return true;
}


bool DDWController::GetDomeStatus() {

    char buffer[200], Message[500];

    // Check if serial port to DDW is open

    if (! serialPortPtr->isOpen()) return false;

    // Get dome status

        // Sent DDW Get Info command

    ClearAllInput();
    DDWInfoUpdated = false;
    if (! SendDDWText("GINF")) {
        mainWindow->StatusPrint("*** Warning - Can't get dome status (GetDomeStatus).");
        return false;
    }

        // Get Response from DDW

    RunMainIteration(1.0);
    QByteArray readData = serialPortPtr->readAll();
    while (serialPortPtr->waitForReadyRead(10))
        readData.append(serialPortPtr->readAll());

    if (readData.length() != 0) {
        if (readData.at(0) == 'V') {
            int numChars = 0;
            for (int i=0; i<readData.length(); i++) {
                char ch = readData.at(i);
                if (ch == '\r') { // end of line (<cr>)?
                    buffer[numChars] = 0;
                    numLines++;
                    numChars = 0;
                } else {
                    buffer[numChars++] = ch;
                }
            }
            ParseDDWInfo(buffer, &ddwInfo);
        } else {
            sprintf(Message, "*** Warning - Bad response from DDW: %s (GetDomeStatus).", buffer);
            mainWindow->StatusPrint(Message);
            return false;
        }
    }

    return true;
}


bool DDWController::SendDomeHome() {

    // Check if serial port to DDW is open

    if (! isConnected()) return false;

    // Send dome home commmand

    ClearAllInput();
    DDWInfoUpdated = false;
    if (! SendDDWText("GHOM")) {
        mainWindow->StatusPrint("*** Warning - Can't send dome home command (SendDomeHome).");
        return false;
    }

    // Track dome motion until complete

    mainWindow->StatusPrint("*** Info - Dome is moving home...\n");
    QElapsedTimer myTimer;
    myTimer.start();
    double lastAzi = ddwInfo.CurrentDomeAzimuth;
    double timeOfLastAziChange = myTimer.elapsed()/1000.0;
    do {
        if (DDWInfoUpdated) break; // Got VINF, must be done.
        if (lastAzi != ddwInfo.CurrentDomeAzimuth) {
            timeOfLastAziChange = myTimer.elapsed()/1000.0;
            lastAzi = ddwInfo.CurrentDomeAzimuth;
        } else if (myTimer.elapsed()/1000.0-timeOfLastAziChange > 5.0) {
            SendDDWText("GSTP");
            mainWindow->StatusPrint("*** WARNING - Dome is stuck, stopped rotation (SendDomeHome).\n");
            return false;
        }
        DoMainEvents();
    } while (true);

    mainWindow->StatusPrint("*** Info - Dome should be home...\n");
    return true;
}


bool DDWController::ParseDDWInfo(char *readLine, DDW_INFO *ddwInfoPtr) {

    int nItems, dummy;
    char buffer[1024], message[2048];
    short Slaved, ShutterState, DSRState, Home;

    nItems = sscanf(readLine, "V%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%d,"
                         "%d,%d,%d,%d,%d,%d,%d,%hu",
        &ddwInfoPtr->version, &ddwInfoPtr->TicksPerRotation, &ddwInfoPtr->HomePosition,
        &ddwInfoPtr->CoastDistance, &ddwInfoPtr->CurrentDomeAzimuth,
        &Slaved, &ShutterState, &DSRState,
        &Home, &ddwInfoPtr->HomePositionCCWEdge,
        &ddwInfoPtr->HomePositionCWEdge, &ddwInfoPtr->UserPinStatus,
        &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy, &dummy,
        &ddwInfoPtr->ScopeAzimuth);

        ddwInfoPtr->Slaved = Slaved;
        ddwInfoPtr->ShutterState = ShutterState;
        ddwInfoPtr->DSRState = DSRState;
        ddwInfoPtr->Home = Home;

    if (nItems != 21) {
        sprintf(message, "*** Warning - Bad format in DDW GINF response: %s\n", buffer);
        mainWindow->StatusPrint(message);
        return false;
    }
    domeCountsPerDegreeCW = ddwInfoPtr->TicksPerRotation/360.0;
    domeCurrentAzimuth = ddwInfoPtr->CurrentDomeAzimuth/domeCountsPerDegreeCW;
    domeHome = (ddwInfoPtr->Home == 0);
    if (ddwInfoPtr->ShutterState == 0)
        shutterPercentOpen = -99;
    else if (ddwInfoPtr->ShutterState == 1)
        shutterPercentOpen = 0;
    else
        shutterPercentOpen = 100;

    DSRInterlock = ddwInfoPtr->DSRState;
//    domeLinked = ddwInfoPtr->Slaved;  // We are not using DDW to track dome to scope.

    return true;

}


bool DDWController::isDomeLinked() {

    return domeLinked;
}


int DDWController::GetDomeAzimuth() {

    return int(ddwInfo.CurrentDomeAzimuth/domeCountsPerDegreeCW);
}


int DDWController::GetSlitPosition() {

    return ddwInfo.ShutterState;
}


bool DDWController::MoveDomeAbsAzi(double azimuth) {

    char buffer[200];

    // Check if serial port to DDW is open

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't move dome, connect first (MoveDomeAbsAzi)");
        return false;
    }

    // Check that requested azimuth is in range

    if ((azimuth < 0.0) || (azimuth > 360.0)) {
        sprintf(buffer, "*** Warning - Requested Dome Azimuth out of range: %lf (MoveDomeAbsAzi)\n", azimuth);
        mainWindow->StatusPrint(buffer);
        return false;
    }

    // Check if DSR is closed (must be closed to rotate dome)

//    if (! GetDomeStatus()) {
//        mainWindow->StatusPrint("*** WARNING - Can't get dome status to check on DSR (MoveDomeAbsAzi)\n");
//        return false;
//    }

//    if ((ddwInfo.Home == DDW_DOME_HOME) && (ddwInfo.DSRState != DDW_DSR_CLOSED)) {
//        mainWindow->StatusPrint("*** WARNING - DSR must be closed before rotating dome (MoveDomeAbsAzi)!\n");
//        return false;
//    }

    // Let user know we are rotating dome

    sprintf(buffer, "*** Info - Rotating dome to %lf (degs) azimuth ", azimuth);
    mainWindow->StatusPrint(buffer);

    // Turn off dome updates in main window

    mainWindow->DontUpdateDome = true;

    // Send command to ddw

    ClearAllInput();
    DDWInfoUpdated = false;
    usleep(1000000);  // delay for 1 sec.
    sprintf(buffer, "G%03d", int(azimuth));
    if (! SendDDWText(buffer)) {
        mainWindow->StatusPrint("*** Warning - Can't send dome rotate command (MoveDomeAbsAzi).\n");
        mainWindow->DontUpdateDome = false;
        return false;
    }

    // Track dome motion until complete

    mainWindow->StatusPrint("*** Info - Dome is moving...\n");
    QElapsedTimer myTimer;
    myTimer.start();
    double lastAzi = ddwInfo.CurrentDomeAzimuth;
    double timeOfLastAziChange = myTimer.elapsed()/1000.0;
    do {
        if (DDWInfoUpdated)
            break; // Got VINF, must be done.
        if (lastAzi != ddwInfo.CurrentDomeAzimuth) {
            timeOfLastAziChange = myTimer.elapsed()/1000.0;
            lastAzi = ddwInfo.CurrentDomeAzimuth;
        } else if (myTimer.elapsed()/1000.0-timeOfLastAziChange > 5.0) {
            SendDDWText("GSTP");
            mainWindow->StatusPrint("*** WARNING - Dome is stuck, stopped rotation (MoveDomeAbsAzi).\n");
            mainWindow->DontUpdateDome = false;
            return false;
        }
        DoMainEvents();
    } while (true);

    double curAzimuth = double(ddwInfo.CurrentDomeAzimuth)/domeCountsPerDegreeCW;
    double delAzi = curAzimuth - azimuth;
    if (delAzi > 180.0) delAzi -= 360.0;
    if (delAzi < -180.0) delAzi += 360.0;
    if (abs(delAzi) > 5.0) {
        sprintf(buffer, "*** Info - Current (%lf) & target (%lf) azimuth differ by %lf degrees", curAzimuth,
                azimuth, delAzi);
        mainWindow->StatusPrint(buffer);
    }

    mainWindow->StatusPrint("*** Info - Dome should be there...\n");
    mainWindow->DontUpdateDome = false;
    return true;
}


bool DDWController::LinkDomeToScope(bool LinkIt) {

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't link/unlink dome to/from scope, connect first (LinkDomeToScope)");
        return false;
    }

    if (LinkIt) {
        domeLinked = true;
        watchDogTimer->start(5000);
    } else {
        domeLinked = false;
        watchDogTimer->stop();
    }

    return true;
}


void DDWController::watchDog() {

    double scopeRA, scopeDEC, scopeAZ, scopeALT, TargetDomeAzimuth;
    char Message[200];
    char buffer[80];
    int hours, mins, secs;
    double lst, scopeHA;

    // If mount is slewing, return and wait until move finished...

    if (mainWindow->mount.IsMountSlewing()) return;

    // Get current position of mount

    if (! mainWindow->mount.getRADEC(&scopeRA, &scopeDEC)) {
        mainWindow->StatusPrint("*** Warning - Can't get scope position. (DDWController::watchDog)");
    } else {

        // Compute needed dome azimuth from scope DEC and HA

        mainWindow->GetLSTLabel(buffer, sizeof(buffer));
        sscanf(buffer, "%i:%i:%i", &hours, &mins, &secs);
        lst = hours + mins/60.0 + secs/3600.0;
        scopeHA = lst - scopeRA;
        if (scopeHA > 12.0) scopeHA -= 24.0;
        if (scopeHA < -12.0) scopeHA += 24.0;
        astroCalcs.EquatorialToHorizontal(scopeHA, scopeDEC, &scopeAZ, &scopeALT);
        if ((scopeAZ < 0.0) || (scopeAZ > 360.0)) {
            sprintf(Message, "*** Warning - Got bad scope Azimuth: %lf. (DDWController::watchDog)", scopeAZ);
            mainWindow->StatusPrint(Message);
        } else {
            TargetDomeAzimuth = CalcDomeAzFromScope(scopeHA, scopeDEC, mainWindow->mount.IsOTAWest());

            // Print debug message of what's happening

            sprintf(Message, "*** DEBUG - Dome-Link(before move): Scope AZ, Target AZ, Dome AZ: %lf, %lf, %i",
                    scopeAZ, TargetDomeAzimuth, GetDomeAzimuth());
            mainWindow->StatusPrint(Message);

            // Move dome if needed

            if (abs(TargetDomeAzimuth-double(GetDomeAzimuth())) > 5.0) {
                if (! Grab())
                    return;
                MoveDomeAbsAzi(TargetDomeAzimuth);
                Release();
            }
        }
    }
}


int DDWController::GetDSRState() {

    return ddwInfo.DSRState;
}


void DDWController::STOP() {

    SendDDWText("GSTP");
    usleep(500000);
    SendDDWText("GSTP");
}


double DDWController::CalcDomeAzFromScope(double scopeHA, double scopeDEC, bool OTAWest) {

    double domeAz, AZHALower, AZHAUpper, AZDECLower, AZDECUpper;
    double HALower, HAUpper;
    int iDecIndexLower, iDecIndexUpper, iHAIndexLower, iHAIndexUpper;

    if (! OTAWest) scopeHA = - scopeHA;

    if (scopeDEC < -5.0) scopeDEC = -5.0;
    if (scopeDEC > 90.0) scopeDEC = 90.0;
    if (scopeHA >= 0.0) {
        HALower = floor(scopeHA);
        HAUpper = HALower+1.0;
    } else {
        HAUpper = double(int(scopeHA));
        HALower = HAUpper-1.0;
    }


    iDecIndexLower = MapDECToIndex[int(scopeDEC+5.0)];
    iDecIndexUpper = iDecIndexLower + 1;
    if (iDecIndexUpper > 94) iDecIndexUpper = 94;
    iHAIndexLower = int(scopeHA+12.0);
    if (iHAIndexLower < 0) iHAIndexLower = 0;
    if (iHAIndexLower > 12) iHAIndexLower = 12;
    iHAIndexUpper = iHAIndexLower + 1;
    if (iHAIndexUpper > MAX_NUM_CAL_PTS-1) iHAIndexUpper = MAX_NUM_CAL_PTS-1;

    AZHALower = DomeScopeCals[iDecIndexLower][iHAIndexLower];
    AZHAUpper = DomeScopeCals[iDecIndexLower][iHAIndexUpper];
    AZDECLower = AZHALower + (AZHAUpper-AZHALower) * (scopeHA-HALower);

    AZHALower = DomeScopeCals[iDecIndexUpper][iHAIndexLower];
    AZHAUpper = DomeScopeCals[iDecIndexUpper][iHAIndexUpper];
    AZDECUpper = AZHALower + (AZHAUpper-AZHALower) * (scopeHA-HALower);

    domeAz = AZDECLower + (AZDECUpper-AZDECLower)/(DomeScopeCalsDecs[iDecIndexUpper]-DomeScopeCalsDecs[iDecIndexLower]) *
            (scopeDEC - DomeScopeCalsDecs[iDecIndexLower]);

    if (! OTAWest) domeAz = - domeAz;

    if (domeAz < 0.0) domeAz = 360.0 + domeAz;
    if (domeAz > 360.0) domeAz -= 360.0;

    return domeAz;
}

































