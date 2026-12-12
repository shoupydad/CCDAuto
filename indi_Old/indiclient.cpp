#include <libindi/baseclient.h>
#include <libindi/basedevice.h>
#include <stdio.h>
#include <string.h>
#include "indiclient.h"
#include "defines.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "ddwcontroller.h"

extern MainWindow *mainWindow;

//#define INDI_SXCCD_NAME "SX CCD"
//#define INDI_FOCUSER_NAME "Sesto Senso"  // Esatto is handled by this driver


IndiClient::IndiClient() {

//    sxCCDDevice = nullptr;

//    mountDevice = nullptr;
//    filterDevice = nullptr;
    focuserDevice = nullptr;
//    domeDevice = nullptr;

//    sxCCDConnected = false;

//    domeConnected = false;
//    mountConnected = false;
    focuserConnected = false;
//    filterConnected = false;

}


void IndiClient::newDevice(INDI::BaseDevice *dp) {

    char Message[160];

//    if (!strcmp(dp->getDeviceName(), INDI_SXCCD_NAME)) {
//        sprintf(Message, "*** Info - Receiving %s Device...", dp->getDeviceName());
//        mainWindow->StatusPrint(Message);
//        sxCCDDevice = dp;
//    }

//    if (!strcmp(dp->getDeviceName(), INDI_MOUNT_NAME)) {
//        sprintf(Message, "*** Info - Receiving %s Device...", dp->getDeviceName());
//        mainWindow->StatusPrint(Message);
//        mountDevice = dp;
//    }
//    if (!strcmp(dp->getDeviceName(), INDI_FILTER_NAME)) {
//        sprintf(Message, "*** Info - Receiving %s Device...", dp->getDeviceName());
//        mainWindow->StatusPrint(Message);
//        filterDevice = dp;
//    }
    if (!strcmp(dp->getDeviceName(), INDI_FOCUSER_NAME)) {
       sprintf(Message, "*** Info - Receiving %s Device...", dp->getDeviceName());
        mainWindow->StatusPrint(Message);
        focuserDevice = dp;
    }
//    if (!strcmp(dp->getDeviceName(), INDI_DOME_NAME)) {
//        sprintf(Message, "*** Info - Receiving %s Device...", dp->getDeviceName());
//        mainWindow->StatusPrint(Message);
//        domeDevice = dp;
//    }

}


void IndiClient::newProperty(INDI::Property *property) {

    char Message[160];

    if (! strcmp(property->getDeviceName(), INDI_SXCCD_NAME) && !strcmp(property->getName(), "CONNECTION")) {
        connectDevice(INDI_SXCCD_NAME);
        sprintf(Message, "*** Info - Connected to %s Device...", property->getDeviceName());
        mainWindow->StatusPrint(Message);
        sxCCDConnected = true;
        return;
    }

//    if (! strcmp(property->getDeviceName(), INDI_MOUNT_NAME) && !strcmp(property->getName(), "CONNECTION")) {
//        connectDevice(INDI_MOUNT_NAME);
//        sprintf(Message, "*** Info - Connected to %s Device...", property->getDeviceName());
//        mainWindow->StatusPrint(Message);
//        mountConnected = true;
//        mainWindow->ScopeInfo.LinkOpen = true;
//        return;
//    }
//    if (! strcmp(property->getDeviceName(), INDI_FILTER_NAME) && !strcmp(property->getName(), "CONNECTION")) {
//        connectDevice(INDI_FILTER_NAME);
//        sprintf(Message, "*** Info - Connected to %s Device...", property->getDeviceName());
//        mainWindow->StatusPrint(Message);
//        filterConnected = true;
//        return;
//    }
//    if (! strcmp(property->getDeviceName(), INDI_FOCUSER_NAME) && !strcmp(property->getName(), "CONNECTION")) {
//        connectDevice(INDI_FOCUSER_NAME);
//        sprintf(Message, "*** Info - Connected to %s Device...", property->getDeviceName());
//        mainWindow->StatusPrint(Message);
//        focuserConnected = true;
//        return;
//    }
//    if (! strcmp(property->getDeviceName(), INDI_DOME_NAME)) {
//        if (! strcmp(property->getName(), "CONNECTION")) {
//            connectDevice(INDI_DOME_NAME);
//            sprintf(Message, "*** Info - Connected to %s Device...", property->getDeviceName());
//            mainWindow->StatusPrint(Message);
//            domeConnected = true;
//            return;
//        }
//        if (! strcmp(property->getName(), "Goto")) {
//            mainWindow->Observatory.DomeHome = (property->getSwitch()->sp[0].s == ISState::ISS_ON);
//        }
//    }

//    sprintf(Message, "*** Info - Got new property: %s, %s", property->getDeviceName(), property->getName());
//    mainWindow->StatusPrint(Message);

}


