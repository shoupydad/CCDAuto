#include "mount.h"
#include "doroutines.h"
#include "externs.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

Mount::Mount(QObject *parent) : QObject(parent) {

    if (MOUNT_DIRECT_CONNECT) {
        connectedToTSXServer = false;
        connect(&tsxSocket, &QAbstractSocket::connected, this, &Mount::gotConnected);
//      connect(&tsxSocket, &QAbstractSocket::errorOccurred, this, &Mount::displayError);
//      connect(&tsxSocket, &QAbstractSocket::error, this, &Mount::displayError);
    }
    connectedToTSXServer = false;
    MountSlewing = false;
    OTAWest = true;
}


bool Mount::Connect() {

    QElapsedTimer connectTimer;
    char Message[200];

    if (MOUNT_DIRECT_CONNECT) {

        // Try to open connection to TheSkyX TCP Server

        connectedToTSXServer = false;

        tsxSocket.connectToHost(QHostAddress::LocalHost, 3040);

        connectTimer.start();
        do {
            usleep(1000);
        } while ((!connectedToTSXServer) && (connectTimer.elapsed() < 10000));

        if (! tsxSocket.waitForConnected(5000)) {
            int socketError = tsxSocket.error();
            sprintf(Message, "*** Warning - Timed out connecting to the TSX Server (%i)", socketError);
            mainWindow->StatusPrint(Message);
        }
        if (! connectedToTSXServer) {
            mainWindow->StatusPrint("*** Warning - Timed out connecting to the TSX Server");
            return false;
        }

        connectedToTSXServer = true;
        MountSlewing = false;
        mainWindow->StatusPrint("*** Info - Connected to TSX Server");
        return true;

    } else {

        if (! indiClient->linkToMount(INDI_MOUNT_NAME)) {
            sprintf(Message, "*** Warning - Can't connect to mount %s", INDI_MOUNT_NAME);
            mainWindow->StatusPrint(Message);
            return false;
        } else {
            sprintf(Message, "*** Info - Connected to indi mount %s", INDI_MOUNT_NAME);
            mainWindow->StatusPrint(Message);
            return true;
        }
    }
    return false;
}


bool Mount::Disconnect() {

    if (MOUNT_DIRECT_CONNECT) {
        tsxSocket.close();
        connectedToTSXServer = false;
    } else {
        indiClient->unlinkFromMount(INDI_MOUNT_NAME);
        connectedToIndiDriver = false;
    }
    return true;
}


