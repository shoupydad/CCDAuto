#include <libindi/baseclient.h>
#include <libindi/basedevice.h>
#include <stdio.h>
#include <string.h>
#include "indiclient.h"
#include "defines.h"
#include "mainwindow.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

IndiClient::IndiClient() {

    focuserDevice = nullptr;
    domeDevice = nullptr;
    mountDevice = nullptr;
    focuserConnected = false;
    domeConnected = false;
    mountConnected = false;
}


void IndiClient::newDevice(INDI::BaseDevice dp) {

    char Message[160];

    if (!strcmp(dp.getDeviceName(), INDI_FOCUSER_NAME)) {
       sprintf(Message, "*** Info - Receiving %s Device...", dp.getDeviceName());
        mainWindow->StatusPrint(Message);
        focuserDevice = new INDI::BaseDevice(dp);
    }
    if (!strcmp(dp.getDeviceName(), INDI_DOME_NAME)) {
        sprintf(Message, "*** Info - Receiving %s Device...", dp.getDeviceName());
        mainWindow->StatusPrint(Message);
        domeDevice = new INDI::BaseDevice(dp);
    }
    if (!strcmp(dp.getDeviceName(), INDI_MOUNT_NAME)) {
        sprintf(Message, "*** Info - Receiving %s Device...", dp.getDeviceName());
        mainWindow->StatusPrint(Message);
       mountDevice = new INDI::BaseDevice(dp);
    }
}


void IndiClient::newProperty(INDI::Property property) {

    char Message[160];

    if (! strcmp(property.getDeviceName(), INDI_FOCUSER_NAME)) {
        if (! strcmp(property.getName(), "CONNECTION")) {
            connectDevice(INDI_FOCUSER_NAME);
            sprintf(Message, "*** Info - Connected to %s Device...", property.getDeviceName());
            mainWindow->StatusPrint(Message);
//            focuserConnected = true;
            return;
        } else {
//            sprintf(Message, "*** Info - New focuser property %s for %s is not known...", property.getName(), INDI_FOCUSER_NAME);
//            mainWindow->StatusPrint(Message);
        }
    }
    if (! strcmp(property.getDeviceName(), INDI_DOME_NAME)) {
        if (! strcmp(property.getName(), "CONNECTION")) {
            connectDevice(INDI_DOME_NAME);
            sprintf(Message, "*** Info - Connected to %s Device...", property.getDeviceName());
            mainWindow->StatusPrint(Message);
//            domeConnected = true;
            return;
        }
    }

    if (! strcmp(property.getDeviceName(), INDI_MOUNT_NAME)) {
        if (! strcmp(property.getName(), "CONNECTION")) {
            connectDevice(INDI_MOUNT_NAME);
            sprintf(Message, "*** Info - Connected to %s Device...", property.getDeviceName());
            mainWindow->StatusPrint(Message);
//            mountConnected = true;
            return;
        } else {
//            sprintf(Message, "*** Info - New mount property %s for %s is not known...", property.getName(), INDI_MOUNT_NAME);
//            mainWindow->StatusPrint(Message);
        }
    }
}


