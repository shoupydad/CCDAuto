#include <stdio.h>
#include <QString>
#include "doroutines.h"
#include "mainwindow.h"
#include "robofocuser.h"
#include "externs.h"

extern MainWindow *mainWindow;

RoboFocuser::RoboFocuser(void) {

    serialPortPtr = nullptr;
    Available = false;
    return;
}

RoboFocuser::~RoboFocuser(void)  {

    if (serialPortPtr != nullptr) {
        serialPortPtr->close();
        delete serialPortPtr;
    }
    serialPortPtr = nullptr;
    return;
}


bool RoboFocuser::Connect() {

    char buffer[160];
    char Message[200];
    int position;

    // If already connected, just say so and return

    if (isConnected()) {
        mainWindow->StatusPrint("*** Info - Already connected to robofocuser (Connect).");
        return true;
    }

    // Get all serial ports available

    QList<QSerialPortInfo> serialPortInfoList = QSerialPortInfo::availablePorts();

    // Search through list to find one we need

    mainWindow->StatusPrint("*** Info - Searching for robofocuser (Connect).");
    serialPortFound = false;
    for (int i=0; i<serialPortInfoList.length(); i++) {
        strncpy(buffer, qPrintable(serialPortInfoList.at(i).portName()), sizeof(buffer));
        if (strstr(buffer, "ttyUSB1") != nullptr) {
            serialPortInfo = QSerialPortInfo(serialPortInfoList.at(i));
            serialPortPtr = new QSerialPort(serialPortInfo);
            if (serialPortPtr->open(QSerialPort::ReadWrite)) {
                if (GetPosition(&position)) {
                    sprintf(Message, "*** Info - Current focuser position: %d", position);
                    mainWindow->StatusPrint(Message);
                    serialPortFound = true;
                    break;
                }
                serialPortPtr->close();
            }
            delete serialPortPtr;
            serialPortPtr = nullptr;
        }
    }

    // If not found, warn user & exit

    if (! serialPortFound) {
        mainWindow->StatusPrint("*** Warning - Couldn't find robofocuser serial port (Connect).");
        return false;
    }

    sprintf(buffer, "*** Info - Found robofocuser on serial port: %s (Connect)", qPrintable(serialPortInfo.portName()));
    mainWindow->StatusPrint(buffer);

    Available = true;
    return true;
}


bool RoboFocuser::Disconnect() {

    Available = false;

    if (serialPortPtr != nullptr) {
        serialPortPtr->close();
        delete serialPortPtr;
        serialPortPtr = nullptr;
    }

    return true;
}


bool RoboFocuser::isConnected() {

    if (serialPortPtr != nullptr)
        return serialPortPtr->isOpen();

    return false;
}


bool RoboFocuser::Grab() {

    if (! Available) return false;

    Available = false;
    return true;
}


bool RoboFocuser::Release() {

    if (isConnected())
        Available = true;
    return true;
}


bool RoboFocuser::SetUserButtonOnOff(short ButtonNum, bool On) {

    bool buttonState;
    char command[10] = "FP000000";
    char response[10], Message[160];

    // Check if serial port open

    if (serialPortPtr != nullptr) {
        if (! serialPortPtr->isOpen()) {
            mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (SetUserButtonOnOff)\n");
            return false;
        }
    } else {
        mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (SetUserButtonOnOff)\n");
        return false;
    }

    // Get current state of all buttons

    this->AddCheckSum(command);
    if (!this->SendCommand(command, response, 2000)) {
        return false;
    }

    // Check valid response

    if (strncmp(response, "FP", 2) != 0) {
        return false;
    }

    // Change only the user button requested

    if (On)
        response[ButtonNum + 3] = '2';
    else
        response[ButtonNum + 3] = '1';

    // Send new command to turn button on/off

    strncpy(command, response, sizeof(command));
    this->AddCheckSum(command);
    if (!this->SendCommand(command, response, 2000)) {
        return false;
    }

    // Double check that it was set on/off

    if (strncmp(response, "FP", 2) != 0) {
        return false;
    }

    buttonState = (response[ButtonNum + 3] == '2');
    if ((On && (!buttonState)) || ((!On) && buttonState)) {
        sprintf(Message, "*** Warning - Wasn't able to turn On/Off AC Power #%d", ButtonNum);
        mainWindow->StatusPrint(Message);
        return false;
    }

    return true;
}