bool Mount::getRADEC(double *RA, double *DEC) {

    double lst, secs, HA;
    int hours, mins;
    FILE *fptr;
    char buffer[4100];
    char response[200];

    if (MOUNT_DIRECT_CONNECT) {

        // Check if socket open

        if (! connectedToTSXServer) {
            mainWindow->StatusPrint("*** Warning - Can't get mount position, not connected (getRADEC)");
            return false;
        }

        // Open script file to get mount RA & DEC

        fptr = fopen(TSXSCRIPT_GET_MOUNT_RADEC, "r");
        if (fptr == nullptr) {
            sprintf(buffer, "*** Warning - Can't open TSX Script: %s", TSXSCRIPT_GET_MOUNT_RADEC);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Read in the script

        int nBytes = 0;
        while ((! feof(fptr)) && (nBytes < 4095)) {
            char ch = fgetc(fptr);
            if (ch == -1) break;
            buffer[nBytes++] = ch;
        }
        buffer[nBytes] = 0;
        fclose(fptr);
        fptr = nullptr;
        if (nBytes >= 4095) {
            sprintf(buffer, "*** Warning - TSX Script too long: %s", TSXSCRIPT_GET_MOUNT_RADEC);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Send script to TSX server

        tsxSocket.write(buffer, nBytes);

        // Wait for response from TSX server

        tsxSocket.waitForReadyRead(10000);

        // Read result from server

        tsxSocket.read(response, sizeof(response));

        // Check for error or mount not connected to TSX

        if (strstr(response, "Error = 201") != nullptr) {
            return false;
        }

        // Decode RA & DEC from response

        int nItems = sscanf(response, "%lf | %lf", RA, DEC);
        if (nItems != 2) {
            sprintf(buffer, "*** Warning - Bad response from TSX Server: %s (getRADEC)", response);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Compute HA so can see if OTA is on west or east side

        mainWindow->GetLSTLabel(buffer, sizeof(buffer));
        sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &lst);
        HA = lst - *RA;
        OTAWest = (HA < 0.5);
        return true;

    } else {      // Use Indi driver

        if (! indiClient->getMountPosition(INDI_MOUNT_NAME, RA, DEC, &OTAWest)) {
            sprintf(buffer, "*** Warning - Can't get mount %s position", INDI_MOUNT_NAME);
            mainWindow->StatusPrint(buffer);
            return false;
        }
        return true;
    }
    return false;
}


bool Mount::Bump(double raBumpArcsec, double decBumpArcsec) {

    if (raBumpArcsec < 0) return false;
    if (decBumpArcsec < 0) return false;
    return false;
}


bool Mount::SlewTo(double RA, double DEC) {

    char Message[400], buffer[4100], *cptr, response[200];
    FILE *fptr;

    if (MOUNT_DIRECT_CONNECT) {

        // Check if socket open

        if (! connectedToTSXServer) {
            mainWindow->StatusPrint("*** Warning - Can't slew to coordinates. Not connected (SlewTo)");
            return false;
        }

        // Check for valid values of RA & DEC

        if ((RA < 0.0) || (RA >= 24.0)) {
            sprintf(Message, "*** Warning - Bad RA: %lf (Mount::SlewTo)", RA);
            mainWindow->StatusPrint(Message);
            return false;
        }
        if ((DEC < -90.0) || (DEC > 90.0)) {
            sprintf(Message, "*** Warning - Bad DEC: %lf (Mount::SlewTo)", DEC);
            mainWindow->StatusPrint(Message);
            return false;
        }

        // Open script file to move mount to  RA & DEC

        fptr = fopen(TSXSCRIPT_SLEWTO_MOUNT, "r");
        if (fptr == nullptr) {
            sprintf(buffer, "*** Warning - Can't open TSX Script: %s", TSXSCRIPT_SLEWTO_MOUNT);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Read in the script

        int nBytes = 0;
        while ((! feof(fptr)) && (nBytes < 4095)) {
            char ch = fgetc(fptr);
            if (ch == -1) break;
            //        if (ch != '\r')
            buffer[nBytes++] = ch;
        }
        buffer[nBytes] = 0;
        fclose(fptr);
        fptr = nullptr;
        if (nBytes >= 4095) {
            sprintf(buffer, "*** Warning - TSX Script too long: %s", TSXSCRIPT_GET_MOUNT_RADEC);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Insert into the script the target RA & DEC

        cptr = strstr(buffer, "TargetRA = ");
        cptr += 12;  // Skip over TargetRA = "
        sprintf(cptr, "%10.7lf", RA);
        *(cptr+10) = ' ';
        cptr = strstr(buffer, "TargetDec = ");
        cptr += 13; // Skip over TargetDec = "
        sprintf(cptr, "%10.7lf", DEC);
        *(cptr+10) = ' ';

        // Send script to TSX server

        sprintf(Message, "*** Info - Scope should be slewing to: RA = %10.7lf, DEC = %10.7lf", RA, DEC);
        mainWindow->StatusPrint(Message);
        DoMainEvents();
        tsxSocket.write(buffer, nBytes);

        // Wait for response from TSX server

        tsxSocket.waitForReadyRead(10000);

        // Read result from server

        tsxSocket.read(response, sizeof(response));

        // Check for error or mount not connected to TSX

        if (strstr(response, "OK") == nullptr) {
            sprintf(Message, "*** Warning - Got non OK response from TSXServer: %s", response);
            mainWindow->StatusPrint(Message);
            return false;
        }
        sprintf(Message, "*** Info - Scope should be at: RA = %10.7lf, DEC = %10.7lf", RA, DEC);
        mainWindow->StatusPrint(Message);

        return true;

    } else {
        if (! indiClient->slewMountToCoords(INDI_MOUNT_NAME, RA, DEC, true)) {
            sprintf(Message, "*** Warning - Couldn't move mount: %s to (%lf,%lf)", INDI_MOUNT_NAME, RA, DEC);
            mainWindow->StatusPrint(Message);
            return false;
        }
        sprintf(Message, "*** Info - Mount should be at (%lf,%lf)", RA, DEC);
        mainWindow->StatusPrint(Message);
        return true;
    }

    return false;
}


bool Mount::FindHome() {

    return false;
}


bool Mount::Park() {

    FILE *fptr;
    char buffer[4100];
    char response[200];

    if (MOUNT_DIRECT_CONNECT) {
        // Check if socket open

        if (! connectedToTSXServer) {
            mainWindow->StatusPrint("*** Warning - Can't park mount, not connected (Park)");
            return false;
        }

        // Open script file to park mount

        fptr = fopen(TSXSCRIPT_PARK_MOUNT, "r");
        if (fptr == nullptr) {
            sprintf(buffer, "*** Warning - Can't open TSX Script: %s", TSXSCRIPT_PARK_MOUNT);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Read in the script

        int nBytes = 0;
        while ((! feof(fptr)) && (nBytes < 4095)) {
            char ch = fgetc(fptr);
            if (ch == -1) break;
            //        if (ch != '\r')
            buffer[nBytes++] = ch;
        }
        buffer[nBytes] = 0;
        fclose(fptr);
        fptr = nullptr;
        if (nBytes >= 4095) {
            sprintf(buffer, "*** Warning - TSX Script too long: %s", TSXSCRIPT_PARK_MOUNT);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Send script to TSX server

        tsxSocket.write(buffer, nBytes);

        // Wait for response from TSX server

        tsxSocket.waitForReadyRead(30000);

        // Read result from server

        tsxSocket.read(response, sizeof(response));

        // Check for error or mount not connected to TSX

        if (strstr(response, "Error = 201") != nullptr) {
            sprintf(buffer, "*** Warning - Mount park was not sucessful: %s (park)", response);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Check if park was successful

        if (strstr(response, "OK") == nullptr) {
            sprintf(buffer, "*** Warning - Mount park was not sucessful: %s (park)", response);
            mainWindow->StatusPrint(buffer);
            return false;
        }
    } else {
        if (! indiClient->parkMount(INDI_MOUNT_NAME)) {
            sprintf(buffer, "*** Warning - Can't park mount: %s", INDI_MOUNT_NAME);
            mainWindow->StatusPrint(buffer);
        }
    }

    return true;
}


bool Mount::UnPark() {

    return false;
}


void Mount::gotConnected() {

    connectedToTSXServer = true;
}


void Mount::displayError() {

}


bool Mount::IsConnected() {

    if (MOUNT_DIRECT_CONNECT) {
        return connectedToTSXServer;
    } else {
        return indiClient->isMountConnected(INDI_MOUNT_NAME);
    }
}

bool Mount::IsMountSlewing() {

    char buffer[4100], response[200];
    FILE *fptr;

    if (MOUNT_DIRECT_CONNECT) {

        // Check if socket open

        if (! connectedToTSXServer) {
            mainWindow->StatusPrint("*** Warning - Can't slew to coordinates. Not connected (IsMountSlewing)");
            return false;
        }

        // Open script file to move mount to  RA & DEC

        fptr = fopen(TSXSCRIPT_IS_MOUNT_SLEWING, "r");
        if (fptr == nullptr) {
            sprintf(buffer, "*** Warning - Can't open TSX Script: %s", TSXSCRIPT_IS_MOUNT_SLEWING);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Read in the script

        int nBytes = 0;
        while ((! feof(fptr)) && (nBytes < 4095)) {
            char ch = fgetc(fptr);
            if (ch == -1) break;
            //        if (ch != '\r')
            buffer[nBytes++] = ch;
        }
        buffer[nBytes] = 0;
        fclose(fptr);
        fptr = nullptr;
        if (nBytes >= 4095) {
            sprintf(buffer, "*** Warning - TSX Script too long: %s", TSXSCRIPT_IS_MOUNT_SLEWING);
            mainWindow->StatusPrint(buffer);
            return false;
        }

        // Send script to TSX server

        tsxSocket.write(buffer, nBytes);

        // Wait for response from TSX server

        tsxSocket.waitForReadyRead(10000);

        // Read result from server

        tsxSocket.read(response, sizeof(response));

        // Check for error or mount not connected to TSX

        if (strstr(response, "Not Slewing") != nullptr) {
            return false;
        } else if (strstr(response, "Slewing")) {
            return true;
        } else if (strstr(response, "Not Connected")) {
            return false;
        }
    }
    return false;
}

bool Mount::IsOTAWest() {

    if (! MOUNT_DIRECT_CONNECT) {

    }

    return OTAWest;
}
