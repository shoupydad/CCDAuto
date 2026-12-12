#include <QElapsedTimer>
#include "instrumentcontroller.h"
#include "defines.h"
#include "doroutines.h"
#include "mainwindow.h"
#include "externs.h"

extern MainWindow *mainWindow;

InstrumentController::InstrumentController() {

    Available = false;
    ISInitialized = false;
    ISCurrentPort = -1;
    serialPortPtr = nullptr;
    return;
}


bool InstrumentController::Grab() {

    if (! Available) return false;

    Available = false;
    return true;
}


void InstrumentController::Release() {

    Available = true;
}


bool InstrumentController::isConnected() {

    if (serialPortPtr == nullptr) return false;

    if (! serialPortPtr->isOpen()) return false;

    return true;
}


bool InstrumentController::Connect() {

    char Message[160];
    char buffer[160];

    if (isConnected()) return true;

    // Get all serial ports available

    QList<QSerialPortInfo> serialPortInfoList = QSerialPortInfo::availablePorts();

    // Search through list to find one we need

    serialPortFound = false;
    for (int i=0; i<serialPortInfoList.length(); i++) {
        strncpy(buffer, qPrintable(serialPortInfoList.at(i).portName()), sizeof(buffer));

        if (strcmp(buffer, INSTRUMENT_CONTROLLER_PORT_NAME) == 0) {  // this is Observatory Controller
            serialPortInfo = QSerialPortInfo(serialPortInfoList.at(i));
            serialPortFound = true;
        }
    }

    if (! serialPortFound) {
        sprintf(Message, "*** Warning - Couldn't find instrument controller serial port: %s"
                "(InstrumentController::Init).", INSTRUMENT_CONTROLLER_PORT_NAME);
        mainWindow->StatusPrint(Message);
        return false;
    }

    serialPortPtr = new QSerialPort(serialPortInfo);

    if (! serialPortPtr->isOpen()) {
        if (! serialPortPtr->open(QSerialPort::ReadWrite)) {
            sprintf(Message, "*** Warning - Couldn't open instrument controller serial port: %s"
                    "(InstrumentController::Init).", INSTRUMENT_CONTROLLER_PORT_NAME);
            mainWindow->StatusPrint(Message);
            return false;
        }
    }
    Available = true;
    return true;
}


void InstrumentController::Disconnect() {

    if (serialPortPtr != nullptr) {
        serialPortPtr->close();
        delete serialPortPtr;
        serialPortPtr = nullptr;
    }

    Available = false;
}


InstrumentController::~InstrumentController() {

    Disconnect();
}


bool InstrumentController::SendCommand(const char *command, char *response, int MaxNumBytes, int wait_mSecs) {

    int numBytes;
    char ch;
    char Message[160];

    // Check if connected to controller (serial port open)

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Not connected to instrument controller (SendCommand)");
        return false;
    }

    // Clear off any waiting "responses"

    while (serialPortPtr->bytesAvailable() > 0)
        serialPortPtr->getChar(&ch);

    // Send command to observatory controller

    serialPortPtr->write(command, qint64(strlen(command)));
    serialPortPtr->flush();

    // Get response from controller, but only wait for limited time

    numBytes = 0;
    ch = 0;

    QByteArray readData = serialPortPtr->readAll();
    QElapsedTimer myTimer;
    myTimer.start();
    do {
        while (serialPortPtr->waitForReadyRead(10))
            readData.append(serialPortPtr->readAll());

        if (serialPortPtr->error() == QSerialPort::ReadError) {
            sprintf(Message, "Read error reading from port %s, %s (SendCommand)", qPrintable(serialPortPtr->portName()),
                    qPrintable(serialPortPtr->errorString()));
            mainWindow->StatusPrint(Message);
            return false;
        }
        for (int i=0; i<readData.length(); i++) {
            ch = readData.at(numBytes);
            response[numBytes++] = ch;
            if (ch == '#') {
                response[numBytes] = 0;
                break;
            }
            if (numBytes >= MaxNumBytes-1) break;
        }
        if (ch == '#') return true;

        if (numBytes >= MaxNumBytes-1) {
            response[MaxNumBytes] = 0;
            sprintf(Message, "*** Warning - Too many bytes in instrument controller response: %s (SendCommand).",
                    response);
            mainWindow->StatusPrint(Message);
            return false;
        }
    } while (myTimer.elapsed() < wait_mSecs);

    return false;
}


bool InstrumentController::MCOpen() {

    char response[80], Message[160];

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't open mirror covers.  Connect first (MCOpen)");
        return false;
    }

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_OPEN_COVERS, response, sizeof(response),
                      TC_MC_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(MCOpen).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (MCOpen).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;
}