void IndiClient::newNumber(INumberVectorProperty *nvp) {

    char Message[300], text[80];

    // Check for Dome values

    if (! strcmp(nvp->device,INDI_DOME_NAME)) {
        if (!strcmp(nvp->name, "ABS_DOME_POSITION")) {
            mainWindow->Observatory.DomeCurrentAzimuth = nvp->np[0].value;
            sprintf(text, "%i", int(mainWindow->Observatory.DomeCurrentAzimuth));
            mainWindow->SetDomeAzimuthLabel(text);
            mainWindow->Observatory.DomeHome =
               (abs(mainWindow->Observatory.DomeCurrentAzimuth-mainWindow->Observatory.DomeHomeAzimuth) < 2.0);
        } else if (!strcmp(nvp->name, "DOME_PARAMS")) {
            mainWindow->Observatory.DomeHomeAzimuth = nvp->np[0].value;
            mainWindow->Observatory.DomeParkAzimuth = nvp->np[1].value;
            mainWindow->Observatory.AutoSyncThreshold = nvp->np[2].value;
        } else {
            sprintf(Message, "*** Info - Dome new number name: %s", nvp->name);
            mainWindow->StatusPrint(Message);
        }
    }

    // Check for focuser values

    if (! strcmp(nvp->device,INDI_FOCUSER_NAME)) {
        if (! strcmp(nvp->name,"ABS_FOCUS_POSITION")) {
            mainWindow->FocuserSettings.currentPosition = int(nvp->np[0].value);
            sprintf(Message, "%i", mainWindow->FocuserSettings.currentPosition);
            mainWindow->SetFocusPosLabel(Message);
            focuser.currentPosition = int(nvp->np[0].value);
        } else {
//            sprintf(Message, "*** Info - focuser new number name: %s", nvp->name);
//            mainWindow->StatusPrint(Message);
        }
    }

    // Check for mount values

    if (! strcmp(nvp->device,INDI_MOUNT_NAME)) {
        if (! strcmp(nvp->name,"EQUATORIAL_COORD")) {
            mainWindow->FocuserSettings.currentPosition = int(nvp->np[0].value);
            sprintf(Message, "%i", mainWindow->FocuserSettings.currentPosition);
            mainWindow->SetFocusPosLabel(Message);
//            double scopeRAH = int(nvp->np[0].value);
//            double scopeDECD = int(nvp->np[1].value);
        } else {
//            sprintf(Message, "*** Info - mount new number name: %s", nvp->name);
//            mainWindow->StatusPrint(Message);
        }
    }
}


void IndiClient::newMessage(INDI::BaseDevice dp, int messageID) {

    INDI_UNUSED(dp);
    INDI_UNUSED(messageID);
}

void IndiClient::newSwitch(ISwitchVectorProperty *svp) {

    if (strcmp(INDI_FOCUSER_NAME,svp->device) == 0) {
        if (strcmp("FOCUS_MOTION", svp->name) == 0) {
            if (svp->sp[0].s == ISState::ISS_ON) {
                focuser.moving = true;
            } else {
                focuser.moving = false;
            }
        }
    }

    if (strcmp(INDI_DOME_NAME,svp->device) == 0) {
        if (strcmp("DOME_SHUTTER", svp->name) == 0) {
            if (svp->sp[0].s == ISState::ISS_ON)
                mainWindow->Observatory.ShutterPercentOpen = 100;
            else
                mainWindow->Observatory.ShutterPercentOpen = 0;
        }
    }
}

bool IndiClient::ConnectToDome(const char *domeName) {

    char Message[300];

    if (domeConnected) return true;

    if (domeDevice != nullptr) {
        connectDevice(domeName);
        domeConnected = true;
        return true;
    }

    sprintf(Message, "*** Warning - Haven't received info from dome driver: %s. Is indi driver started?", domeName);
    mainWindow->StatusPrint(Message);
    return false;
}


bool IndiClient::DisconnectFromDome(const char *domeName) {

    disconnectDevice(domeName);
    domeConnected = false;
    return true;
}


bool IndiClient::isDomeConnected(const char *domeName) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (isDomeConnected)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    return domeConnected;
}


bool IndiClient::isDomeSlaved(const char *domeName) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (isDomeSlaved)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto domeAutoSync = domeDevice->getSwitch("DOME_AUTOSYNC");
    if (domeAutoSync.isValid()) { // or: if (domeAutoSync)
        mainWindow->Observatory.DomeLinked = (domeAutoSync[0].getState() == ISS_ON);
    }

    return mainWindow->Observatory.DomeLinked;
}