void IndiClient::newNumber(INumberVectorProperty *nvp) {

    char text[80], Message[300];
    int hours, mins, degs, arcmins;
    double secs, arcsecs;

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
        } else {
            sprintf(Message, "*** Info - Dome new number name: %s", nvp->name);
            mainWindow->StatusPrint(Message);
        }
    }

    // Check for Scope values

    if (! strcmp(nvp->device,INDI_MOUNT_NAME)) {
        if (! strcmp(nvp->name,"EQUATORIAL_EOD_COORD")) {
            mainWindow->ScopeInfo.RA = nvp->np[0].value;
            ConvertRAtoHMS(mainWindow->ScopeInfo.RA, &hours, &mins, &secs);
            sprintf(text, "%02i:%02i:%04.1lf", hours, mins, secs);
            mainWindow->SetRALabel(text);
            mainWindow->ScopeInfo.DEC = nvp->np[1].value;
            ConvertDECtoDMS(mainWindow->ScopeInfo.DEC, &degs, &arcmins, &arcsecs);
            sprintf(text, "%+02i:%02i:%02.0lf", degs, arcmins, arcsecs);
            mainWindow->SetDECLabel(text);
        }
    }

    // Check for focuser values

    if (! strcmp(nvp->device,INDI_FOCUSER_NAME)) {
        if (! strcmp(nvp->name,"ABS_FOCUS_POSITION")) {
            mainWindow->FocuserSettings.currentPosition = int(nvp->np[0].value);
            sprintf(text, "%i", mainWindow->FocuserSettings.currentPosition);
            mainWindow->SetFocusPosLabel(text);
        }
    }

}


void IndiClient::newMessage(INDI::BaseDevice *dp, int messageID) {

    INDI_UNUSED(dp);
    INDI_UNUSED(messageID);
}

void IndiClient::newSwitch(ISwitchVectorProperty *svp) {

    if (strcmp(INDI_DOME_NAME,svp->device) == 0) {
        if (strcmp("DOME_SHUTTER", svp->name) == 0) {
            if (svp->sp[0].s == ISState::ISS_ON)
                mainWindow->Observatory.ShutterPercentOpen = 100;
            else
                mainWindow->Observatory.ShutterPercentOpen = 0;
        }
    }
}


bool IndiClient::isMountConnected(const char *mountName) {

    char Message[160];

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (isMountConnected)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    return mountConnected;
}


bool IndiClient::linkToMount(const char *mountName) {

    char Message[160];

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (linkToMount)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }
    connectDevice(INDI_MOUNT_NAME);
    return true;
}


bool IndiClient::unlinkFromMount(const char *mountName) {

    char Message[160];

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (unlinkFromMount)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }
    disconnectDevice(INDI_MOUNT_NAME);

    return true;
}


bool IndiClient::initMount(const char *mountName) {

    char Message[160];

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (initMount)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Need to impliment intializing mount here

    return false;
}


bool IndiClient::parkMount(const char *mountName) {

    char Message[160];

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (parkMount)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }
    ISwitchVectorProperty *parkSwitch = nullptr;
    parkSwitch = mountDevice->getSwitch("TELESCOPE_PARK");
    if (parkSwitch == nullptr) {
        sprintf(Message, "*** Warning - Can't find mount TELESCOPE_PARK property. (parkMount)");
        mainWindow->StatusPrint(Message);
        return false;
    }
    parkSwitch->sp[0].s = ISState::ISS_ON;
    sendNewSwitch(parkSwitch);

    return true;
}


bool IndiClient::isMountParked(const char *mountName) {

    char Message[160];

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (parkMount)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    ISwitchVectorProperty *parkSwitch = nullptr;
    parkSwitch = mountDevice->getSwitch("TELESCOPE_PARK");
    if (parkSwitch->sp[0].s == ISState::ISS_ON)
        return true;
    else
        return false;

}