bool InstrumentController::MCClose() {

    char response[80], Message[160];

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't close mirror covers.  Connect first (MCClose)");
        return false;
    }

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_CLOSE_COVERS, response, sizeof(response),
                      TC_MC_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(MCClose).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (MCClose).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;
}


bool InstrumentController::MCGetStatus(char *status, int len) {

    char response[80], Message[320];

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't get mirror cover status.  Connect first (MCGetStatus)");
        return false;
    }

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_GET_STATUS_COVERS, response, sizeof(response),
                      TC_GET_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(MCGetStatus).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    strncpy(status, response, len);
    return true;
}


bool InstrumentController::ISHome() {

    char response[80], Message[160];

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't home instrument selector.  Connect first (ISHome)");
        return false;
    }

    // Send controller instrument selector home command

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_HOME_IS, response, sizeof(response),
                      TC_IS_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(ISHome).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Check if function was successful

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (ISHome).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // It was, so set position to home (0)

    ISCurrentPort = 0;
    ISInitialized = true;

    return true;
}


bool InstrumentController::ISIsHome() {

    int port;

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't check if instrument selector home.  Connect first (ISIsHome)");
        return false;
    }

    // Get current instrument selector position & check against home position

    if (!ISGetPort(&port)) {
        mainWindow->StatusPrint("*** Warning - Error getting instrument selector position (ISIsHome)");
        return false;
    }

    return (port == 0);
}


bool InstrumentController::ISGetPort(int *port) {

    char response[80], Message[320];
    short value;

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't get instrument selector position.  Connect first (ISGetPort)");
        return false;
    }

    // Send controller get instrument position command

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_GET_IS_POSITION, response, sizeof(response),
                      TC_GET_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(ISGetPort).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Decode current position from response

    int numGot = sscanf(response, "$IS_AT %hi#", &value);
    if (numGot < 1) {
        sprintf(Message, "*** Warning - Invalid controller response: %s (ISGetPosition).",
                response);
        mainWindow->StatusPrint(Message);
        return false;
    } else if ((value < 0) || (value > 4)) {
//        sprintf(Message, "*** Warning - Invalid instrument selector position: %d, %s (ISGetPosition).",
//                value, response);
//        mainWindow->StatusPrint(Message);
        return false;
    }
    *port = value;
    ISCurrentPort = value;
    return true;
}


bool InstrumentController::ISMoveToPort(short port) {

    bool Success;
    char Message[320], response[80], command[80];

    Success = false;

    if (SettingISCheckBoxBySoftware) return true;

    // Check if port requested is valid

    if ((port < 1) || (port > 4)) {  // check for valid port number
        sprintf(Message, "*** Warning - Invalid port number: %d (ISMoveToPort).", port);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't open mirror covers.  Connect first (ISMoveToPort)");
        return false;
    }

    if (ISCurrentPort != port) {

        // Send controller get instrument position command

        response[0] = 0;
        sprintf(command, "%s %d#", INSTRUMENT_CONTROLLER_MOV_IS, port);
        if (! SendCommand(command, response, sizeof(response), TC_IS_WAITTIME_MS)) {
            sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                    "(ISMoveToPort).", response);
            mainWindow->StatusPrint(Message);
            return false;
        }

        // Check if function was successful

        if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
            sprintf(Message, "*** Warning - Controller reponse not %s: %s (ISMoveToPort).",
                    INSTRUMENT_CONTROLLER_SUCCESS, response);
            mainWindow->StatusPrint(Message);
            return false;
        }
    } else {
        Success = true;
    }

    return Success;
}


bool InstrumentController::ISMoveRelative(int numSteps) {

    char Message[320], response[80], command[80];

    // Check if # of steps is reasonable

    if ((numSteps < -1600) || (numSteps > 1600)) {
        sprintf(Message, "*** Warning - Number of steps is invalid: %d (ISMoveRelative).", numSteps);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't step instrument selector.  Connect first (ISMoveRelative)");
        return false;
    }

    // Send controller get instrument position command

    response[0] = 0;
    sprintf(command, "%s %d#", INSTRUMENT_CONTROLLER_STEP_IS, numSteps);
    if (! SendCommand(command, response, sizeof(response), TC_IS_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(ISMoveRelative).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Check if function was successful

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (ISMoveRelative).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    return true;
}


bool InstrumentController::SPLampOn() {

    char response[80], Message[160];

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't turn on spectrograph lamp.  Connect first (SPLampOn)");
        return false;
    }

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_SPECTRO_LAMP_ON, response, sizeof(response),
                      TC_SP_LAMP_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(SPLampOn).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (SPLampOn).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;

}


bool InstrumentController::SPLampOff() {

    char response[80], Message[320];

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't turn off spectrograph lamp.  Connect first (SPLampOff)");
        return false;
    }

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_SPECTRO_LAMP_OFF, response, sizeof(response),
                      TC_SP_LAMP_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(SPLampOff).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (SpLampOff).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;

}