bool IndiClient::getDomeStatus(const char *domeName, OBSERVATORY *observatory) {

    char Message[160];

    if (domeDevice == nullptr) return false;
    if (! domeConnected) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (isDomeSlaved)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Get all dome parameters

    std::vector<INDI::Property *> *propertyList = nullptr;
    propertyList = domeDevice->getProperties();
    if (propertyList == nullptr) {
        sprintf(Message, "*** Warning - Can't get property list for %s driver. (getDomeStatus)",
                domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    for (unsigned int i=0; i<propertyList->size(); i++) {
        if (strcmp("ABS_DOME_POSITION", propertyList->at(i)->getName()) == 0) {
            observatory->DomeCurrentAzimuth = propertyList->at(i)->getNumber()->np[0].value;
        }
        if (strcmp("DOME_PARAMS", propertyList->at(i)->getName()) == 0) {
            observatory->DomeHomeAzimuth = propertyList->at(i)->getNumber()->np[0].value;
        }
        if (strcmp("DOME_AUTOSYNC", propertyList->at(i)->getName()) == 0) {
            observatory->DomeLinked = (propertyList->at(i)->getSwitch()->sp[0].s == ISState::ISS_ON);
        }
        if (strcmp("DOME_SHUTTER", propertyList->at(i)->getName()) == 0) {
            if (propertyList->at(i)->getSwitch()->sp[0].s == ISState::ISS_ON)
                observatory->ShutterPercentOpen = 100;
            else
                observatory->ShutterPercentOpen = 0;
        }
        if (strcmp("DOME_PARK", propertyList->at(i)->getName()) == 0) {
            if (propertyList->at(i)->getSwitch()->sp[0].s == ISState::ISS_ON)
                observatory->Parked = true;
            else
                observatory->Parked = false;
        }

        sprintf(Message, "*** Info - Dome property: %s", propertyList->at(i)->getName());
//        mainWindow->StatusPrint(Message);
    }

    return true;
}


bool IndiClient::isDomeHome(const char *domeName) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (isDomeHome)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    double domeAzimuth = domeDevice->getNumber("ABS_DOME_POSITION").getNumber()->np->value;
    return (abs(domeAzimuth-mainWindow->Observatory.DomeHomeAzimuth) < 2);
}


bool IndiClient::StopDome(const char *domeName) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (isDomeHome)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Retrieve the standard DOME_ABORT_MOTION switch property

//    INDI::PropertySwitch abortSP = domeDevice->getSwitch("DOME_ABORT_MOTION");
    auto abortSP = domeDevice->getSwitch("DOME_ABORT_MOTION");
    if (!abortSP) {
        return false;
    }

    // Find the "ABORT" switch element and set it to ISS_ON

    auto abortElement = abortSP.findWidgetByName("ABORT");
    if (!abortElement) {
        return false;
    }

    abortSP.reset();
    abortElement->setState(ISS_ON);

    // Send the updated switch property to the INDI server

    sendNewSwitch(abortSP);

    return true;
}