bool IndiClient::slewMountToCoords(const char *mountName, double RA, double DEC, bool J2000) {

    char Message[160];

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (slewMountToCoords)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }
    INumberVectorProperty *mountPosition = nullptr;
    if (J2000) {
        mountPosition = mountDevice->getNumber("EQUATORIAL_COORD");
        if (mountPosition == nullptr) {
            sprintf(Message, "*** Warning - Unable to find mount EQUATORIAL_COORD property. "
                    "(slewMountToCoords)\n");
            mainWindow->StatusPrint(Message);
            return false;
        }
    } else {
         mountPosition = mountDevice->getNumber("EQUATORIAL_EOD_COORD");
        if (mountPosition == nullptr) {
            sprintf(Message, "*** Warning - Unable to find mount EQUATORIAL_EOD_COORD property. "
                    "(slewMountToCoords)\n");
            mainWindow->StatusPrint(Message);
            return false;
        }
    }

    ISwitchVectorProperty *onCoordSet = nullptr;
    onCoordSet = mountDevice->getSwitch("ON_COORD_SET");
    if (onCoordSet == nullptr) {
        sprintf(Message, "*** Warning - Unable to find mount ON_COORD_SET property. (slewMountToCoords)\n");
        mainWindow->StatusPrint(Message);
        return false;
    }
    onCoordSet->sp[1].s = ISState::ISS_ON; // tell mount to slew & track when coords set
    sendNewSwitch(onCoordSet);
    mountPosition->np[0].value = RA;
    mountPosition->np[1].value = DEC;
    sendNewNumber(mountPosition);

    return true;
}


bool IndiClient::jogMount(const char *mountName, int dir, int jogRateNum, bool On) {

    char Message[160];

    // Make sure talking to correct mount

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (jogMount)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Check for valid direction (N,S,E,W)

    if ((dir < 1) || (dir > 4)) {
        sprintf(Message, "*** Warning - invalid direction %d. (jogMount)", dir);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Turn on requested jog rate (and others off)

    ISwitchVectorProperty *jogRateSwitch = nullptr;
    jogRateSwitch = mountDevice->getSwitch("TELESCOPE_SLEW_RATE");
    if (jogRateSwitch == nullptr) {
        mainWindow->StatusPrint("*** Warning - Unable to find mount TELESCOPE_SLEW_RATE property. (jogMount)");
        return false;
    }
    for (int i=0; i<jogRateSwitch->nsp; i++) {
        if (i == jogRateNum) {
            jogRateSwitch->sp[jogRateNum].s = ISState::ISS_ON;
        } else {
            jogRateSwitch->sp[jogRateNum].s = ISState::ISS_OFF;
        }
    }
    sendNewSwitch(jogRateSwitch);

    // Turn on/off jog in correct direction (N,S,E,W)

    ISState state;
    if (On)
        state = ISState::ISS_ON;
    else
        state = ISState::ISS_OFF;

    ISwitchVectorProperty *jogDirSwitch = nullptr;
    if ((dir == 1) || (dir == 2)) {
        jogDirSwitch = mountDevice->getSwitch("TELESCOPE_MOTION_NS");
        if (dir == 1) {
            jogDirSwitch->sp[1].s = state;
            jogDirSwitch->sp[0].s = ISState::ISS_OFF;
        } else {
            jogDirSwitch->sp[1].s = ISState::ISS_OFF;
            jogDirSwitch->sp[0].s = state;
        }
    } else {
        jogDirSwitch = mountDevice->getSwitch("TELESCOPE_MOTION_WE");
        if (dir == 3) {
            jogDirSwitch->sp[0].s = state;
            jogDirSwitch->sp[1].s = ISState::ISS_OFF;
        } else {
            jogDirSwitch->sp[0].s = ISState::ISS_OFF;
            jogDirSwitch->sp[1].s = state;
        }
    }
    sendNewSwitch(jogDirSwitch);

    return true;
}


bool IndiClient::bumpMountArcmin(const char *mountName, double delRA, double delDEC) {

    char Message[160];
    double curRA, curDEC, newRA, newDEC;

    // Make sure talking to correct mount

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (bumpMountArcmin)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }
    getMountPosition(mountDevice->getDeviceName(), &curRA, &curDEC);
    newRA = curRA + delRA*ARCMIN_TO_HOURS;
    newDEC = curDEC + delDEC;

    ISwitchVectorProperty *onCoordSet = nullptr;
    onCoordSet = mountDevice->getSwitch("ON_COORD_SET");
    if (onCoordSet == nullptr) {
        strncpy(Message, "*** Warning - Unable to find mount ON_COORD_SET property. (bumpMountArcmin)",
                sizeof(Message));
        return false;
    }
    onCoordSet->sp[1].s = ISState::ISS_ON; // tell mount to slew & track when coords set
    sendNewSwitch(onCoordSet);
    INumberVectorProperty *mountPosition = nullptr;
    if (mountPosition == nullptr) {
        strncpy(Message, "*** Warning - Unable to find mount EQUATORIAL_COORD property. (bumpMountArcmin)",
                sizeof(Message));
        return false;
    }

    mountPosition->np[0].value = newRA;
    mountPosition->np[1].value = newDEC;
    sendNewNumber(mountPosition);

    return false;
}