bool InstrumentController::SPSetWavelengthMicrometer(double wavelength) {


    char Message[320], response[80], command[80];

    // Check if wavelength reasonable

    if ((wavelength < 4000) || (wavelength > 7000)) {
        sprintf(Message, "*** Warning - Wavelength is invalid: %d (SPSetWavelengthMicrometer).", int(wavelength));
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't set spectrograph micrometer.  Connect first (SPSetWavelengthMicrometer)");
        return false;
    }

    // Send controller step micrometer command

    response[0] = 0;
    sprintf(command, "%s %d#", INSTRUMENT_CONTROLLER_SPECTRO_MOVE_MIC, int(wavelength));
    if (! SendCommand(command, response, sizeof(response), TC_SP_WAVELENGTH_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(SPStepWavelengthMicrometer).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Check if function was successful

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (SPSetWavelengthMicrometer).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    return true;
}


bool InstrumentController::ACTurnOn(int outlet) {

    char response[80], Message[160], command[80];

    // Check if outlet number is reasonable

    if ((outlet < 1) || (outlet > 8)) {
        sprintf(Message, "*** Warning - Outlet # is invalid: %d (ACTurnOn).", outlet);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't turn on AC Outlet.  Connect first (ACTurnOn)");
        return false;
    }

    // Send controller turn on AC command

    response[0] = 0;
    sprintf(command, "%s %d#", INSTRUMENT_CONTROLLER_AC_ON, outlet);
    if (! SendCommand(command, response, sizeof(response), TC_AC_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(ACTurnOn).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (ACTurnOn).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;

}


bool InstrumentController::ACTurnOff(int outlet) {

    char response[80], Message[320], command[80];

    // Check if outlet number is reasonable

    if ((outlet < 1) || (outlet > 8)) {
        sprintf(Message, "*** Warning - Outlet # is invalid: %d (ACTurnOn).", outlet);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't turn off AC Outlet.  Connect first (ACTurnOff)");
        return false;
    }

    // Send controller turn off AC command

    response[0] = 0;
    sprintf(command, "%s %d#", INSTRUMENT_CONTROLLER_AC_OFF, outlet);
    if (! SendCommand(command, response, sizeof(response), TC_AC_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(ACTurnOff).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (strcmp(response, INSTRUMENT_CONTROLLER_SUCCESS) != 0) {
        sprintf(Message, "*** Warning - Controller reponse not %s: %s (ACTurnOff).",
                INSTRUMENT_CONTROLLER_SUCCESS, response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;

}


bool InstrumentController::ACGetState(int *state) {

    char response[80], Message[320];
    short value;

    if (! isConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't get AC Outlets state.  Connect first (ACGetState)");
        return false;
    }

    // Send controller get AC state command

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_AC_GET, response, sizeof(response), TC_GET_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(ACGetState).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Decode current position from response

    int numGot = sscanf(response, "$AC_POW %hi#", &value);
    if (numGot < 1) {
        sprintf(Message, "*** Warning - Invalid controller response: %s (ACGetState).",
                response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    *state = value;

    return true;
}


bool InstrumentController::SPGetWavelengthSource(int *wavelength, bool *SourceOn) {


    char response[80], Message[320];
    int value;

    // Send controller get spectrograph wavelength & source status command

    response[0] = 0;
    if (! SendCommand(INSTRUMENT_CONTROLLER_SPECTRO_GET_WAVE, response, sizeof(response), TC_GET_WAITTIME_MS)) {
        sprintf(Message, "*** Warning - Error sending controller command or getting response: %s "
                "(SPGetWavelengthSource).", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // if wavelength < 0, then source is on

    int numGot = sscanf(response, "$SC_AT %i#", &value);
    if (numGot < 1) {
        sprintf(Message, "*** Warning - Invalid controller response: %s (SPGetWavelengthSource).",
                response);
        mainWindow->StatusPrint(Message);
        return false;
    }
    SPWavelength = abs(value);
    SPIsLampOn = (value < 0);

    *wavelength = abs(value);
    *SourceOn = (value < 0);

    return true;
}