bool RoboFocuser::GetUserButtonState(short Button) {

    bool buttonState;
    char command[10] = "FP000000";
    char response[10];
    char Message[160];

    // Check if serial port open

    if (serialPortPtr != nullptr) {
        if (! serialPortPtr->isOpen()) {
            mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetUserButtonState)\n");
            return false;
        }
    } else {
        mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetUserButtonState)\n");
        return false;
    }

    this->AddCheckSum(command);

    if (!this->SendCommand(command, response, 2000)) {
        return false;  // if not success, return false;
    }

    if (strncmp(response, "FP", 2) != 0) {
        sprintf(Message, "*** Warning - Bad response from RoboFocuser: %s  (RoboFocuser::GetUserButtonState)", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    buttonState = (response[3+Button] == '2');
    return buttonState;
}


bool RoboFocuser::SendCommand(char *Command, char *Response, int wait_mSecs) {

    char ch, Message[160];
    int numBytes;
    bool GotF;
    QElapsedTimer timer;

    // Check if serial port open

    if (serialPortPtr != nullptr) {
        if (! serialPortPtr->isOpen()) {
            mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (SendCommand)\n");
            return false;
        }
    } else {
        mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (SendCommand)\n");
        return false;
    }

    DontUpdate = true;

    // Clear off any waiting "responses"

    while (serialPortPtr->bytesAvailable() > 0)
        serialPortPtr->getChar(&ch);

    // Send command to robofocuser

    serialPortPtr->write(Command, qint64(strlen(Command)));
    usleep(500000);
//    serialPortPtr->flush();
//    usleep(500000);

    // Wait for response, but not forever...

    numBytes = 0;
    ch = 0;
    GotF = false;
    timer.start();
    QByteArray readData = serialPortPtr->readAll();
    do {
        while (serialPortPtr->waitForReadyRead(10))
            readData.append(serialPortPtr->readAll());

        if (serialPortPtr->error() == QSerialPort::ReadError) {
            sprintf(Message, "Read error reading from port %s, %s (SendCommand)", qPrintable(serialPortPtr->portName()),
                    qPrintable(serialPortPtr->errorString()));
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return false;
        }
        for (int i=0; i<readData.length(); i++) {
            ch = readData.at(i);
            if (!GotF) {
                GotF = (ch == 'F');
            }
            if (GotF) {
                Response[numBytes++] = ch;
                if (numBytes == 8) {
                    Response[numBytes] = '\0';
                    DontUpdate = false;
                    return true;
                }
            }
        }
    } while (timer.elapsed() < wait_mSecs);

    sprintf(Message, "*** Warning - Timed Out waiting for RoboFocuser response %s, %s  (RoboFocuser::SendCommand)",
            qPrintable(serialPortPtr->portName()), Command);
    mainWindow->StatusPrint(Message);
    DontUpdate = false;
    return false;
}

void RoboFocuser::AddCheckSum(char *buffer) {

    int length, sum, i;

    length = int(strlen(buffer));
    sum = 0;
    for (i = 0; i < length; i++)
        sum += buffer[i];
    buffer[i] = char(sum);
    buffer[i+1] = 0;
}

bool RoboFocuser::GetPosition(int *position) {

    char command[10] = "FG000000";
    char response[10];
    char Message[160];
    unsigned int pos;

    // Check if serial port open

    if (serialPortPtr != nullptr) {
        if (! serialPortPtr->isOpen()) {
            mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetPosition)\n");
            return false;
        }
    } else {
        mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetPosition)\n");
        return false;
    }

    this->AddCheckSum(command);

    if (!this->SendCommand(command, response, 2000)) {
        return false;
    }

    if (strncmp(response, "FD", 2) != 0) {
        sprintf(Message, "*** Warning - Bad response from RoboFocuser: %s  (RoboFocuser::GetPosition)", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    sscanf(response, "FD%d", &pos);
    if (pos > MAX_ROBOFOCUSER_POSITION) {
        sprintf(Message, "*** Warning - Bad position from RoboFocuser: %s  (RoboFocuser::GetPosition)", response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    *position = pos;
    return true;
}

bool RoboFocuser::GoToPosition(int position) {

    int curPosition, delta;
    char command[20], response[20], Message[160];

    // Check if serial port open

    if (serialPortPtr != nullptr) {
        if (! serialPortPtr->isOpen()) {
            mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetPosition)\n");
            return false;
        }
    } else {
        mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetPosition)\n");
        return false;
    }

    // Get current position

    if (! GetPosition(&curPosition)) {
        return false;
    }

    // Check validity of new position

    if ((position < MIN_ROBOFOCUSER_POSITION) || (position > MAX_ROBOFOCUSER_POSITION)) {
        sprintf(Message, "*** Warning - New position for RoboFocuser is invalid: %d (RoboFocuser::GoToPosition)",
                position);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Send either FO (move out) or FI (move in) command

    delta = position - curPosition;
    if (delta == 0) {
        return true;
    } else if (delta > 0)
        sprintf(command, "FO%06d", delta);
    else
        sprintf(command, "FI%06d", abs(delta));

    this->AddCheckSum(command);

    // Let user know what we are doing

    sprintf(Message, "*** Info - Moving focus by %d step to position %d (GoToPosition)", delta, position);
    mainWindow->StatusPrint(Message);

    if (!this->SendCommand(command, response, 10000)) {
        sprintf(Message, "*** Warning - Failed to send command to RoboFocuser: %s (RoboFocuser::GoToPosition)",
                command);
        mainWindow->StatusPrint(Message);
        return false;  // if not success, return false
    }
    DoMainEvents();

    // Check if we are at the correct position

    if (! GetPosition(&curPosition)) {
        return false;
    }

    if (curPosition != position) {
        sprintf(Message, "*** Warning - Failed to move to RoboFocuser position: %d (RoboFocuser::GoToPosition)",
                position);
        mainWindow->StatusPrint(Message);
        return false;
    }

    return true;
}


bool RoboFocuser::GetTemperature(double *Temperature) {

    char command[10] = "FT000000";
    char response[10];
    char Message[160];
    int rawTemperature;

    // Check if serial port open

    if (serialPortPtr != nullptr) {
        if (! serialPortPtr->isOpen()) {
            mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetPosition)\n");
            return false;
        }
    } else {
        mainWindow->StatusPrint("*** Warning - Not connected to robofocuser, connect first (GetPosition)\n");
        return false;
    }

    this->AddCheckSum(command);

    if (!this->SendCommand(command, response, 2000)) {
        return false;  // if not success, return false;
    }

    if (strncmp(response, "FT", 2) != 0) {
        sprintf(Message, "*** Warning - Bad response from RoboFocuser: %s  (RoboFocuser::GetTemperature)",
                response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    sscanf(response, "FT%d", &rawTemperature);
    if ((rawTemperature < MIN_ROBOFOCUSER_TEMPERATURE) || (rawTemperature > MAX_ROBOFOCUSER_TEMPERATURE)) {
        sprintf(Message, "*** Warning - Bad response from RoboFocuser: %s  (RoboFocuser::GetTemperature)",
                response);
        mainWindow->StatusPrint(Message);
        return false;
    }

    *Temperature = ((rawTemperature*mainWindow->FocuserSettings.TempCalSlope + mainWindow->FocuserSettings.TempCalZeroPoint)-273.15)*9.0/5.0 + 32.0;

    return true;
}