bool IndiClient::getMountPosition(const char *mountName, double *RA, double *DEC) {

    char Message[160];

    // Make sure talking to correct mount

    if (strcmp(mountName,mountDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Mount name %s does not match mountDevice name %s (bumpMountArcmin)",
                mountName, mountDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    *RA = MOUNT_BAD_RA;
    *DEC = MOUNT_BAD_DEC;
    INumberVectorProperty *mountPosition = nullptr;
    mountPosition = mountDevice->getNumber("EQUATORIAL_COORD");
    if (mountPosition == nullptr) {
        strncpy(Message, "*** Warning - Unable to find mount EQUATORIAL_COORD property. (getMountPosition)",
                sizeof(Message));
        return false;
    }

    *RA = mountPosition->np[0].value;
    *DEC = mountPosition->np[1].value;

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

    // If dome is DDW, process here

    if (strcmp(domeName,INDI_DDW_DOME_NAME) == 0) {
        return mainWindow->ddwController->isDomeSlaved();
    }

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (isDomeSlaved)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    ISwitchVectorProperty *slavedSwitch = nullptr;
    slavedSwitch = domeDevice->getSwitch("DOME_AUTOSYNC");
    if (slavedSwitch == nullptr) {
        mainWindow->StatusPrint("*** Warning - Unable to find dome DOME_AUTOSYNC property. (isDomeSlaved) ");
        return false;
    }

    mainWindow->Observatory.DomeLinked = (slavedSwitch->sp[0].s == ISState::ISS_ON);
    return mainWindow->Observatory.DomeLinked;
}


bool IndiClient::getDomeStatus(const char *domeName, OBSERVATORY *observatory) {

    char Message[160];

    // If dome is DDW, process here

    if (strcmp(domeName,INDI_DDW_DOME_NAME) == 0) {
        return mainWindow->ddwController->GetDomeStatus();
    }

    if (domeDevice == nullptr) return false;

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
        sprintf(Message, "*** Info - Dome property: %s", propertyList->at(i)->getName());
//        mainWindow->StatusPrint(Message);
    }

    return true;
}


bool IndiClient::isDomeHome(const char *domeName) {

    char Message[160];

    // If dome is DDW, process here

    if (strcmp(domeName,INDI_DDW_DOME_NAME) == 0) {
        return mainWindow->ddwController->isDomeHome();
    }

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (isDomeHome)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    INumberVectorProperty *property = domeDevice->getNumber("ABS_DOME_POSITION");
    double domeAzimuth = property->np[0].value;
    return (abs(domeAzimuth-mainWindow->Observatory.DomeHomeAzimuth) < 2);
}


bool IndiClient::sendDomeHome(const char *domeName) {

    char Message[160];

    // If dome is DDW, process here

    if (strcmp(domeName,INDI_DDW_DOME_NAME) == 0) {
        return mainWindow->ddwController->SendDomeHome();
    }

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (sendDomeHome)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    INumberVectorProperty *number = nullptr;
    number = domeDevice->getNumber("ABS_DOME_POSITION");
    if (number == nullptr) {
        sprintf(Message, "*** Warning - Can't get ABS_DOME_POSITION number for device %s. (sendDomeHome)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    number->np[0].value = mainWindow->Observatory.DomeHomeAzimuth;
    sendNewNumber(number);
    return true;
}


bool IndiClient::openDomeShutter(const char *domeName) {

    char Message[160];

    // If dome is DDW, process here

    if (strcmp(domeName, INDI_DDW_DOME_NAME) == 0) {
        return mainWindow->ddwController->OpenDomeShutter();
    }

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (openDomeShutter)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    ISwitchVectorProperty *property = nullptr;
    property = domeDevice->getSwitch("DOME_SHUTTER");
    if (property == nullptr) {
        sprintf(Message, "*** Warning - Can't get DOME_SHUTTER switch for device %s. (openDomeShutter)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    property->sp[0].s = ISState::ISS_ON;
    sendNewSwitch(property);
    return true;

}


bool IndiClient::closeDomeShutter(const char *domeName) {

    char Message[160];

    // If dome is DDW, process here

    if (strcmp(domeName, INDI_DDW_DOME_NAME) == 0) {
        return mainWindow->ddwController->CloseDomeShutter();
    }

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (closeDomeShutter)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    ISwitchVectorProperty *property = nullptr;
    property = domeDevice->getSwitch("DOME_SHUTTER");
    if (property == nullptr) {
        sprintf(Message, "*** Warning - Can't get DOME_SHUTTER switch for device %s. (closeDomeShutter)", domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    property->sp[0].s = ISState::ISS_OFF;
//    property->sp[1].s = ISState::ISS_ON;
    sendNewSwitch(property);
    return true;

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
    INumberVectorProperty *number = nullptr;
    number = focuserDevice->getNumber("ABS_FOCUS_POSITION");
    if (number == nullptr) {
        sprintf(Message, "*** Warning - Can't get ABS_FOCUSER_POSITION number for device %s. "
                "(moveFocuserRelative)", focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    number->np[0].value = newPos;
    sendNewNumber(number);

    return true;
}


bool IndiClient::moveFocuserAbsolute(const char *focuserName, int position) {

    char Message[160];

    if (focuserDevice == nullptr) return false;

    // Make sure talking to correct focuser

    if (strcmp(focuserName,focuserDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Focuser name %s does not match focuserDevice name %s (moveFocuserAbsolute)",
                focuserName, focuserDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    INumberVectorProperty *number = nullptr;
    number = focuserDevice->getNumber("ABS_FOCUS_POSITION");
    if (number == nullptr) {
        sprintf(Message, "*** Warning - Can't get ABS_FOCUSER_POSITION number for device %s. "
                "(moveFocuserAbsolute)", focuserName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    number->np[0].value = position;
    sendNewNumber(number);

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

    return false;
}


bool IndiClient::MoveDomeAbsolute(const char *domeName, int azimuth) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (MoveDomeAbsolute)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    INumberVectorProperty *number = nullptr;
    number = domeDevice->getNumber("ABS_DOME_POSITION");
    if (number == nullptr) {
        sprintf(Message, "*** Warning - Can't get ABS_DOME_POSITION number for device %s. (MoveDomeAbsolute)",
                domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    number->np[0].value = azimuth;
    sendNewNumber(number);

    return true;
}


bool IndiClient::SlaveDomeToScope(const char *domeName, bool slave) {

    char Message[160];

    if (domeDevice == nullptr) return false;

    // Make sure talking to correct dome

    if (strcmp(domeName,domeDevice->getDeviceName()) != 0) {
        sprintf(Message, "*** Warning - Dome name %s does not match domeDevice name %s (SlaveDomeToScope)",
                domeName, domeDevice->getDeviceName());
        mainWindow->StatusPrint(Message);
        return false;
    }

    ISwitchVectorProperty *property= nullptr;
    property = domeDevice->getSwitch("DOME_AUTOSYNC");
    if (property == nullptr) {
        sprintf(Message, "*** Warning - Can't get DOME_AUTOSYNC switch for device %s. (SlaveDomeToScope)",
                domeName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (slave) {
        property->sp[0].s = ISState::ISS_ON;
        property->sp[1].s = ISState::ISS_OFF;
        mainWindow->StatusPrint("*** Info - Dome will now track scope (SlaveDomeToScope).");
    } else {
        property->sp[0].s = ISState::ISS_OFF;
        property->sp[1].s = ISState::ISS_ON;
        mainWindow->StatusPrint("*** Info - Dome will stop tracking scope (SlaveDomeToScope).");
    }

    sendNewSwitch(property);

    return true;

}