bool IndiClient::sendDomeHome(const char *domeName) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure dome is unparked

    if (mainWindow->Observatory.Parked) {
        sprintf(Message, "*** Warning - Can't send dome home. Unpark it first. (sendDomeHome)");
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (sendDomeHome)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

//    INumberVectorProperty *number = nullptr;
    auto number = domeDevice->getNumber("ABS_DOME_POSITION");
    if (!number.isValid()) {
        sprintf(Message, "*** Warning - Can't get ABS_DOME_POSITION number for device %s. (sendDomeHome)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto domeAz = number.findWidgetByName("ABSOLUTE_DOME_POSITION");
    domeAz->setValue(mainWindow->Observatory.DomeHomeAzimuth);
    sendNewNumber(number);
    return true;
}


bool IndiClient::openDomeShutter(const char *domeName) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure dome is unparked

    if (mainWindow->Observatory.Parked) {
        sprintf(Message, "*** Warning - Can't send dome home. Unpark it first. (sendDomeHome)");
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (openDomeShutter)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto shutterSwitch = domeDevice->getSwitch("DOME_SHUTTER");
    if (! shutterSwitch.isValid()) {
        sprintf(Message, "*** Warning - Can't get DOME_SHUTTER switch for device %s. (openDomeShutter)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto openShutter = shutterSwitch.findWidgetByName("SHUTTER_OPEN");
    shutterSwitch.reset();
    openShutter->setState(ISState::ISS_ON);
    sendNewSwitch(shutterSwitch);
    return true;

}


bool IndiClient::closeDomeShutter(const char *domeName) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure dome is unparked

    if (mainWindow->Observatory.Parked) {
        sprintf(Message, "*** Warning - Can't send dome home. Unpark it first. (sendDomeHome)");
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (closeDomeShutter)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto shutterSwitch = domeDevice->getSwitch("DOME_SHUTTER");
    if (! shutterSwitch.isValid()) {
        sprintf(Message, "*** Warning - Can't get DOME_SHUTTER switch for device %s. (closeDomeShutter)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto closeShutter = shutterSwitch.findWidgetByName("SHUTTER_CLOSE");
    shutterSwitch.reset();
    closeShutter->setState(ISS_ON);
    sendNewSwitch(shutterSwitch);
    return true;

}

bool IndiClient::SlaveDomeToScope(const char *domeName, bool slave) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure dome is unparked

    if (mainWindow->Observatory.Parked) {
        sprintf(Message, "*** Warning - Can't send dome home. Unpark it first. (sendDomeHome)");
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (closeDomeShutter)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto domeAutoSync = domeDevice->getSwitch("DOME_AUTOSYNC");
    if (! domeAutoSync.isValid()) {
        sprintf(Message, "*** Warning - Can't get DOME_AUTOSYNC switch for device %s. (SlaveDomeToScope)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    domeAutoSync.reset();
    if (slave) {
        auto autoSync = domeAutoSync.findWidgetByName("DOME_AUTOSYNC_ENABLE");
        autoSync->setState(ISState::ISS_ON);
        mainWindow->Observatory.DomeLinked = true;
    } else {
        auto autoSync = domeAutoSync.findWidgetByName("DOME_AUTOSYNC_DISABLE");
        autoSync->setState(ISState::ISS_ON);
        mainWindow->Observatory.DomeLinked = false;
    }
    sendNewSwitch(domeAutoSync);
    return true;
}


bool IndiClient::MoveDomeAbsolute(const char *domeName, int azimuth) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure dome is unparked

    if (mainWindow->Observatory.Parked) {
        sprintf(Message, "*** Warning - Can't send dome home. Unpark it first. (sendDomeHome)");
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (closeDomeShutter)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto domePositionNumber = domeDevice->getNumber("ABS_DOME_POSITION");
    if (!domePositionNumber.isValid()) {
        sprintf(Message, "*** Warning - Can't get ABS_DOME_POSITION number for device %s. (MoveDomeAbsolute)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto domeAz = domePositionNumber.findWidgetByName("DOME_ABSOLUTE_POSITION");
    domeAz->setValue(azimuth);
    sendNewNumber(domePositionNumber);
    return true;
}


bool IndiClient::ConnectToFocuser(const char *focuserName) {

    char Message[300];

    if (focuserConnected) {
        sprintf(Message, "*** Info - Already connected to focuser: %s", focuserName);
        mainWindow->StatusPrint(Message);
        return true;
    }

    if (focuserDevice != nullptr) {
        connectDevice(focuserName);
        focuserConnected = true;
        return true;
    }

    sprintf(Message, "*** Warning - Haven't received info from focuser driver: %s. Is indi driver started?", focuserName);
    mainWindow->StatusPrint(Message);
    return false;
}


bool IndiClient::DisconnectFromFocuser(const char *focuserName) {

    if (focuserConnected) {
        disconnectDevice(focuserName);
        focuserConnected = false;
        return true;
    } else {
        return false;
    }
}


bool IndiClient::isFocuserConnected(const char *focuserName) {

    char Message[160];

    if (focuserDevice == nullptr) return false;

    // Make sure talking to correct focuser

    if (strcmp(focuserName,focuserDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Focuser name %s does not match focuserDevice name %s (isFocuserConnected)",
                focuserName, focuserDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    return focuserConnected;
}


bool IndiClient::getFocuserPosition(const char *focuserName, int *position) {

    char Message[160];

    if (focuserDevice == nullptr) return false;

    // Make sure talking to correct focuser

    if (strcmp(focuserName,focuserDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Focuser name %s does not match focuserDevice name %s (getFocuserPosition)",
                focuserName, focuserDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Get all focuser properties

    std::vector<INDI::Property *> *propertyList = nullptr;
    propertyList = focuserDevice->getProperties();
    if (propertyList == nullptr) {
        sprintf(Message, "*** Warning - Can't get property list for %s driver. (getFocuserPosition)",
                focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    for (unsigned int i=0; i<propertyList->size(); i++) {
        if (strcmp("ABS_FOCUS_POSITION", propertyList->at(i)->getName()) == 0) {
            mainWindow->FocuserSettings.currentPosition = int(propertyList->at(i)->getNumber()->np[0].value);
            *position = mainWindow->FocuserSettings.currentPosition;
            return true;
        }
//        sprintf(Message, "*** Info - Focuser property: %s", propertyList->at(i)->getName());
//        mainWindow->StatusPrint(Message);
    }

    return false;
}


bool IndiClient::moveFocuserRelative(const char *focuserName, int steps) {

    char Message[160];
    int curPos;

    if (focuserDevice == nullptr) return false;

    // Make sure talking to correct focuser

    if (strcmp(focuserName,focuserDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Focuser name %s does not match focuserDevice name %s (moveFocuserRelative)",
                focuserName, focuserDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! getFocuserPosition(focuserName, &curPos)) {
        sprintf(Message, "*** Warning - Can't get current focuser position (moveFocuserRelative).");
        mainWindow->StatusPrint(Message);
        return false;
    }

    int newPos = curPos + steps;
    auto focusPositionNum = focuserDevice->getNumber("ABS_FOCUS_POSITION");
    if (! focusPositionNum.isValid()) {
        sprintf(Message, "*** Warning - Can't get ABS_FOCUSER_POSITION number for device %s. "
                "(moveFocuserRelative)", focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto number = focusPositionNum.findWidgetByName("FOCUS_ABSOLUTE_POSITION");
    number->setValue(newPos);
    sendNewNumber(focusPositionNum);

    return true;
}


bool IndiClient::moveFocuserAbsolute(const char *focuserName, int position) {

    char Message[160];
    int curPos=0, numSteps;

    if (focuserDevice == nullptr) return false;

    // Make sure talking to correct focuser

    if (strcmp(focuserName,focuserDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Focuser name %s does not match focuserDevice name %s (moveFocuserAbsolute)",
                focuserName, focuserDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto focuserPositionNum = focuserDevice->getNumber("ABS_FOCUS_POSITION");
    if (! focuserPositionNum.isValid()) {
        sprintf(Message, "*** Warning - Can't get ABS_FOCUSER_POSITION number for device %s. "
                "(moveFocuserAbsolute)", focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! getFocuserPosition(focuserName, &curPos)) {
        sprintf(Message, "*** Warning - Can't get current focuser position (moveFocuserAbsolute).");
        mainWindow->StatusPrint(Message);
        return false;
    }

    numSteps = abs(position - curPos);
    int waitTime = numSteps/100000 * 7.0 * 1.0e6;  // time for move in microseconds

    auto number = focuserPositionNum.findWidgetByName("FOCUS_ABSOLUTE_POSITION");
    number->setValue(position);
    sendNewNumber(focuserPositionNum);

    // Wait for move to complete

    usleep(waitTime);
    mainWindow->StatusPrint("*** DEBUG - Focuser is done moving...");

    return true;
}


bool IndiClient::getFocuserTemperature(const char *focuserName, double *temp) {

    char Message[160];

    *temp = -999;

    if (focuserDevice == nullptr) return false;

    // Make sure talking to correct focuser

    if (strcmp(focuserName,focuserDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Focuser name %s does not match focuserDevice name %s (moveFocuserAbsolute)",
                focuserName, focuserDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto focusTempNum = focuserDevice->getNumber("FOCUS_TEMPERATURE");
    if (! focusTempNum.isValid()) {
        sprintf(Message, "*** Warning - Can't get FOCUS_TEMPERATURE number for device %s.", focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto number = focusTempNum.findWidgetByName("TEMPERATURE");
    *temp = number->getValue();
    return true;
}


bool IndiClient::isFocuserMoving(const char *focuserName) {

    char Message[300];

    return false;

    if (focuserDevice == nullptr) return false;

    if (strcmp(focuserDevice->getDeviceName(), focuserName)) {
        sprintf(Message, "*** Warning - %s does not match focuserDevice name of %s", focuserName, focuserDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! focuserDevice->isConnected()) {
        sprintf(Message, "*** Warning - NOT Connected to device %s. Can't check if moving", focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto focusMotionSP = focuserDevice->getSwitch("FOCUS_MOTION");
    if (! focusMotionSP.isValid()) {
        sprintf(Message, "*** Warning - Can't get FOCUS_MOTION switch for device %s", focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }

//    int s0, s1;
//    s0 = property->sp[0].s;
//    s1 = property->sp[1].s;

    bool answer;
    auto focusInward = focusMotionSP.findWidgetByName("FOCUS_INWARD");
    auto focusOutward = focusMotionSP.findWidgetByName("FOCUS_OUTWARD");
    if ((focusInward->getState() == ISState::ISS_ON) ||
        (focusOutward->getState() == ISState::ISS_ON)) {
        answer = true;
    } else {
        answer = false;
    }

    return answer;
}


bool IndiClient::syncFocuser(const char *focuserName, int position) {

    Q_UNUSED(focuserName);
    Q_UNUSED(position);

    mainWindow->StatusPrint("*** Warning - Focuser sync function not implemented yet...");
    return false;
}


bool IndiClient::getMountPosition(const char *mountName, double *RA, double *DEC, bool *OTAWest) {

    char Message[300];

    if (mountDevice == nullptr) return false;

    auto mountPosNum = mountDevice->getNumber("EQUATORIAL_EOD_COORD");
    if (! mountPosNum.isValid()) {
        sprintf(Message, "*** Warning - Error getting EQUATORIAL_EOD_COORD property from mount %s", mountName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    auto raNum = mountPosNum.findWidgetByName("RA");
    auto decNum = mountPosNum.findWidgetByName("DEC");

    *RA = raNum->getValue();
    *DEC = decNum->getValue();
    *OTAWest = false;  // Need to fix this!
    return true;

/*    ISwitchVectorProperty *swProperty = nullptr;
    swProperty = mountDevice->getSwitch("SIM_PIER_SIDE");
    if (swProperty == nullptr) {
        sprintf(Message, "*** Warning - Can't get SIM_PIER_SIDE switch for mount %s", mountName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    *OTAWest = (swProperty->sp[1].s == ISState::ISS_ON);
*/
    return true;
}


bool IndiClient::isMountConnected(const char *mountName) {

    if (mountDevice == nullptr) return false;

    if (strcmp(mountDevice->getDeviceName(), mountName) != 0)
        return false;

    return mountDevice->isConnected();
}


bool IndiClient::linkToMount(const char *mountName) {

    char Message[300];

    if (mountConnected) {
        sprintf(Message, "*** Info - Mount %s, already linked.", mountName);
        return true;
    }

    if (mountDevice == nullptr) {
        sprintf(Message, "*** Warning - Haven't received any info from device %s, can't link", mountName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (strcmp(mountDevice->getDeviceName(), mountName) != 0) {
        sprintf(Message, "*** Warning - %s does not match mountDevice name of %s", mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (mountDevice->isConnected()) return true;

    connectDevice(mountName);
    return true;
}


bool IndiClient::unlinkFromMount(const char *mountName) {

    char Message[300];

    if (mountDevice == nullptr) return false;

    if (strcmp(mountDevice->getDeviceName(), mountName) != 0) {
        sprintf(Message, "*** Warning - %s does not match mountDevice name of %s", mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! mountDevice->isConnected()) {
        sprintf(Message, "*** Info - Mount not connected, so can't unlink %s", mountName);
        mainWindow->StatusPrint(Message);
        return true;
    }

    disconnectDevice(mountName);
    return true;
}


bool IndiClient::initMount(const char *mountName) {

    Q_UNUSED(mountName);

    return false;
}


bool IndiClient::parkMount(const char *mountName) {

    char Message[300];

    if (mountDevice == nullptr) return false;

    if (! strcmp(mountDevice->getDeviceName(), mountName)) {
        sprintf(Message, "*** Warning - %s does not match mountDevice name of %s", mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! mountDevice->isConnected()) {
        sprintf(Message, "*** Warning - NOT Connected to device %s. Can't park mount", mountName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto parkScopeSP = mountDevice->getSwitch("TELESCOPE_PARK");
    if (! parkScopeSP.isValid()) {
        sprintf(Message, "*** Warning - Can't get TELESCOPE_PARK switch for device %s", mountName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto park = parkScopeSP.findWidgetByName("PARK");
    parkScopeSP.reset();
    park->setState(ISState::ISS_ON);
    sendNewSwitch(parkScopeSP);

    return true;
}


bool IndiClient::slewMountToCoords(const char *mountName, double RA, double DEC, bool J2000) {

    char Message[300];

    Q_UNUSED(J2000);

    auto slewMountSP = mountDevice->getSwitch("ON_COORD_SET");
    if (slewMountSP.isValid()) {
        sprintf(Message, "*** Warning - Can't get ON_COORD_SET switch for device %s", mountName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto slewStop = slewMountSP.findWidgetByName("SLEW");
    auto slewTrack = slewMountSP.findWidgetByName("TRACK");
    auto slewSync = slewMountSP.findWidgetByName("SYNC");
    slewMountSP.reset();
    slewStop->setState(ISState::ISS_OFF);
    slewTrack->setState(ISState::ISS_ON);
    slewSync->setState(ISState::ISS_OFF);
    sendNewSwitch(slewMountSP);

    auto EODCoordNum = mountDevice->getNumber("EQUATORIAL_EOD_COORD");
    if (EODCoordNum.isValid()) {
        sprintf(Message, "*** Warning - Error getting EQUATORIAL_EOD_COORD property from mount %s", mountName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto raNum = EODCoordNum.findWidgetByName("RA");
    auto decNum = EODCoordNum.findWidgetByName("DEC");
    raNum->setValue(RA);
    decNum->setValue(DEC);
    sendNewNumber(EODCoordNum);

    return true;
}


bool IndiClient::jogMount(const char *mountName, int dir, int jogRateNum, bool On) {

    Q_UNUSED(mountName);
    Q_UNUSED(dir);
    Q_UNUSED(jogRateNum);
    Q_UNUSED(On);

    return false;
}


bool IndiClient::bumpMountArcmin(const char *mountName, double delRA, double delDEC) {

    Q_UNUSED(mountName);
    Q_UNUSED(delRA);
    Q_UNUSED(delDEC);

    return false;
}


bool IndiClient::isMountParked(const char *mountName) {

    Q_UNUSED(mountName);
    return false;
}


bool IndiClient::ParkUnParkDome(const char *domeName, bool Park) {

    char Message[300];

    if (domeDevice == nullptr) return false;

    // Check that we are talking to correct dome

    if (strcmp(domeDevice->getDeviceName(), domeName)) {
        sprintf(Message, "*** Warning - %s does not match domeDevice name of %s", domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (! domeDevice->isConnected()) {
        sprintf(Message, "*** Warning - NOT Connected to device %s. Can't park/unpark dome", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto domeParkSP = domeDevice->getSwitch("DOME_PARK");
    if (! domeParkSP.isValid()) {
        sprintf(Message, "*** Warning - Can't get DOME_PARK switch for device %s", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    auto parkSP = domeParkSP.findWidgetByName("PARK");
    auto unparkSP = domeParkSP.findWidgetByName("UNPARK");
    domeParkSP.reset();
    if (Park) {
        parkSP->setState(ISState::ISS_ON);
        unparkSP->setState(ISState::ISS_OFF);
    } else {
        parkSP->setState(ISState::ISS_OFF);
        unparkSP->setState(ISState::ISS_ON);
    }

    sendNewSwitch(domeParkSP);
    return true;
}
