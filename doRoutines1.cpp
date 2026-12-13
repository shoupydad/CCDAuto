
//#include <queue.h>
#include <QMessageBox>
#include <QTime>
#include <QCoreApplication>
#include <QColor>
#include <QFileDialog>
#include <stdlib.h>
#include <time.h>
#include <fitsio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <gsl/gsl_fit.h>
#include <gsl/gsl_multifit.h>
#include <gsl/gsl_statistics.h>
#include <gsl/gsl_bspline.h>
#include <gsl/gsl_rng.h>
#include <QRandomGenerator>
#include <wcslib/wcslib.h>
#include "defines.h"
#include "externs.h"
#include "mainwindow.h"
#include "currentimagewindow.h"
//#include "guideframewindow.h"
#include "progressdialog.h"
#include "guidingprogressdialog.h"
//#include "singlesettingsdialog.h"
//#include "seriessettingsdialog.h"
//#include "darkframesettingsdialog.h"
//#include "flatframedialog.h"
//#include "stacksettingsdialog.h"
#include "pickalignstardialog.h"
//#include "okaydialog.h"
#include "yesnodialog.h"
#include "photometryplotwindow.h"
//#include "queryrdialog.h"
#include "astrometrywindow.h"
#include "doroutines.h"
//#include "ddwcontroller.h"

extern MainWindow *mainWindow;

// Support routines

int MessageBox(const char *prompt, int buttons, bool Modal) {

    QMessageBox msgBox;
    int ret;

    Q_UNUSED(Modal);

    msgBox.setText(prompt);
    //    msgBox.setInformativeText("Do you want to save your changes?");

    switch (buttons) {
    case OKAY:
        msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Ok);
        break;
    case YESNO:
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Yes);
        break;
    }

    ret = msgBox.exec();
    if (ret == QMessageBox::No) ret = NO;
    if (ret == QMessageBox::Ok) ret = OKAY;
    if (ret == QMessageBox::Yes) ret = YES;
    if (ret == QMessageBox::Cancel) ret = CANCEL;
    return ret;
}


void usleep(int usecs) {
    int msecs;
    msecs =  usecs/1000;

    QTime dieTime = QTime::currentTime().addMSecs(msecs);
    while( QTime::currentTime() < dieTime )
    {
        QCoreApplication::processEvents( QEventLoop::AllEvents, 100 );
    }

    return;
}


void stripTrailingBlanks(char *string)
{
    char *cptr;
    int blank=' ';

    do {
        cptr = strrchr(string, blank);  // find a blank
        if (cptr == nullptr)
            break;
        if (*(cptr+1) != 0)   // check if its a trailing blank
            break;
        *cptr = 0;
    } while (true);

    return;
}


// Focuser do routines

bool doFocuserConnect() {

    return mainWindow->zwoEAFFocuser->Connect();
//    return indiClient->ConnectToFocuser(INDI_FOCUSER_NAME);
}


bool doFocuserDisconnect() {

    return mainWindow->zwoEAFFocuser->Disconnect();
//    return indiClient->DisconnectFromFocuser(INDI_FOCUSER_NAME);
}


bool doFocuserIsConnected() {

    return mainWindow->zwoEAFFocuser->isConnected();
//    return indiClient->isFocuserConnected(INDI_FOCUSER_NAME);
}


bool doFocuserGetPosition(int *position) {

//    char Message[300];

    return mainWindow->zwoEAFFocuser->GetPosition(position);

    // if (! indiClient->getFocuserPosition(INDI_FOCUSER_NAME, position)) {
    //     sprintf(Message, "*** Warning - Can't get focuser position from focuser: %s", INDI_FOCUSER_NAME);
    //     mainWindow->StatusPrint(Message);
    //     return false;
    // }
    // return true;
}


bool doFocuserGetTemperature(double *temperature) {

//    char Message[300];

    return mainWindow->zwoEAFFocuser->GetTemperature(temperature);

//    if (! indiClient->getFocuserTemperature(INDI_FOCUSER_NAME, temperature)) {
//        sprintf(Message, "*** Warning - Can't get focuser temperature from focuser: %s", INDI_FOCUSER_NAME);
//        mainWindow->StatusPrint(Message);
//        return false;
//    }
//    return true;

}


bool doFocuserMoveAbs(int position) {

//    char Message[300];

    return mainWindow->zwoEAFFocuser->MoveAbs(position);

    // if (! indiClient->moveFocuserAbsolute(INDI_FOCUSER_NAME, position)) {
    //     sprintf(Message, "*** Warning - Can't move focuser: %s to absolute position: %d", INDI_FOCUSER_NAME, position);
    //     mainWindow->StatusPrint(Message);
    //     return false;
    // }
    // return true;

}


bool doFocuserIsMoving() {

    return mainWindow->zwoEAFFocuser->isMoving();
//    return indiClient->isFocuserMoving(INDI_FOCUSER_NAME);
}


bool doFocuserSyncPosition(int position) {


    return mainWindow->zwoEAFFocuser->ResetCurPosValue(position);

    // char Message[300];

    // if (! indiClient->syncFocuser(INDI_FOCUSER_NAME, position)) {
    //     sprintf(Message, "*** Warning - Can't move focuser: %s to absolute position: %d", INDI_FOCUSER_NAME, position);
    //     mainWindow->StatusPrint(Message);
    //     return false;
    // }
    // return true;

}


bool GetCCDTemperature(CCD *ccd, double *ccd_temp) {

    bool success;
    double airTemp, percentTE, setPointTemp;

    if (! ccd->Linked) return false;

    success = false;
    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            success = (pCam_GetCCDTemperature(ccd_temp) == CE_NO_ERROR);
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            success = mainWindow->sxpress->GetTemperature(ccd_temp);
            break;
        case  CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            success = mainWindow->asiCamera->GetTemperature(ccd_temp, &airTemp, &setPointTemp, &percentTE);
            break;
    }

    return success;
}


void DoPhotPlot(DIFFPHOT *List) {

    DIFFPHOT *dpPtr;

    // Loop through all photometry

    dpPtr = List;
    while (dpPtr != nullptr) {
        photometryPlotWindow->AddGraphPoint(dpPtr, false);
        dpPtr = dpPtr->next;
    }

    return;
}


bool InitObjectList(const char *fileName) {

    char Message[120];
    char buffer[160], *bptr;
    int items, nObjects;
    OBJECT obj;
    OBJNODE *optr, *next;
    FILE *OBJfptr;

    // Open object list file

    if (fileName == nullptr) {
        sprintf(Message, "*** Warning - OBJECTLIST environment variable"
                         " not set...\n No objects available...\n");
        mainWindow->StatusPrint(Message);
        return false;
    }

    OBJfptr = fopen(fileName, "r");
    if (OBJfptr == nullptr) {
        sprintf(Message, "*** Fatal - can't open objects file: %s\n", fileName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    strncpy(objectListFileName, fileName, sizeof(objectListFileName)-1);

    // If object list exists, then free its memory and start again

    optr = ObjectListHead;
    while (optr != nullptr) {
        next = optr->next;
        free(optr);
        optr = next;
    }
    ObjectListHead = nullptr;

    // Main loop:  read object, add to list

    nObjects=0;
    do {
        if (fgets(buffer,sizeof(buffer),OBJfptr) == nullptr)
            break;
        if (feof(OBJfptr))
            break;
        bptr = buffer;
        obj.Period = 0.0;
        obj.Epoch = 0.;
        strncpy(obj.name, bptr, sizeof(obj.name)-1);       obj.name[10] = 0;       bptr += 11;
        stripTrailingBlanks(obj.name);
        strncpy(obj.objectType, bptr, sizeof(obj.objectType)-1); obj.objectType[10] = 0; bptr += 11;
        stripTrailingBlanks(obj.objectType);
        strncpy(obj.specType, bptr, sizeof(obj.specType)-1);   obj.specType[10] = 0;   bptr += 11;
        stripTrailingBlanks(obj.specType);
        strncpy(obj.varType, bptr, sizeof(obj.varType)-1);    obj.varType[10] = 0;    bptr += 11;
        stripTrailingBlanks(obj.varType);
        strncpy(obj.ra, bptr, sizeof(obj.ra)-1);         obj.ra[10] = 0;         bptr += 11;
        strncpy(obj.dec, bptr, sizeof(obj.dec)-1);         obj.dec[9] = 0;         bptr += 10;
        items = sscanf(bptr,"%lf %lf %lf %lf %lf %lf",
                       &obj.Mags[B_FILTER_INDEX], &obj.Mags[V_FILTER_INDEX], &obj.Mags[R_FILTER_INDEX],
                       &obj.Mags[I_FILTER_INDEX], &obj.Period, &obj.Epoch);
        if (items < 5) {
            sprintf(Message, "*** WARNING - bad format on object %d\n"
                             "Object list truncated\n", nObjects+1);
            mainWindow->StatusPrint(Message);
            fclose(OBJfptr);
            return false;
        }
        if (! AddObject(&obj)) {
            fclose(OBJfptr);
            return false;
        }
        nObjects++;
    } while (true);
    fclose(OBJfptr);

    sprintf(Message, "*** INFO - Read in %d objects\n", nObjects);
    mainWindow->StatusPrint(Message);

    return true;
}


bool AddObject(OBJECT *obj) {

    OBJNODE *optr, *prev, *newPtr;

    // Get new object structure

    newPtr = (OBJNODE *) malloc(sizeof(OBJNODE));
    if (newPtr == nullptr) {
        mainWindow->StatusPrint("*** Fatal - Can't allocate memory for Object List\n");
        return false;
    }
    memcpy(&newPtr->obj, obj, sizeof(OBJECT));
    newPtr->next = nullptr;

    // Put new object into list sorted alphabetically by object name

    prev = nullptr;
    if (ObjectListHead == nullptr) {              // Empty List
        ObjectListHead = newPtr;
    } else {
        optr = ObjectListHead;
        while (optr != nullptr) {
            if (strcmp(obj->name,optr->obj.name) < 0)
                break;
            prev = optr;
            optr = optr->next;
        }
        if (prev != nullptr) {
            prev->next = newPtr;
            newPtr->next = optr;
        } else {
            newPtr->next = ObjectListHead;
            ObjectListHead = newPtr;
        }
    }

    return true;
}


bool DeleteObject(char *objectName) {

    size_t len;
    OBJNODE *optr, *prev;

    if (objectName == nullptr) return false;

    // Check if we have any objects in list

    if (ObjectListHead == nullptr) {
        mainWindow->StatusPrint("*** Warning - no objects in Objects Lists...\n");
        return false;
    }

    // Find the requested object and return its info if found

    optr = ObjectListHead;
    prev = nullptr;
    len = (strlen(objectName));
    if (len == 0)
        return false;
    while (optr != nullptr) {
        if (strncmp(optr->obj.name,objectName, len) == 0)
            break;
        prev = optr;
        optr = optr->next;
    }

    if (optr == nullptr)
        return false;
    else {
        if (prev == nullptr) {
            ObjectListHead = optr->next;
        } else {
            prev->next = optr->next;
        }
        free(optr);
    }
    return true;
}



bool GetObjectInfo(const char *objectName, OBJECT *objectInfo) {

    size_t len;
    OBJNODE *optr;

    // Check if we have any objects in list

    if (ObjectListHead == nullptr) {
        mainWindow->StatusPrint("*** Warning - no objects in Objects Lists...\n");
        return false;
    }

    // Find the requested object and return its info if found

    optr = ObjectListHead;
    len = strlen(objectName);
    if (len == 0)
        return false;
    while (optr != nullptr) {
        if (strncmp(optr->obj.name,objectName, len) == 0)
            break;
        optr = optr->next;
    }

    if (optr == nullptr) {
        return false;
    } else {
        memcpy(objectInfo, &optr->obj, sizeof(OBJECT));
        return true;
    }
}


bool SetObjectInfo(char *objectName, OBJECT *objectInfo) {

    bool success;
    OBJNODE *optr;

    // Check if we have any objects in list

    if (ObjectListHead == nullptr) {
        mainWindow->StatusPrint("Warning - no objects in Objects Lists...\n");
        return false;
    }

    // Find the requested object and return pointer to it if found

    optr = ObjectListHead;
    while (optr != nullptr) {
        if (strncmp(optr->obj.name,objectName, 10) == 0)
            break;
        optr = optr->next;
    }

    // if found, replace it , else add it to the list

    if (optr != nullptr) {
        memcpy(&optr->obj, objectInfo, sizeof(OBJECT));
        success = true;
    } else {
        success = AddObject(objectInfo);
    }

    return success;
}



void WriteObjectList(void) {

    char Message[320];
    OBJNODE *optr;
    OBJECT *obj;
    FILE *OBJfptr;

    OBJfptr = fopen(objectListFileName, "w");
    if (OBJfptr == nullptr){
        sprintf(Message, "\nWarning - Can't write out new object list to file: %s\n", objectListFileName);
        return;
    }

    optr = ObjectListHead;
    while (optr != nullptr) {
        obj = &optr->obj;
        fprintf(OBJfptr, "%-10s %-10s %-10s %-10s %-10s %-9s %lf %lf %lf %lf %15.10lf %15.7lf\n",
                obj->name, obj->objectType, obj->specType, obj->varType,
                obj->ra, obj->dec,
                obj->Mags[B_FILTER_INDEX], obj->Mags[V_FILTER_INDEX], obj->Mags[R_FILTER_INDEX],
                obj->Mags[I_FILTER_INDEX], obj->Period, obj->Epoch);
        optr = optr->next;
    }
    fclose(OBJfptr);

    return;
}

void doShowStatus(CCD *ccd, int *status) {

    MY_LOGICAL enabled;
    char Message[160];
    double ccd_temp, air_temp, setpointTemp, percentTE;
    bool success;

    if (!ccd->Linked) {
        mainWindow->StatusPrint("*** Not linked to ccd...\n");
        return;
    }

    *status *= 1;
    ccd_temp = -999.0;
    air_temp = -999.0;
    setpointTemp = -999.0;
    percentTE = 0.0;

    // Show current status

    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            *status = pCam_QueryTemperatureStatus(&enabled, &ccd_temp, &air_temp,
                                              &setpointTemp, &percentTE);
            if (*status != CE_NO_ERROR) {
                mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature aborting exposure...\n");
                return;
            }
            sprintf(Message, "ccd temp: %f --  air temp: %f\n", ccd_temp, air_temp);
            mainWindow->StatusPrint(Message);
            sprintf(Message, "cooling power: %d %%\n", int(percentTE*100.0));
            mainWindow->StatusPrint(Message);
            sprintf(Message, "Filter Position: %d\n", ccd->filterPosition);
            mainWindow->StatusPrint(Message);
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            bool enabled;
            if (! mainWindow->sxpress->QueryTemperatureStatus(&enabled, &ccd_temp, &air_temp,
                                                             &setpointTemp, &percentTE)) {
                mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature aborting exposure...\n");
                return;
            }
            sprintf(Message, "ccd temp: %f --  air temp: %f\n", ccd_temp, air_temp);
            mainWindow->StatusPrint(Message);
            sprintf(Message, "cooling power: %d %%\n", int(percentTE*100.0));
            mainWindow->StatusPrint(Message);
            sprintf(Message, "Filter Position: %d\n", ccd->filterPosition);
            mainWindow->StatusPrint(Message);
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            success = mainWindow->asiCamera->GetTemperature(&ccd_temp, &air_temp, &setpointTemp, &percentTE);
            if (! success) {
                mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature aborting exposure...\n");
                return;
            }
            break;
        default:
            sprintf(Message, "*** Warning - Bad camera make: %d.\n", ccd->make);
            mainWindow->StatusPrint(Message);
            break;
    }

    return;
}



void doFilterWheel(CCD *ccd, int function, int *status, int *Position) {

    char Message[300];
    int itry;
    CFWParams cfwp;
    CFWResults cfwr;
    bool success;

    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            if (!ccd->Linked) {
                mainWindow->StatusPrint("\n*** WARNING - Can't change filter. Not linked to ccd...\n");
                return;
            }
            if (function == FW_FUNCTION_MOVE) {
                cfwp.cfwModel = CFW_MODEL_SELECT::CFWSEL_FW8_8300;
                cfwp.cfwCommand = CFW_COMMAND::CFWC_QUERY;
                *status = pCam_CFWCommand(&cfwp, &cfwr);
                cfwp.cfwCommand = CFW_COMMAND::CFWC_GOTO;
                cfwp.cfwParam1 = ulong(*Position);
                *status = pCam_CFWCommand(&cfwp, &cfwr);
                itry = 0;
                while (itry++ < 10) {
                    cfwp.cfwCommand = CFW_COMMAND::CFWC_QUERY;
                    *status = pCam_CFWCommand(&cfwp, &cfwr);
                    if ((*status == CE_NO_ERROR) && (cfwr.cfwStatus == CFWS_IDLE)) {
                        break;
                    } else if (itry >= 10) {
                        mainWindow->StatusPrint("*** WARNING - Error changing filter...\n");
                        return;
                    }
                    RunMainIteration(1.0);
                }
                ccd->filterPosition = *Position;
                sprintf(Message, "Now using filter: %c\n", filterSet[*Position-1]);
                mainWindow->StatusPrint(Message);
            } else if (function == FW_FUNCTION_QUERY) {
                cfwp.cfwModel = CFW_MODEL_SELECT::CFWSEL_FW8_8300;
                cfwp.cfwCommand = CFW_COMMAND::CFWC_QUERY;
                *status = pCam_CFWCommand(&cfwp, &cfwr);
                *Position = cfwr.cfwPosition;
                ccd->filterPosition = *Position;
                sprintf(Message, "Now using filter: %c\n", filterSet[*Position-1]);
                mainWindow->StatusPrint(Message);
            }
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            if (! ccd->Linked) {
                mainWindow->StatusPrint("*** WARNING - Can't change filter.  Not linked to ccd...\n");
                return;
            }
            success = mainWindow->asiCamera->EFWFilter(function, Position, status);
            if (! success) {
                sprintf(Message, "*** Warning - Failed to move filter wheel to position %d.\n", *Position);
                mainWindow->StatusPrint(Message);
            } else if (function == FW_FUNCTION_MOVE) {
                ccd->filterPosition = *Position;
                sprintf(Message, "Now using filter: %c\n", filterSet[*Position-1]);
                mainWindow->StatusPrint(Message);
            }
            break;
        default:
            mainWindow->StatusPrint("*** Warning - Unsupported filter wheel make (DoFilterWheel).");
            break;
    }
    return;
}



void writeFITS(IMAGE *Image, int WhichFrame, const char *FileName, const char *objectName) {

    char buffer[160];
    int status, success;
    unsigned int epoch;
    int bitpix = USHORT_IMG, hours, mins, secs, degs;
    int nelements, fpixel, naxis;
    long naxes[2];
    double AirMass;
    double JD, HJD;
    struct tm broken_time;
    OBJECT objectInfo;
    FRAME *frame;

    fitsfile *fptr;

    if (WhichFrame == 0) {
        frame = &Image->bias_frame;
    } else if (WhichFrame == 1) {
        frame = &Image->dark_frame;
    } else {
        frame = &Image->light_frame;
    }

    if (!frame->active) {
        mainWindow->StatusPrint("Can't save image, it isn't active...\n");
        return;
    }

    // Create the FITS file

    status = 0;
    if (ffinit(&fptr, FileName, &status)) {
        ShowFitsError();
        strncpy(Image->FileName, "FITS error", sizeof(Image->FileName)-1);
        return;
    }

    // Create the image

    naxis = 2;
    naxes[0] = frame->w;
    naxes[1] = frame->h;
    status = 0;
    if (ffcrim(fptr, bitpix, naxis, naxes, &status)) {
        ShowFitsError();
        strncpy(Image->FileName, "FITS error", sizeof(Image->FileName)-1);
        ffclos(fptr, &status);
        return;
    }

    // Write out the image

    fpixel = 1;
    nelements = frame->w*frame->h;
    if (ffppr(fptr, TUSHORT, fpixel, nelements, frame->frame, &status)) {
        ShowFitsError();
        strncpy(Image->FileName, "FITS error", sizeof(Image->FileName)-1);
        ffclos(fptr, &status);
        return;
    }

    // Update "general" keywords

    ffuky(fptr, TDOUBLE, "GAIN", &ccd->gain,
          "CCD gain (e-/adu)", &status);
    ffuky(fptr, TDOUBLE, "RDNOISE", &ccd->readNoise,
          "CCD readnoise (e-)", &status);
    //    ffuky(fptr, TSTRING, "OBSERVAT", &ObsSettings.name,
    //          "Observatory site", &status);
    ffuky(fptr, TSTRING, "OBSERVAT", &ObsSettings.IRAFName,
          "Observatory site", &status);
    ffuky(fptr, TSTRING, "FILTER", &Image->Filter,
          "Filter wheel setting", &status);
    ffuky(fptr, TSTRING, "OBSERVER", &ObsSettings.Observer,
          "Name of Observer", &status);
    ffuky(fptr, TSTRING, "PROJECT", &ObsSettings.Project,
          "Project Name", &status);
    if (strlen(frame->UT) == 0) {
        gmtime_r(&frame->time, &broken_time);
        strftime(frame->UT,sizeof(frame->UT),"%H:%M:%S",&broken_time);
    }
    ffuky(fptr, TSTRING, "UT", frame->UT,
          "Observation start universal time", &status);
    if (strlen(frame->UTDATE) == 0) {
        gmtime_r(&frame->time, &broken_time);
        strftime(frame->UTDATE,sizeof(frame->UTDATE),"%Y-%m-%d", &broken_time);
    }
    ffuky(fptr, TSTRING, "DATE-OBS", frame->UTDATE,
          "Observation start universal date", &status);
    ffuky(fptr, TDOUBLE, "EXPOSURE", &frame->exposure,
          "Exposure time in seconds", &status);
    ffuky(fptr, TDOUBLE, "CCDTEMP", &frame->CCDTemp,
          "CCD temperature in C", &status);
    ffuky(fptr, TDOUBLE, "AIRTEMP", &frame->AirTemp,
          "Air temperature in C", &status);
    ffuky(fptr, TINT, "FOCUSPOS", &frame->focusPosition,
          "Focuser position in steps", &status);
    ffuky(fptr, TINT, "BINNING", &frame->binning,
          "CCD binning 1x1,2x2,3x3", &status);
    ffuky(fptr, TINT, "WHICHCCD", &frame->whichCCD,
          "0=Imaging, 1=Tracking", &status);
    ffuky(fptr, TINT, "STARTX", &frame->x,
          "Starting x pixel", &status);
    ffuky(fptr, TINT, "STARTY", &frame->y,
          "Starting y pixel", &status);

    // Update Object related keywords

    // Get info on this object (RA, DEC, etc)

    if (strstr(objectName,"CAL") == nullptr) {
        success = GetObjectInfo(objectName, &objectInfo);
        if (! success) {
            sprintf(buffer, "*** Warning - Can't find info on %s, using scope position...\n", objectName);
            mainWindow->StatusPrint(buffer);
            strncpy(objectInfo.name, "unknown", sizeof(objectInfo.name)-1);
            hours = int(ScopeRA);
            mins  = int((ScopeRA - hours)*60.0);
            secs  = int((ScopeRA - hours - mins/60.0)*3600.0);
            sprintf(objectInfo.ra, "%02d:%02d:%02d", hours, mins, secs);
            degs = int(ScopeDEC);
            mins = int((ScopeDEC - degs)*60.0);
            secs = int((ScopeDEC - degs - mins/60.0)*3600.0);
            sprintf(objectInfo.dec, "%3d:%02d:%02d", degs, mins, secs);
        }
    } else {
        strncpy(objectInfo.ra, "+00:00:00", sizeof(objectInfo.ra)-1);
        strncpy(objectInfo.dec, "+00:00:00", sizeof(objectInfo.ra)-1);
        strncpy(objectInfo.name, objectName, sizeof(objectInfo.name)-1);
    }
    status = 0;
    ffuky(fptr, TSTRING, "OBJECT", objectInfo.name,
          "Program object", &status);
    ffuky(fptr, TSTRING, "RA", objectInfo.ra,
          "Program object RA", &status);
    ffuky(fptr, TSTRING, "DEC", objectInfo.dec,
          "Program object DEC", &status);
    epoch = EPOCH;
    ffuky(fptr, TUINT, "EPOCH", &epoch,
          "Epoch for coordinates", &status);

    // Compute airmass & heliocentric JD

    CalcObsParms(&AirMass, &JD, &HJD, &objectInfo, &ObsSettings,
                 frame->UT, frame->UTDATE, frame->exposure);
    ffuky(fptr, TDOUBLE, "JD", &JD,
          "Julian Date at mid-exposure", &status);
    ffuky(fptr, TDOUBLE, "HJD", &HJD,
          "Heliocentric Julian Date at mid-exposure", &status);
    ffuky(fptr, TDOUBLE, "AIRMASS", &AirMass,
          "AirMass", &status);

    // Update plate solution related keywords (astrometry)

    if (Image->plateSolution.status == 0) { // valid solution
        ffuky(fptr, TDOUBLE, "PLATERA", &Image->plateSolution.FieldCenterRA,
              "Plate Solution Field Center RA", &status);
        ffuky(fptr, TDOUBLE, "PLATEDEC", &Image->plateSolution.FieldCenterDEC,
              "Plate Solution Field Center DEC", &status);
        ffuky(fptr, TDOUBLE, "PLATEA", &Image->plateSolution.coeffs[0],
              "Plate Solution Parm A", &status);
        ffuky(fptr, TDOUBLE, "PLATEB", &Image->plateSolution.coeffs[1],
              "Plate Solution Parm B", &status);
        ffuky(fptr, TDOUBLE, "PLATEC", &Image->plateSolution.coeffs[2],
              "Plate Solution Parm C", &status);
        ffuky(fptr, TDOUBLE, "PLATED", &Image->plateSolution.coeffs[3],
              "Plate Solution Parm D", &status);
        ffuky(fptr, TDOUBLE, "PLATEE", &Image->plateSolution.coeffs[4],
              "Plate Solution Parm E", &status);
        ffuky(fptr, TDOUBLE, "PLATEF", &Image->plateSolution.coeffs[5],
              "Plate Solution Parm F", &status);
    }

    // If Spectro, Update related keywords

    if (ccd == &SpectroCCD) {
        int dispAxis = 1;
        int value = 1;
        buffer[0] = 0;
        ffuky(fptr, TINT, "DISPAXIS", &dispAxis,
              "1 - Disp. along rows, 2 - Disp along cols", &status);
        if (strstr(objectName, "CAL") != nullptr) {
            if (strstr(objectName, "Bias") != nullptr) {
                ffuky(fptr, TINT, "BIAS", &value,
                      "1 - Bias frame, else not Bias", &status);
            } else if (strstr(objectName, "Dark") != nullptr) {
                ffuky(fptr, TINT, "DARK", &value,
                      "1 - Dark frame, else not Dark", &status);
            } else if (strstr(objectName, "Flat") != nullptr) {
                ffuky(fptr, TINT, "FLAT", &value,
                      "1 - Flat frame, else not Flat", &status);
            } else if (strstr(objectName, "Comp") != nullptr) {
                strncpy(buffer, "comp", sizeof(buffer)-1);
            }
        } else {
            strncpy(buffer, "object", sizeof(buffer)-1);
        }
        if (buffer[0] != 0)
            ffuky(fptr, TSTRING, "IMAGETYP", buffer,
                  "Image type: object or comparison", &status);
    }

    // Close the FITS file

    status = 0;
    if (ffclos(fptr, &status)) {
        ShowFitsError();
        strncpy(Image->FileName, "FITS error", sizeof(Image->FileName)-1);
        return;
    }

    strncpy(Image->FileName, FileName, sizeof(Image->FileName)-1);
    Image->saved = true;

    return;
}



void doUnlinkToCamera(CCD *ccd, int *status) {

    *status *= 1;
    doSetTempOffCamera(ccd);
    ccd->Linked = false;
    //  updateStatusInfo();
    return;
}


bool doSetTempOnCamera(CCD *ccd, double f) {

    char Message[160];
    bool Success;
    int status;

    if (!ccd->Linked) {
        mainWindow->StatusPrint("*** Can't turn regulation on, link to ccd first\n");
        return false;
    }

    Success = false;
    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            status = pCam_SetTemperatureRegulation(true, f);
            if (status != CE_NO_ERROR) {
                mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation...\n");
                Success = false;
            } else {
                sprintf(Message, "*** Info - Setting cooling to: %5.1f\n", f);
                mainWindow->StatusPrint(Message);
                Success = true;
            }
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            Success = mainWindow->asiCamera->SetTemperature(f);
            if (Success) {
                sprintf(Message, "*** Info - Setting cooling to: %5.1f\n", f);
                mainWindow->StatusPrint(Message);
            }
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            sprintf(Message, "*** Warning - Can't set cooling on a %s camera\n",
                    mainWindow->DefinedCameraNames[CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI]);
            mainWindow->StatusPrint(Message);
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            if (! mainWindow->sxpress->SetTemperature(true, f)) {
                mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation...\n");
                Success = false;
            } else {
                sprintf(Message, "*** Info - Setting cooling to: %5.1f\n", f);
                mainWindow->StatusPrint(Message);
                Success = true;
            }
            break;
        default:
            sprintf(Message, "*** Warning - Bad camera type: %d (doSetTempOnCamera)\n", ccd->make);
            mainWindow->StatusPrint(Message);
            break;
    }

    return Success;
}



void doSetTempOffCamera(CCD *ccd) {

    int status;
    bool success;

    if (!ccd->Linked) {
        mainWindow->StatusPrint("*** WARNING - Can't turn regulation off, link to ccd first");
        return;
    }

    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            status = pCam_SetTemperatureRegulation(false, 0.0);
            if (status != CE_NO_ERROR) {
                mainWindow->StatusPrint("*** WARNING - Can't turn off temperature regulation...\n");
            }
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            if (! mainWindow->sxpress->SetTemperature(false, 0.0)) {
                mainWindow->StatusPrint("*** WARNING - Can't turn off temperature regulation...\n");
            }
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            success = mainWindow->asiCamera->SetTemperature(25.0); // Set temp high enough so cooler turns off
            if (! success) {
                mainWindow->StatusPrint("*** Warning - Can't turn off cooler on ASI camera.\n");
            }
            break;
    }

    return;
}



void print_stats(unsigned short *b, int w, int h) {

    char Message[120];

    int	 min = 65536, max = -1;
    int  i_min = 0, i_max = 0, i;

    for (i = w*h; --i >= 0; ) {
        if (int(b[i]) < min) {
            i_min = i;
            min = b[i];
        }
        if (int(b[i]) > max) {
            i_max = i;
            max = b[i];
        }
    }
    sprintf(Message, "min=%d at (%d,%d)\n", min, i_min%w, i_min/w);
    mainWindow->StatusPrint(Message);
    sprintf(Message, "max=%d at (%d,%d)\n", max, i_max%w, i_max/w);
    mainWindow->StatusPrint(Message);
    return;
}


void loadImageImaging(unsigned short *sp, int w, int h) {

    char buffer[80];
    double  f, sum, ave;
    double gamma;
    int  d, i, j, min, max, npixels, iave, fullh, fullw;
    QColor pixel;

    fullw = ccd->Image.light_frame.w;
    fullh = ccd->Image.light_frame.h;
    npixels = fullw * fullh;

    if (currentImageWindow == nullptr) {
        currentImageWindow  = new CurrentImageWindow(fullw, fullh);

    } else {
        if ((currentImageWindow->Image->width() != fullw) ||
            (currentImageWindow->Image->height() != fullh)) {
            delete currentImageWindow->Image;
            currentImageWindow->Image = new QImage(fullw, fullh, QImage::Format_RGB888);
        }
    }

    // get min and max

    min = 65535;
    max = 0;
    sum = 0.0;
    for (i=w*h; --i >= 0; ) {
        if (sp[i] > max)
            max = sp[i];
        else if (sp[i] < min)
            min = sp[i];
        sum += sp[i];
    }
    ave = sum/npixels;
    iave = int(ave);

    // Set display parameters

    currentImageWindow->SetDisplayBgnd(iave);

    currentImageWindow->SetDisplayRange(max);

    gamma = 0.33;
    currentImageWindow->SetDisplayGamma(gamma);

    // Set the image values

    sprintf(buffer, "%d", min);
    currentImageWindow->SetCurrentImageMin(buffer);
    sprintf(buffer, "%d", max);
    currentImageWindow->SetCurrentImageMax(buffer);
    sprintf(buffer, "%7.1f", ave);
    currentImageWindow->SetCurrentImageAve(buffer);

    min = iave;
    if (max == min)
        min = max - 1;
    for (j = fullh - 1; j >= 0; --j) {  // Reversed so that (0,0) origin in lower left instead of upper left ALS 04-03-09
        for (i = 0; i < fullw; ++i) {
            //      if ((j >= y) && (j < y+h) && (i >= x) && (i < x+w)) {
            f = (double(*sp++ - min)) / (max - min);
            if (f < 0.0) f = 0.0;
            d = int(255.0*pow(f, gamma));	// gamma correct
            if (d < 0) {
                d = 0;
            } else if (d > 255) {
                d = 255;
            }
            pixel = QColor::fromRgb(d, d, d);
            currentImageWindow->Image->setPixelColor(i,j,pixel);
        }
    }

    currentImageWindow->SetImage(currentImageWindow->Image);
    currentImageWindow->ClearMarkedStarList();
    currentImageWindow->ImageIsFlippedVertical = false;
    currentImageWindow->ImageIsFlippedHorizontal = false;
    currentImageWindow->FlipImageIfRequested();

    currentImageWindow->ShowThisWindow();
}

void loadImageFocusing(unsigned short *sp, int w, int h) {

    char buffer[80];
    double  f, sum, ave;
    double gamma;
    int  d, i, j, min, max, npixels, iave, fullh, fullw;
    QColor pixel;

    fullw = ccd->Image.light_frame.w;
    fullh = ccd->Image.light_frame.h;
    npixels = fullw * fullh;

    if (autoFocusCalDialog == nullptr) {
        autoFocusCalDialog  = new AutoFocusCalDialog(fullw, fullh);

    } else {
        if ((autoFocusCalDialog->Image->width() != fullw) ||
            (autoFocusCalDialog->Image->height() != fullh)) {
            delete autoFocusCalDialog->Image;
            autoFocusCalDialog->Image = new QImage(fullw, fullh, QImage::Format_RGB888);
        }
    }

    // get min and max

    min = 65535;
    max = 0;
    sum = 0.0;
    for (i=w*h; --i >= 0; ) {
        if (sp[i] > max)
            max = sp[i];
        else if (sp[i] < min)
            min = sp[i];
        sum += sp[i];
    }
    ave = sum/npixels;
    iave = int(ave);

    // Set display parameters

    autoFocusCalDialog->SetDisplayBgnd(iave);

    autoFocusCalDialog->SetDisplayRange(max);

    gamma = 0.33;
    autoFocusCalDialog->SetDisplayGamma(gamma);

    // Set the image values

    sprintf(buffer, "%d", min);
    autoFocusCalDialog->SetCurrentImageMin(buffer);
    sprintf(buffer, "%d", max);
    autoFocusCalDialog->SetCurrentImageMax(buffer);
    sprintf(buffer, "%7.1f", ave);
    autoFocusCalDialog->SetCurrentImageAve(buffer);

    min = iave;
    if (max == min)
        min = max - 1;
    for (j = fullh - 1; j >= 0; --j) {  // Reversed so that (0,0) origin in lower left instead of upper left ALS 04-03-09
        for (i = 0; i < fullw; ++i) {
            //      if ((j >= y) && (j < y+h) && (i >= x) && (i < x+w)) {
            f = (double(*sp++ - min)) / (max - min);
            if (f < 0.0) f = 0.0;
            d = int(255.0*pow(f, gamma));	// gamma correct
            if (d < 0) {
                d = 0;
            }
            else if (d > 255) {
                d = 255;
            }
            pixel = QColor::fromRgb(d, d, d);
            autoFocusCalDialog->Image->setPixelColor(i,j,pixel);
        }
    }

    autoFocusCalDialog->SetImage(autoFocusCalDialog->Image);
    autoFocusCalDialog->ClearMarkedStarList();
    autoFocusCalDialog->ImageIsFlippedVertical = false;
    autoFocusCalDialog->ImageIsFlippedHorizontal = false;
    autoFocusCalDialog->FlipImageIfRequested();

    autoFocusCalDialog->ShowThisWindow();
}


void loadImageSpectra(unsigned short *sp, int w, int h) {

    char buffer[80];
    double  f, sum, ave;
    double gamma;
    int  d, i, j, min, max, npixels, iave, fullh, fullw;
    QColor pixel;

    fullw = ccd->Image.light_frame.w;
    fullh = ccd->Image.light_frame.h;
    npixels = fullw * fullh;

    if (spectraImageWindow == nullptr) {
        spectraImageWindow  = new SpectraImageWindow(fullw, fullh);

    } else {
        if ((spectraImageWindow->Image->width() != fullw) ||
            (spectraImageWindow->Image->height() != fullh)) {
            delete spectraImageWindow->Image;
            spectraImageWindow->Image = new QImage(fullw, fullh, QImage::Format_RGB888);
        }
    }

    // Remove hot pixels if required

    if (spectraSettings.RemoveHotPixels) {
        removeHotPixels(&ccd->Image.light_frame);
    }

    // get min and max

    min = 65535;
    max = 0;
    sum = 0.0;
    for (i=w*h; --i >= 0; ) {
        if (sp[i] > max)
            max = sp[i];
        else if (sp[i] < min)
            min = sp[i];
        sum += sp[i];
    }
    ave = sum/npixels;
    iave = int(ave);

    // Set display parameters

    spectraImageWindow->SetDisplayBgnd(iave);

    spectraImageWindow->SetDisplayRange(max);

    gamma = 0.33;
    spectraImageWindow->SetDisplayGamma(gamma);

    // Set the image values

    sprintf(buffer, "%d", min);
    spectraImageWindow->SetImageMin(buffer);
    sprintf(buffer, "%d", max);
    spectraImageWindow->SetImageMax(buffer);
    sprintf(buffer, "%7.1f", ave);
    spectraImageWindow->SetImageAve(buffer);

    min = iave;
    if (max == min)
        min = max - 1;
    for (j = fullh - 1; j >= 0; --j) {  // Reversed so that (0,0) origin in lower left instead of upper left ALS 04-03-09
        for (i = 0; i < fullw; ++i) {
            //      if ((j >= y) && (j < y+h) && (i >= x) && (i < x+w)) {
            f = (double(*sp++ - min)) / (max - min);
            if (f < 0.0) f = 0.0;
            d = int(255.0*pow(f, gamma));	// gamma correct
            if (d < 0) {
                d = 0;
            }
            else if (d > 255) {
                d = 255;
            }
            pixel = QColor::fromRgb(d, d, d);
            spectraImageWindow->Image->setPixelColor(i,j,pixel);
        }
    }

    spectraImageWindow->SetImage(spectraImageWindow->Image);
    spectraImageWindow->ImageIsFlippedVertical = false;
    spectraImageWindow->ImageIsFlippedHorizontal = false;
    //    spectraImageWindow->FlipImageIfRequested();

    spectraImageWindow->ShowThisWindow();
}


void loadImageAstrometry(unsigned short *sp, int x, int y, int w, int h, int binning) {

    double  f, sum, ave;
    int  d, i, j, min, max, npixels, iave, fullh, fullw;
    double gamma;
    QColor pixel;

    Q_UNUSED(x); Q_UNUSED(y); Q_UNUSED(binning);
    fullw = ccd->Image.light_frame.w;
    fullh = ccd->Image.light_frame.h;
    npixels = fullw * fullh;

    if (astrometryWindow == nullptr) {
        astrometryWindow  = new AstrometryWindow(fullw, fullh);

    } else {
        if ((astrometryWindow->Image->width() != fullw) ||
            (astrometryWindow->Image->height() != fullh)) {
            delete astrometryWindow->Image;
            astrometryWindow->Image = new QImage(fullw, fullh, QImage::Format_RGB888);
        }
        if ((astrometryWindow->StarChartImage->width() != fullw) ||
            (astrometryWindow->StarChartImage->height() != fullh)) {
            delete astrometryWindow->StarChartImage;
            astrometryWindow->StarChartImage = new QImage(fullw, fullh, QImage::Format_RGB888);
        }
    }

    // get min and max

    min = 65535;
    max = 0;
    sum = 0.0;
    for (i=w*h; --i >= 0; ) {
        if (sp[i] > max)
            max = sp[i];
        else if (sp[i] < min)
            min = sp[i];
        sum += sp[i];
    }
    ave = sum/npixels;
    iave = int(ave);

    min = iave;
    if (max == min)
        min = max - 1;
    currentImageWindow->GetDisplayGamma(&gamma);
    for (j = fullh-1; j >= 0; --j) {  // Reversed so that (0,0) origin in lower left instead of upper left ALS 04-03-09
        for (i = 0; i < fullw; ++i) {
            f = double(*sp++ - min)/(max - min);
            if (f < 0.0) f=0.0;
            d = int(255.0*pow(f, gamma));	// gamma correct
            if (d < 0) {
                d = 0;
            } else if (d > 255) {
                d = 255;
            }
            pixel = QColor::fromRgb(d, d, d);
            astrometryWindow->Image->setPixelColor(i,j,pixel);
        }
    }

    astrometryWindow->SetImageImage(astrometryWindow->Image);
    astrometryWindow->ImageIsFlippedVertical = false;
    astrometryWindow->ImageIsFlippedHorizontal = false;
    astrometryWindow->ClearMarkedStarList();
}


/*
void loadImageTracking(unsigned short *sp, int x, int y, int w, int h, int binning)
{
  char buffer[80];
  double  f, sum, ave;
  double gamma;
  int  d, i, j, min, max, npixels, iave, fullh, fullw;
  Color pixel;
  static bool First=true;


   fullw = TrackingCCD.Image.light_frame.w;
   fullh = TrackingCCD.Image.light_frame.h;
   npixels = fullw * fullh;

  if (! GuideFrameWindowExists) {
      gcnew GuideFrameWindow();
  }
  if (First) {
      GuideFrameWindow::FormPtr->Bitmap = (gcnew System::Drawing::Bitmap(fullw,fullh));
      GuideFrameWindow::FormPtr->PictureBox->Image = GuideFrameWindow::FormPtr->Bitmap;
      First = false;
  }
  GuideFrameWindow::FormPtr->PictureBox->Height = fullh;
  GuideFrameWindow::FormPtr->PictureBox->Width = fullw;

  // get min and max

  min = 65535;
  max = 0;
  sum = 0.0;
  for (i=w*h; --i >= 0; ) {
    if (sp[i] > max)
      max = sp[i];
    else if (sp[i] < min)
      min = sp[i];
    sum += sp[i];
  }
  ave = sum/npixels;
  iave = ((int) ave);

  // Set display parameters

  sprintf(buffer, sizeof(buffer), "%d", iave);
  GuideFrameWindow::SetBgndTextBox(buffer);

  sprintf(buffer, sizeof(buffer), "%d", max);
  GuideFrameWindow::SetRangeTextBox(buffer);

  gamma = ((double) 0.33);
  sprintf(buffer, sizeof(buffer), "%f", gamma);
  GuideFrameWindow::SetGammaTextBox(buffer);

  // Set the image values

  sprintf(buffer, sizeof(buffer), "%d", min);
  GuideFrameWindow::SetMinPixTextBox(buffer);
  sprintf(buffer, sizeof(buffer),"%d", max);
  GuideFrameWindow::SetMaxPixTextBox(buffer);
  sprintf(buffer, sizeof(buffer),"%7.1f", ave);
  GuideFrameWindow::SetAvePixTextBox(buffer);

  min = iave;
  if (max == min)
    min = max - 1;
  for (j = 0; j < fullh; ++j) {
    for (i = 0; i < fullw; ++i) {
      //      if ((j >= y) && (j < y+h) && (i >= x) && (i < x+w)) {
    f = ((double)*sp++ - min)/(max - min);
    if (f < 0.0) f=0.0;
    d = (int)(255.0*pow(f, gamma));	// gamma correct
    if (d < 0) {
      d = 0;
    } else if (d > 255) {
      d = 255;
    }
    //if (*(sp-1) == 65000) {
    //	pixel = Color::FromArgb(255,0,0);
    //} else {
        pixel = Color::FromArgb(d,d,d);
    //}
    GuideFrameWindow::FormPtr->Bitmap->SetPixel(i,j,pixel);
    }
  }

  GuideFrameWindow::FormPtr->RefreshImage();

}
*/


void SetImageScrollAreaSize(int whichWindow, int width, int height) {

    switch(whichWindow) {
    case CURRENTIMAGEWINDOW:
        currentImageWindow->SetScrollAreaSize(width, height);
        break;
    case SPECTRAIMAGEWINDOW:
        spectraImageWindow->SetScrollAreaSize(width, height);
        break;
    case ASTROMETRYWINDOWIMAGE:
    case ASTROMETRYWINDOWCHART:
        astrometryWindow->SetScrollAreaSize(whichWindow, width, height);
        break;
    }
}


bool QueryCCDExposureStatus(CCD *ccd, StartExposureParams2 *expose) {

    int status;
    bool done, success;
    QueryCommandStatusParams  query_command_status_params;
    QueryCommandStatusResults  query_command_status_results;
    ASI_EXPOSURE_STATUS expStatus;
    char Message[500];

    done = false;
    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            query_command_status_params.command = CC_START_EXPOSURE;
            pCam_QueryCommandStatus(&query_command_status_params,
                                    &query_command_status_results);
            if (expose->ccd == 0)
                status = query_command_status_results.status & 3;
            else
                status = (query_command_status_results.status >> 2) & 3;
            done = (status == CS_INTEGRATION_COMPLETE);
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            unsigned long TimerValue;
            if (! mainWindow->sxpress->ReadStatus(&TimerValue)) {
                mainWindow->StatusPrint("*** WARNING - Can't read exposure status... (QueryCCDExposureStatus)\n");
                return true;
            }
            done = (TimerValue <= 100);
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            success = mainWindow->asiCamera->GetExposureStatus(&expStatus);
            if (! success) {
                mainWindow->StatusPrint("*** WARNING - Can't read exposure status... (QueryCCDExposureStatus)\n");
                return true;
            }
            sprintf(Message, "*** DEBUG - expStatus: %d", expStatus);
            mainWindow->StatusPrint(Message);
            done = (expStatus == ASI_EXP_SUCCESS);
    }

    return done;

}


bool GetImage(CCD *ccd, StartReadoutParams *readout, bool Light, unsigned short *image_data) {

    char Message[120];
    //    short xbinning, ybinning;
    int i, status, percent;
    //    int nBytesToRead;
    ReadoutLineParams  readout_line_params;
    int nPixelsToRead;
    long nBytesToRead;
    bool success;

    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            if (Light) {
                ShowImageProgress("Downloading - Light Frame", 0);
            } else {
                ShowImageProgress("Downloading - Dark Frame", 0);
            }
            for (i=0; i<readout->height; i++) {
                readout_line_params.ccd = readout->ccd;
                readout_line_params.readoutMode = readout->readoutMode;
                readout_line_params.pixelStart = readout->left;
                readout_line_params.pixelLength = readout->width;
                status = pCam_ReadoutLine(&readout_line_params,
                                          image_data+i*readout->width);
                if (status != CE_NO_ERROR) {
                    sprintf(Message, "*** WARNING - Error reading out image line: %d\n",i);
                    ShowImageProgress(nullptr, 0);
                    return false;
                }
                percent = int(100.0 * (double(i) / readout->height));
                if (Light) {
                    ShowImageProgress("Downloading - Light Frame", percent);
                    sprintf(Message, "load: %d%%", percent);
                } else {
                    ShowImageProgress("Downloading - Dark Frame", percent);
                    sprintf(Message, "load: %d%%", percent);
                }
                mainWindow->SetCCDStatusText(Message);
                //	RunMainIteration(0.01);
                if (progressDialog->CancelRequested) {
                    mainWindow->StatusPrint("*** INFO - Canceling acquisition on user's request\n");
                    ShowImageProgress(nullptr, 0);
                    return false;
                }
            }
            ShowImageProgress(nullptr, 0);
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            if (Light) {
                ShowImageProgress("Downloading - Light Frame", 0);
            } else {
                ShowImageProgress("Downloading - Dark Frame", 0);
            }
            RunMainIteration(0.5);
            //            int nPixelsToRead = (readout->width-readout->left)*(readout->height-readout->top);
            nPixelsToRead = (readout->width)*(readout->height);
            success = mainWindow->sxpress->GetImage(readout, image_data, nPixelsToRead);
            if (! success) {
                sprintf(Message, "*** WARNING - Error reading out image\n");
                mainWindow->StatusPrint(Message);
                ShowImageProgress(nullptr, 0);
                return false;
            }
            ShowImageProgress(nullptr, 0);
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
//            if (Light) {
//                ShowImageProgress("Downloading - Light Frame", 0);
//            } else {
//                ShowImageProgress("Downloading - Dark Frame", 0);
//            }
            RunMainIteration(0.5);
            nBytesToRead = readout->height * readout->width * 2;
            success = mainWindow->asiCamera->GetImage(image_data, nBytesToRead);
            if (! success) {
                sprintf(Message, "*** WARNING - Error reading out image\n");
                mainWindow->StatusPrint(Message);
                ShowImageProgress(nullptr, 0);
                return false;
            }
            ShowImageProgress(nullptr, 0);
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            nBytesToRead = readout->height * readout->width * 2;
            success = mainWindow->asiCamera->GetImage(image_data, nBytesToRead);
            if (! success) {
                sprintf(Message, "*** WARNING - Error reading out image\n");
                mainWindow->StatusPrint(Message);
                ShowImageProgress(nullptr, 0);
                return false;
            }
            break;
    }

    return true;

}


bool snapImaging(CCD *ccd, StartExposureParams2 *expose, StartReadoutParams *readout, IMAGE *Image) {

    bool success, done;
    unsigned short *image_data;
    char Message[120], buffer[80];
    double ccd_temp;
    bool ShowedImageProgress=false;
    char FrameName[3][20] = { "Bias", "Dark", "Light" };
    FRAME *framePtr[3];

    ImageInProgress = true;
    DontUpdate = true;

    framePtr[0] = &Image->bias_frame;
    framePtr[1] = &Image->dark_frame;
    framePtr[2] = &Image->light_frame;

    // Loop through all possible frame types to take (0 - bias, 1 - dark, 2 - light)

    for (int iFrameType = 0; iFrameType < 3; iFrameType++) {

        // Is this frame needed?

        if (Image->DoFrame[iFrameType]) {

            // Set exposure time (in 100ths of second)

            done = false;
            expose->exposureTime = ulong(framePtr[iFrameType]->exposure*100);
            if (expose->exposureTime < ulong(ccd->MinExposure*100)) {
                sprintf(Message, "*** Warning - Invalid exposure time: %lf in snapImaging,\n"
                                 "              no exposure taken.\n", expose->exposureTime/100.0);
                mainWindow->StatusPrint(Message);
                DontUpdate = false;
                ImageInProgress = false;
                return false;
            }

            // Get current ccd temperature

            ccd_temp = -999;
            success = GetCCDTemperature(ccd, &ccd_temp);
            if (!success) {
                mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, "
                                        "aborting exposure...\n");
                DontUpdate = false;
                ImageInProgress = false;
                return false;
            }
            framePtr[iFrameType]->CCDTemp = ccd_temp;

            // Get current air temperature

            double airTemp=-999.0;
            if (! DontUseFocuser) {
                if (! doFocuserGetTemperature(&airTemp)) {
                    mainWindow->StatusPrint("*** Warning - Can't get air temperture from focuser, "
                                            "aborting exposure...");
                    int answer = yesNoDialog->ShowTheDialog("Want to stop using focuser & continue?");
                    if (answer != YES) {
                        DontUpdate = false;
                        ImageInProgress = false;
                        return false;
                    }
                    airTemp = -999.0;
                    DontUseFocuser = true;
                }
            }
            framePtr[iFrameType]->AirTemp = airTemp;

            // Get current focuser position

            int focusPosition=-999;
            if (! DontUseFocuser) {
                if (! doFocuserGetPosition(&focusPosition)) {
                    mainWindow->StatusPrint("*** Warning - Can't get focuser position, "
                                            "aborting exposure...");
                    DontUpdate = false;
                    ImageInProgress = false;
                    return false;
                }
            }
            framePtr[iFrameType]->focusPosition = focusPosition;

            // Tell user starting exposure

            sprintf(Message, "Exposing %s", FrameName[iFrameType]);
            mainWindow->StatusPrint(Message);
            sprintf(Message, "Starting %f sec. %s frame...\n",
                    expose->exposureTime/100.0, FrameName[iFrameType]);
            mainWindow->StatusPrint(Message);
            usleep(500000);

            // Set shutter state

            if (iFrameType < 2) {
                expose->openShutter = 2;
                ImagingShutterClosed = true;
            }
            else {
                expose->openShutter = 1;
                ImagingShutterClosed = false;
            }

            // Start exposure

            time(&framePtr[iFrameType]->time);
            success = StartExposure(ccd, expose, readout);
            if (!success) {
                sprintf(Message, "*** Warning - Error starting %s frame (snapImaging)\n",
                        FrameName[iFrameType]);
                mainWindow->StatusPrint(Message);
                ImageInProgress = false;
                DontUpdate = false;
                return false;
            }

            // Wait to start waiting

            ShowedImageProgress = false;
            if (expose->exposureTime > 100) {
                sprintf(Message, "*** DEBUG - Starting to wait for long exposure.");
                mainWindow->StatusPrint(Message);
                sprintf(Message, "Exposing - %s Frame", FrameName[iFrameType]);
                ShowImageProgress(Message, 0);
                ShowedImageProgress = true;
                for (int i = 0; i < int(expose->exposureTime); i += 100) {
                    ShowImageProgress(Message, int(100.0*i/expose->exposureTime));
                    sprintf(buffer, "Expose: %4.1f%%", 100.0*i / expose->exposureTime);
                    mainWindow->SetCCDStatusText(buffer);
                    done = QueryCCDExposureStatus(ccd, expose);
                    usleep(1000000);
                    if (progressDialog->CancelRequested) {
                        mainWindow->StatusPrint("*** INFO - Canceling acquisition on user's request\n");
                        ShowImageProgress(nullptr, 0);
                        EndCCDExposure(ccd, expose);  // dont digitize
                        ImageInProgress = false;
                        DontUpdate = false;
                        return false;
                    }
                }
            } else
                usleep(int(expose->exposureTime * 10000));

            /* wait for exposure to complete */

            sprintf(Message, "*** DEBUG - Actually waiting for exposure.");
            mainWindow->StatusPrint(Message);
            for (int i = 0; i < 100; ++i) {
                done = QueryCCDExposureStatus(ccd, expose);
                if (done) {
                    EndCCDExposure(ccd, expose);  // digitize
                    break;
                }
                usleep(100000);
                if (progressDialog->CancelRequested) {
                    mainWindow->StatusPrint("*** INFO - Canceling acquisition on user's request\n");
                    if (ShowedImageProgress)
                        ShowImageProgress(nullptr, 0);
                    EndCCDExposure(ccd, expose);  // digitize
                    ImageInProgress = false;
                    DontUpdate = false;
                    return false;
                }
            }
            if (! done) {
                sprintf(Message, "*** Warning - %s frame exposure didn't finish...\n", FrameName[iFrameType]);
                mainWindow->StatusPrint(Message);
                ImageInProgress = false;
                DontUpdate = false;
                if (ShowedImageProgress)
                    ShowImageProgress(nullptr, 0);
                return false;
            } else {
                sprintf(Message, "*** Info - %s frame exposure finished...\n", FrameName[iFrameType]);
                mainWindow->StatusPrint(Message);
            }
            if (ShowedImageProgress)
                ShowImageProgress(nullptr, 0);

            /* Readout frame */

            image_data = framePtr[iFrameType]->frame;
            memset(image_data, 0, readout->height*readout->width * 2);
            ImagingDownloadInProgress = true;
            sprintf(buffer, "Reading %s", FrameName[iFrameType]);
            mainWindow->SetCCDStatusText(buffer);
            mainWindow->StatusPrint(buffer);
            usleep(500000);
            sprintf(Message, "*** DEBUG - Calling GetImage...\n");
            mainWindow->StatusPrint(Message);
            success = GetImage(ccd, readout, ! ImagingShutterClosed, image_data);
            sprintf(Message, "*** DEBUG - Returned from GetImage...\n");
            mainWindow->StatusPrint(Message);
            if (!success) {
                sprintf(Message, "*** WARNING - Error reading out %s frame\n", FrameName[iFrameType]);
                mainWindow->StatusPrint(Message);
                ImagingDownloadInProgress = false;
                ImageInProgress = false;
                DontUpdate = false;
                return false;
            }
            ImagingDownloadInProgress = false;

            sprintf(Message, "%s frame: \n", FrameName[iFrameType]);
            mainWindow->StatusPrint(Message);
            print_stats(framePtr[iFrameType]->frame, readout->width, readout->height);
            framePtr[iFrameType]->active = true;
            framePtr[iFrameType]->whichCCD = expose->ccd;
            framePtr[iFrameType]->binning = readout->readoutMode;
            framePtr[iFrameType]->x = readout->left;
            framePtr[iFrameType]->y = readout->top;
            framePtr[iFrameType]->w = readout->width;
            framePtr[iFrameType]->h = readout->height;
            framePtr[iFrameType]->exposure = expose->exposureTime/100.0;
        }
    }

    DontUpdate = false;
    ImageInProgress = false;

    return true;
}


/*
bool snapTracking(CCD *ccd, StartExposureParams2 *expose, StartReadoutParams *readout, IMAGE *Image) {

    int success, done;
    unsigned int i;
    unsigned short *image_data;
    char Message[120];
    double ccd_temp;
    bool ShowedImageProgress=false;

    if (expose->exposureTime <= 0) {
        sprintf(Message, "*** Warning - Invalid exposure time: %d in snapTracking,\n"
            "              no exposure taken.\n", expose->exposureTime);
        mainWindow->StatusPrint(Message);
        return false;
    }

    //
    * take a dark if needed


    DontUpdate = true;

    // Get current temp of dark frame

    if (! Image->lightOnly) {
        success = GetCCDTemperature(ccd, &ccd_temp);
        if (! success) {
            mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure (tracking)...\n");
            return false;
        }
        Image->dark_frame.temp = ((double) ccd_temp);

        usleep(500000);

        expose->openShutter = 2;
        time(&Image->dark_frame.time);
        ImagingShutterClosed = true;
        success = StartExposure(ccd, expose, readout);
        if (! success) {
            mainWindow->StatusPrint("*** WARNING - Error starting dark frame (tracking)...\n");
            return false;
        }

        // Wait to start waiting

        if (expose->exposureTime > 100) {
            for (i = 0; i < expose->exposureTime; i += 20) {
                usleep(200000);
            }
        } else
            usleep(expose->exposureTime*10000);

        // wait for exposure to complete

        for (i = 0; i < 1000; ++i) {
            done = QueryCCDExposureStatus(ccd, expose);
            if (done) {
                EndCCDExposure(ccd, expose, true);  // digitize
                break;
            }
            usleep(50000);
        }
        if (i == 1000) {
            mainWindow->StatusPrint("*** WARNING - Dark exposure didn't finish (tracking)...\n");
            return false;
        }

        // Readout dark frame

        image_data = Image->dark_frame.frame;
        memset(image_data, 0 ,readout->height*readout->width*2);
        usleep(500000);
        success = GetImage(ccd, readout, false, image_data);
        if (! success) {
            mainWindow->StatusPrint("*** WARNING - Error reading out 'dark' of image (tracking)\n");
            return false;
        }

        Image->dark_frame.active = true;
        Image->dark_frame.whichCCD = expose->ccd;
        Image->dark_frame.binning = readout->readoutMode;
        Image->dark_frame.x = readout->left;
        Image->dark_frame.y = readout->top;
        Image->dark_frame.w = readout->width;
        Image->dark_frame.h = readout->height;
        Image->dark_frame.exposure = ((double) (expose->exposureTime/100.0));
    }

    //
    * take a light frame if required


    if (! Image->darkOnly) {

        // Get current temp of light frame

        success = GetCCDTemperature(ccd, &ccd_temp);
        if (! success) {
            mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure (tracking)...\n");
            return false;
        }
        Image->light_frame.temp = ((double) ccd_temp);

        usleep(500000);
        time(&Image->light_frame.time);
        expose->openShutter = 1;
        success = StartExposure(ccd, expose, readout);
        if (! success) {
            mainWindow->StatusPrint("*** WARNING - Error starting light frame (tracking)...\n");
            return false;
        }

        // Wait to start waiting

        if (expose->exposureTime > 100) {
            for (i = 0; i < expose->exposureTime; i += 20) {
                usleep(200000);
            }
        } else
            usleep(expose->exposureTime*10000);

        // wait for exposure to complete

        for (i = 0; i < 1000; ++i) {
            done = QueryCCDExposureStatus(ccd, expose);
            if (done) {
                EndCCDExposure(ccd, expose, true);  // digitize
                break;
            }
            usleep(50000);
        }
        if (i >= 1000) {
            mainWindow->StatusPrint("*** WARNING - Light exposure didn't finish (tracking)...\n");
            return false;
        }

        // Readout light frame

        image_data = Image->light_frame.frame;
        memset(image_data, 0, readout->height*readout->width*2);
        usleep(500000);
        success = GetImage(ccd, readout, true, image_data);
        if (! success) {
            sprintf(Message, "*** WARNING - Error reading out image (tracking)\n");
            return false;
        }

        Image->light_frame.exposure = ((double) (expose->exposureTime/100.0));

        // update image parameters and return

        Image->light_frame.active = true;
        Image->light_frame.whichCCD = expose->ccd;
        Image->light_frame.binning = readout->readoutMode;
        Image->light_frame.x = readout->left;
        Image->light_frame.y = readout->top;
        Image->light_frame.w = readout->width;
        Image->light_frame.h = readout->height;
        Image->light_frame.exposure = ((double) (expose->exposureTime/100.0));
    }

    return true;
}
*/



void freeImageBuffers(CCD *ccd) {

    //  if (ccd->Image.light_frame.frame != NULL)
    free(ccd->Image.light_frame.frame);
    if (ccd->Image.dark_frame.frame != nullptr)
        free(ccd->Image.dark_frame.frame);

    if (ccd->FlatImage.light_frame.frame != nullptr)
        free(ccd->FlatImage.light_frame.frame);
    if (ccd->FlatImage.dark_frame.frame != nullptr)
        free(ccd->FlatImage.dark_frame.frame);

    return;
}

/*
// gint updateImageDisplay(gpointer data)
// {
//   fd_set read_fds;

//   FD_ZERO(&read_fds);
//   FD_SET(0, &read_fds);
//   FD_SET(ConnectionNumber(x_info.display), &read_fds);
//   select(32, &read_fds, NULL, NULL, NULL);
//   if (FD_ISSET(ConnectionNumber(x_info.display), &read_fds)) {

    //    XEvent ev;
        if (XCheckWindowEvent(x_info.display, x_info.window, 0, &ev)) {
      XNextEvent(x_info.display, &ev);
      if (ev.type==Expose) {
      if (ev.xexpose.count == 0 && x_info.image != NULL) {

// 	  Imlib_paste_image(x_info.im, x_info.image, x_info.window,
// 			    0, 0, x_info.image->rgb_width,
// 			    x_info.image->rgb_height);
// 	  XFlush(x_info.display);

      //	}
      }
      }
//    }
//   return true;
// }
*/


bool readDark(char *Dir, DARK_FRAME_METHODS method, IMAGE *Image) {

    char Comment[160], Message[160];
    char fileName[160];
    int anynull, status, nfound;
    double nullval;
    long naxes[2], fpixel, npixels;
    fitsfile *fptr;
    FRAME *darkFrame, *lightFrame;

    darkFrame = &Image->dark_frame;
    lightFrame = &Image->light_frame;
    darkFrame->active = false;

    // Form compatible file name and open it

    if (method == DARK_FRAME_METHODS::STANDARD) {
        if (Image->light_frame.exposure >= 10.0) {
            sprintf(fileName, "%s/Dark%s_%d.fits",
                    Dir, binningString[Image->light_frame.binning],
                    int(Image->light_frame.exposure));
        } else {
            sprintf(fileName, "%s/Dark%s_%dms.fits",
                    Dir, binningString[Image->light_frame.binning],
                    int(Image->light_frame.exposure*1000.0));
        }
    } else {
        sprintf(fileName, "%s/Dark%s.fits", Dir, binningString[Image->light_frame.binning]);
    }

    // Open fits file for reading

    status = 0;
    //    if (fits_open_file(&fptr, fileName, READONLY, &status)) {
    if (ffopen(&fptr, fileName, READONLY, &status)) {
        ShowFitsError();
        return false;
    }

    // get image keywords

    if (fits_read_keys_lng(fptr, "NAXIS", 1, 2, naxes, &nfound, &status)) {
        ShowFitsError();
        return false;
    }
    npixels = naxes[0]*naxes[1];
    darkFrame->w = int(naxes[0]);
    darkFrame->h = int(naxes[1]);

    if ((darkFrame->w != lightFrame->w) ||
        (darkFrame->h != lightFrame->h)) {
        sprintf(Message, "*** Warning - Light (%d,%d) & Dark (%d,%d) sizes"
                         " not compatible, aborting...\n",
                lightFrame->w, lightFrame->h, darkFrame->w, darkFrame->h);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TDOUBLE, "EXPOSURE", &darkFrame->exposure, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TDOUBLE, "CCDTEMP", &darkFrame->CCDTemp, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (fabs(darkFrame->CCDTemp-lightFrame->CCDTemp) > MAXTEMPDIFF) {
        sprintf(Message, "*** Warning - Temp diff between light and dark frames"
                         " too big: %f %f\n", lightFrame->CCDTemp, darkFrame->CCDTemp);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TDOUBLE, "AIRTEMP", &darkFrame->AirTemp, Comment, &status)) {
        ShowFitsError();
        darkFrame->AirTemp = -999.0;
        mainWindow->StatusPrint("*** Warning dark fits has no AIRTEMP keyword.");
    }

    status = 0;
    if (fits_read_key(fptr, TINT, "FOCUSPOS", &darkFrame->focusPosition, Comment, &status)) {
        ShowFitsError();
        darkFrame->focusPosition = -999.0;
        mainWindow->StatusPrint("*** Warning dark fits has no FOCUSPOS keyword.");
    }

    status = 0;
    if (fits_read_key(fptr, TINT, "STARTX", &darkFrame->x, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }
    if (fits_read_key(fptr, TINT, "STARTY", &darkFrame->y, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if ((darkFrame->x != lightFrame->x) ||
        (darkFrame->y != lightFrame->y)) {
        sprintf(Message, "*** Warning - Light (%d,%d) & Dark (%d,%d) start"
                         " positions not compatible, aborting...\n",
                lightFrame->x, lightFrame->y, darkFrame->x, darkFrame->y);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TINT, "BINNING", &darkFrame->binning, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (darkFrame->binning != lightFrame->binning) {
        sprintf(Message, "*** Warning - Light (%d) & Dark (%d) binning"
                         " not the same, aborting...\n",
                lightFrame->binning, darkFrame->binning);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TINT, "WHICHCCD", &darkFrame->whichCCD, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (darkFrame->whichCCD != lightFrame->whichCCD) {
        sprintf(Message, "*** Warning - Light (%d) & Dark (%d) whichCCD"
                         " not the same, aborting...\n",
                lightFrame->whichCCD, darkFrame->whichCCD);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    // Allocate memory for image

    if (darkFrame->frame == nullptr)
        darkFrame->frame = (ushort *) malloc(size_t(npixels)*sizeof(ushort));

    // read in image

    fpixel = 1;
    nullval = 0;
    if (fits_read_img(fptr, TUSHORT, fpixel, npixels, &nullval,
                      darkFrame->frame, &anynull, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }


    fits_close_file(fptr, &status);
    darkFrame->active = true;

    return true;
}

bool readFlat(char *Dir, CCD *ccd) {

    char Comment[160], fileName[160];
    char Message[320];
    int anynull, status, nfound;
    double nullval;
    long naxes[2], fpixel, npixels;
    fitsfile *fptr;
    FRAME *flatFrame, *lightFrame;
    FILE *fptr_check;

    flatFrame = &ccd->FlatImage.light_frame;
    lightFrame = &ccd->Image.light_frame;

    flatFrame->active = false;

    // Open fits file for reading

    sprintf (fileName, "%s/Flat%s%c.fits", Dir,
            binningString[ccd->Image.light_frame.binning],
            ccd->Image.Filter[0]);

    fptr_check = fopen(fileName, "r");
    if (fptr_check == nullptr) {
        sprintf(Message, "*** WARNING - Can't find flat file: %s\n", fileName);
        mainWindow->StatusPrint(Message);
        return false;
    } else {
        fclose(fptr_check);
    }

    status = 0;
    if (ffopen(&fptr, fileName, READONLY, &status)) {
        sprintf(Message, "*** Warning - Can't open fits file: %s\n", fileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // get image size keywords

    if (fits_read_keys_lng(fptr, "NAXIS", 1, 2, naxes, &nfound, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }
    npixels = naxes[0]*naxes[1];
    flatFrame->w = int(naxes[0]);
    flatFrame->h = int(naxes[1]);

    if ((flatFrame->w != lightFrame->w)) {
        sprintf(Message, "*** Warning - Light (%d,%d) & Flat (%d,%d) sizes"
                         " not compatible, aborting...\n",
                lightFrame->w, lightFrame->h, flatFrame->w, flatFrame->h);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    // get some keywords

    if (fits_read_key(fptr, TDOUBLE, "EXPOSURE", &flatFrame->exposure, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TSTRING, "OBJECT", ccd->FlatImage.ObjectName, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TINT, "STARTX", &flatFrame->x, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }
    if (fits_read_key(fptr, TINT, "STARTY", &flatFrame->y, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if ((flatFrame->x != lightFrame->x) ||
        (flatFrame->y != lightFrame->y)) {
        sprintf(Message, "*** Warning - Light (%d,%d) & Flat (%d,%d) start"
                         " positions not compatible, aborting...\n",
                lightFrame->x, lightFrame->y, flatFrame->x, flatFrame->y);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TINT, "BINNING", &flatFrame->binning, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (flatFrame->binning != lightFrame->binning) {
        sprintf(Message, "*** Warning - Light (%d) & Flat (%d) binning"
                         " not the same, aborting...\n",
                lightFrame->binning, flatFrame->binning);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    if (fits_read_key(fptr, TINT, "WHICHCCD", &flatFrame->whichCCD, Comment, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    if (flatFrame->whichCCD != lightFrame->whichCCD) {
        sprintf(Message, "*** Warning - Light (%d) & Flat (%d) whichCCD"
                         " not the same, aborting...\n",
                lightFrame->whichCCD, flatFrame->whichCCD);
        mainWindow->StatusPrint(Message);
        fits_close_file(fptr, &status);
        return false;
    }

    // Allocate memory for image

    if (flatFrame->frame == nullptr)
        flatFrame->frame = (ushort *) malloc(size_t(npixels)*sizeof(ushort));

    // read in image

    fpixel = 1;
    nullval = 0;
    if (fits_read_img(fptr, TUSHORT, fpixel, npixels, &nullval,
                      flatFrame->frame, &anynull, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }

    fits_close_file(fptr, &status);
    flatFrame->active = true;
    strncpy(ccd->FlatImage.FileName, fileName, sizeof(ccd->FlatImage.FileName)-1);

    return true;
}


void ShowFitsError(void) {

    char buffer[80], Message[160];
    fits_read_errmsg(buffer);
    if (strlen(buffer) > 0) {
        sprintf(Message, "*** FITS Error - %s\n", buffer);
        mainWindow->StatusPrint(Message);        // print error report
    }
}


bool readLight(char *fileName, IMAGE *Image) {

    char Comment[160], buffer[160], Message[320];
    int anynull, status, nfound, nItems, hours, degs, mins;
    double nullval, secs;
    long naxes[2], fpixel, npixels;
    fitsfile *fptr;
    FRAME *lightFrame;
    OBJECT objectInfo;
    bool success;

    // Open fits file for reading

    status = 0;
    if (ffopen(&fptr, fileName, READONLY, &status)) {
        ShowFitsError();
        return false;
    }

    // get image size keywords

    lightFrame = &Image->light_frame;
    naxes[0] = naxes[1] = 0;
    if (fits_read_keys_lng(fptr, "NAXIS", 1, 2, naxes, &nfound, &status)) {
        ShowFitsError();
        fits_close_file(fptr, &status);
        return false;
    }
    npixels = naxes[0]*naxes[1];

    if (npixels <= 0) { // if NAXIS not found, try Image Width, etc.
        if (fits_read_key_lng(fptr, "ImageWidth", &naxes[0], Comment, &status)) {
            ShowFitsError();
            fits_close_file(fptr, &status);
            return false;
        }
        if (fits_read_key_lng(fptr, "ImageHeight", &naxes[1], Comment, &status)) {
            ShowFitsError();
            fits_close_file(fptr, &status);
            return false;
        }
        npixels = naxes[0]*naxes[1];
        if (npixels <= 0) {
            mainWindow->StatusPrint("*** Warning - Invalid size of image...\n");
            fits_close_file(fptr, &status);
            return false;
        }
    }

    // (Re)Allocate memory for image

    lightFrame->frame = (ushort *) malloc(size_t(npixels)*sizeof(ushort));

    // read in image

    fpixel = 1;
    nullval = 0;

    if ((naxes[0] == 752) && (naxes[1] == 580)) { // BIG clug to handle MX916 images
        if (fits_read_img(fptr, TSHORT, fpixel, npixels, &nullval,
                          lightFrame->frame, &anynull, &status)) {
            ShowFitsError();
            fits_close_file(fptr, &status);
            return false;
        }
    } else {
        if (fits_read_img(fptr, TUSHORT, fpixel, npixels, &nullval,
                          lightFrame->frame, &anynull, &status)) {
            ShowFitsError();
            fits_close_file(fptr, &status);
            return false;
        }
    }

    // get some keywords

    if (fits_read_key(fptr, TINT, "DISPAXIS", &Image->DispAxis, Comment, &status)) {
        Image->DispAxis = 0;  // Not a spectra
    }

    status = 0;
    if (fits_read_key(fptr, TDOUBLE, "EXPOSURE", &lightFrame->exposure,
                      Comment, &status)) {
        status = 0;
        if (fits_read_key(fptr, TDOUBLE, "EXPTIME", &lightFrame->exposure,
                          Comment, &status)) {
            ShowFitsError();
            fits_close_file(fptr, &status);
            return false;
        }
    }

    status = 0;
    if (fits_read_key(fptr, TDOUBLE, "CCDTEMP", &lightFrame->CCDTemp, Comment, &status)) {
        status = 0;
        if (fits_read_key(fptr, TDOUBLE, "CCD-TEMP", &lightFrame->CCDTemp, Comment, &status)) {
            ShowFitsError();
            lightFrame->CCDTemp = -999.0;  /// No ccd temperature available?
            //		  fits_close_file(fptr, &status);
            //		  return false;
        }
    }

    status = 0;
    if (fits_read_key(fptr, TDOUBLE, "AIRTEMP", &lightFrame->AirTemp, Comment, &status)) {
        ShowFitsError();
        lightFrame->AirTemp = -999.0;
        mainWindow->StatusPrint("*** Warning fits has no AIRTEMP keyword.");
    }

    status = 0;
    if (fits_read_key(fptr, TINT, "FOCUSPOS", &lightFrame->focusPosition, Comment, &status)) {
        ShowFitsError();
        lightFrame->focusPosition = -999.0;
        mainWindow->StatusPrint("*** Warning fits has no FOCUSPOS keyword.");
    }

    status = 0;
    if (fits_read_key(fptr, TDOUBLE, "GAIN", &ccd->gain, Comment, &status)) {
        ShowFitsError();
        ccd->gain = DEFAULTU8300GAIN;
        sprintf(Message, "*** Warning fits has no GAIN keyword, setting gain to %5.2f e-'s/ADC", DEFAULTU8300GAIN);
        mainWindow->StatusPrint(Message);
    }
    if (ccd->gain <= 0.0) ccd->gain = DEFAULTU8300GAIN;

    status = 0;
    if (fits_read_key(fptr, TDOUBLE, "RDNOISE", &ccd->readNoise, Comment, &status)) {
        ShowFitsError();
        ccd->readNoise = DEFAULTU8300READNOISE;
        sprintf(Message, "*** Warning fits has no RDNOISE keyword, setting read noise to %5.2f e-s", DEFAULTU8300READNOISE);
        mainWindow->StatusPrint(Message);
    }
    if (ccd->readNoise <= 0.0) ccd->readNoise = DEFAULTU8300READNOISE;

    if (fits_read_key(fptr, TSTRING, "OBJECT", &Image->ObjectName,
                      Comment, &status)) {
        ShowFitsError();
        strncpy(Image->ObjectName, "unknown", sizeof(Image->ObjectName)-1);
    }

    // Kludge to fix MR Cyg -> MRCyg  ALS 2025-09-13

    if (strncmp(Image->ObjectName, "MR Cyg", sizeof(Image->ObjectName)) == 0) {
        strncpy(Image->ObjectName, "MRCyg", sizeof(Image->ObjectName));
    }
    if (strcmp(Image->ObjectName, "unknown") == 0) {
        if (fits_read_key(fptr, TSTRING, "RA", buffer, Comment, &status)) {
            ShowFitsError();
            Image->plateSolution.InitFieldCenterRA = 0.0;
        } else {
            nItems = sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
            if (nItems != 3) {
                sprintf(Message, "*** Warning - Bad RA format in fits file: %s\n", buffer);
                mainWindow->StatusPrint(Message);
                Image->plateSolution.InitFieldCenterRA = 0.0;
            } else {
                ConvertHMStoRA(hours, mins, secs, &Image->plateSolution.InitFieldCenterRA);
            }
        }
        if (fits_read_key(fptr, TSTRING, "DEC", buffer, Comment, &status)) {
            ShowFitsError();
            Image->plateSolution.InitFieldCenterDEC = 0.0;
        } else {
            nItems = sscanf(buffer, "%d:%d:%lf", &degs, &mins, &secs);
            if (nItems != 3) {
                sprintf(Message, "*** Warning - Bad DEC format in fits file: %s\n", buffer);
                mainWindow->StatusPrint(Message);
                Image->plateSolution.InitFieldCenterDEC = 0.0;
            } else {
                ConvertDMStoDEC(degs, mins, secs, &Image->plateSolution.InitFieldCenterDEC);
            }
        }
    } else {
        success = GetObjectInfo(Image->ObjectName, &objectInfo);
        if (success) {
            sscanf(objectInfo.ra, "%d:%d:%lf", &hours, &mins, &secs);
            //		  ConvertHMStoRA(hours, mins, secs, &Image->plateSolution.InitFieldCenterRA);
            sscanf(objectInfo.dec, "%d:%d:%lf", &degs, &mins, &secs);
            //		  ConvertDMStoDEC(degs, mins, secs, &Image->plateSolution.InitFieldCenterDEC);
        }
    }

    if (fits_read_key(fptr, TSTRING, "OBSERVAT", &ObsSettings.name,
                      Comment, &status)) {
        ShowFitsError();
        //strncpy(ObsSettings.name, sizeof(ObsSettings.name)-1, "none");
    }

    if (fits_read_key(fptr, TSTRING, "FILTER", &Image->Filter,
                      Comment, &status)) {
        ShowFitsError();
        strncpy(Image->Filter, "n", sizeof(Image->Filter));
    }

    if (fits_read_key(fptr, TSTRING, "OBSERVER", &ObsSettings.Observer,
                      Comment, &status)) {
        ShowFitsError();
        //strncpy(ObsSettings.Observer, sizeof(ObsSettings.Observer)-1, "n");
    }

    if (fits_read_key(fptr, TSTRING, "PROJECT", &ObsSettings.Project,
                      Comment, &status)) {
        ShowFitsError();
        //strncpy(ObsSettings.Project, sizeof(ObsSettings.Project)-1, "n");
    }

    if (fits_read_key(fptr, TINT, "STARTX", &lightFrame->x,
                      Comment, &status)) {
        if (fits_read_key(fptr, TINT, "XORGSUBF", &lightFrame->x,
                          Comment, &status)) {
            ShowFitsError();
            lightFrame->x = 0;
        }
    }

    if (fits_read_key(fptr, TINT, "STARTY", &lightFrame->y,
                      Comment, &status)) {
        if (fits_read_key(fptr, TINT, "YORGSUBF", &lightFrame->y,
                          Comment, &status)) {
            ShowFitsError();
            lightFrame->y = 0;
        }
    }

    if (fits_read_key(fptr, TINT, "BINNING", &lightFrame->binning,
                      Comment, &status)) {
        if (fits_read_key(fptr, TINT, "XBINNING", &lightFrame->binning,
                          Comment, &status)) {
            ShowFitsError();
            lightFrame->binning = 0;
        }
    }

    if (fits_read_key(fptr, TSTRING, "UT", &lightFrame->UT,
                      Comment, &status)) {
        if (fits_read_key(fptr, TSTRING, "TIME-OBS", &lightFrame->UT,
                          Comment, &status)) {
            ShowFitsError();
            strncpy(lightFrame->UT, "", sizeof(lightFrame->UT)-1);
        }
    }

    if (fits_read_key(fptr, TSTRING, "DATE-OBS", &lightFrame->UTDATE,
                      Comment, &status)) {
        ShowFitsError();
        strncpy(lightFrame->UTDATE, "", sizeof(lightFrame->UTDATE)-1);
    }

    if (fits_read_key(fptr, TINT, "WHICHCCD", &lightFrame->whichCCD,
                      Comment, &status)) {
        ShowFitsError();
        lightFrame->whichCCD = 0;
    }

    // Get plate solution related keywords (astrometry)

    Image->plateSolution.status = 0;
    if (fits_read_key(fptr, TDOUBLE, "PLATERA", &Image->plateSolution.FieldCenterRA, Comment, &status)) {
        Image->plateSolution.FieldCenterRA = 0.0;
        Image->plateSolution.status = -4;
    }
    if (fits_read_key(fptr, TDOUBLE, "PLATEDEC", &Image->plateSolution.FieldCenterDEC, Comment, &status)) {
        Image->plateSolution.FieldCenterDEC = 0.0;
        Image->plateSolution.status = -4;
    }
    if (fits_read_key(fptr, TDOUBLE, "PLATEA", &Image->plateSolution.coeffs[0], Comment, &status)) {
        Image->plateSolution.coeffs[0] = 0.0;
        Image->plateSolution.status = -4;
    }
    if (fits_read_key(fptr, TDOUBLE, "PLATEB", &Image->plateSolution.coeffs[1], Comment, &status)) {
        Image->plateSolution.coeffs[1] = 0.0;
        Image->plateSolution.status = -4;
    }
    if (fits_read_key(fptr, TDOUBLE, "PLATEC", &Image->plateSolution.coeffs[2], Comment, &status)) {
        Image->plateSolution.coeffs[2] = 0.0;
        Image->plateSolution.status = -4;
    }
    if (fits_read_key(fptr, TDOUBLE, "PLATED", &Image->plateSolution.coeffs[3], Comment, &status)) {
        Image->plateSolution.coeffs[3] = 0.0;
        Image->plateSolution.status = -4;
    }
    if (fits_read_key(fptr, TDOUBLE, "PLATEE", &Image->plateSolution.coeffs[4], Comment, &status)) {
        Image->plateSolution.coeffs[4] = 0.0;
        Image->plateSolution.status = -4;
    }
    if (fits_read_key(fptr, TDOUBLE, "PLATEF", &Image->plateSolution.coeffs[5], Comment, &status)) {
        Image->plateSolution.coeffs[5] = 0.0;
        Image->plateSolution.status = -4;
    }

    if (Image->plateSolution.status != 0) {

    }

    lightFrame->w = int(naxes[0]);
    lightFrame->h = int(naxes[1]);
    lightFrame->active = true;
    strncpy(Image->FileName, fileName, sizeof(Image->FileName)-1);

    // Close the FITS file

    status = 0;
    if (fits_close_file(fptr, &status)) {
        ShowFitsError();
        strncpy(Image->FileName, "FITS error", sizeof(Image->FileName)-1);
        return true;
    }

    return true;
}


void CalcObsParms(double *AirMass, double *JD, double *HJD,
                  OBJECT *objectInfo, OBSSETTINGS *ObsSettings,
                  char *UTBuffer, char *UTDBuffer, double exposure) {

    double raHours, decDeg, decRad, latRad, xhours, haRad, haHours;
    double dayFrac, lst, secs;
    double r, d, TCorr;
    int hours, mins, deg, day, month, year;

    // get needed parameters

    sscanf(objectInfo->ra, "%2d:%2d:%lf", &hours, &mins, &secs);
    raHours = hours + mins/60.0 + secs/3600.0;
    r = raHours;
    //    raRad   = raHours *2.0*PI/24.0;
    sscanf(objectInfo->dec, "%3d:%2d:%lf", &deg, &mins, &secs);
    decDeg = deg + mins/60.0 + secs/360.0;
    d = decDeg;
    decRad = decDeg *2.0*PI/360.0;
    sscanf(UTBuffer,"%2d:%2d:%lf", &hours, &mins, &secs);
    xhours = hours + mins/60.0 + (secs+exposure/2.0)/3600.0;
    dayFrac = xhours/24.0;
    sscanf(UTDBuffer, "%4d-%2d-%2d", &year, &month, &day);
    latRad = ObsSettings->latitude * 2.0*PI/360.0;

    // Compute geocentric Julian Day

    *JD = JulDay(day, dayFrac, month, year);

    // Compute local sidereal time

    lst = LocalSiderealTime(*JD, ObsSettings->longitude);

    // Compute hour angle

    haHours = lst - raHours;
    haRad = haHours * 2.0*PI/24.0;

    // Compute air mass

    *AirMass = 1.0/(sin(latRad)*sin(decRad)+cos(latRad)*cos(decRad)*cos(haRad));

    // Compute heliocenteric Julian day

    ConvertJDtoHJD(r, d, *JD, &TCorr, HJD);

    return;
}



double JulDay(int IDay, double RFrac, int IMon, int IYear) {

    double A, B, DJD;

    A = 10000.0*IYear + 100.0*IMon + IDay;
    if (IMon <= 2) {
        IMon += 12;
        IYear--;
    }
    if (A <= 15821004.1) {
        B = -2 + int(IYear+4716)/4 - 1179;
    } else {
        B = int(IYear/400) - int(IYear/100) + int(IYear/4);
    }
    A = 365.0 * IYear - 679004.0;
    DJD = A + B + int(30.6001*(IMon+1)) + IDay + RFrac;
    DJD += 2400000.5;

    return DJD;
}

double LocalSiderealTime(double JD, double longitude) {

    long int JD0;
    double UT, LMST;
    double T, GMST;

    JD0 = int(JD);
    UT = (JD - JD0 - 0.5) * 24.0;
    T = (JD0 - 2451544.5)/36525.0;
    GMST = 6.697374558 + 1.0027379093*UT +
           (8640184.812866+(0.093104-6.2e-6*T)*T)*T/3600.0;
    LMST = GMST - longitude/15.0;
    if (LMST < 0.0) LMST += 24.0;
    if (LMST >= 24.0) LMST -= 24.0;
    return LMST;
}

void Sun(double JD, double *SunLong, double *RSN) {

    //	For the date given by IDay,RFrac,IMon,IYear, compute the
    // Ecliptic Longitude of the sun (radians) and the distance from
    //        the earth to the sun (AU).

    //	COMMON/MoonDat/LongSun, LongMoon, LatMoon, MoonMD, MoonMS
    //            REAL*8 LongSun, LongMoon, LatMoon, MoonMD, MoonMS

    double RRad, T, T2, A, B, LS, MS;
    double A1, B1, C1, D1, E1, H1, DL, DR, LSN;
    double RPi2;
    double MA, S, EA, NU;

    RRad = 1.745329252E-2;
    //   JD = DaysSince( JD);
    T = JD/36525.;
    T2 = T*T;
    A = 1.000021359E2 * T;
    B = 360.0 * (A - floor(A));
    LS = 2.7969668E2 + 3.025E-4 * T2 + B;
    A = 9.999736042E1 * T;
    B = 360.0 * (A - floor(A));
    MS = 3.5847583E2-(1.5E-4 + 3.3E-6*T)*T2+B;
    S = 1.675104E-2 - 4.18E-5*T - 1.26E-7*T2;
    MA = RRad*MS;
    Anomaly(MA, S, &NU, &EA);
    A = 6.255209472E1*T;
    B = 360.0 * (A - floor(A));
    A1 = (153.23+B)*RRad;
    A = 1.251041894E2*T;
    B = 360.0 * (A - floor(A));
    B1 = (216.57+B)*RRad;
    A = 9.156766028E1*T;
    B = 360.0 * (A - floor(A));
    C1 = (312.69+B)*RRad;
    A = 1.236853095E3*T;
    B = 360.0 * (A - floor(A));
    D1 = (350.74-1.44E-3*T2+B)*RRad;
    E1 = (231.19+20.2*T)*RRad;
    A = 1.831353208E2*T;
    B = 360.0 * (A - floor(A));
    H1 = (353.4+B)*RRad;
    DL = 1.34E-3*cos(A1) + 1.54E-3*cos(B1) +
         2E-3*cos(C1) + 1.79E-3*sin(D1) +
         1.78E-3*sin(E1);
    DR = 5.43E-6*sin(A1) + 1.575E-5*sin(B1) +
         1.627E-5*sin(C1) + 3.076E-5*cos(D1) +
         9.27E-6*sin(H1);
    LSN = NU + (LS-MS+DL)*RRad;
    RPi2 = 6.283185308;
    *RSN = 1.0000002*(1.-S*cos(EA))+DR;
    while (LSN < 0.0) {
        LSN += RPi2;
    }
    while (LSN > RPi2) {
        LSN -= RPi2;
    }
    *SunLong = LSN;
}


void Anomaly(double MA, double S, double *NU, double *EA) {

    // Given the mean anomaly (MA) and the eccentricity (S <1),
    // this routine computes the true anomaly (NU) and
    // the eccentric anomaly (EA).  All angles in RADIANS

    double APi2, RM, DLA, TNU2;

    APi2 = 6.283185308;
    RM = MA - APi2 * floor(MA/APi2);
    *EA = RM;

    do {
        DLA = *EA - (S*sin(*EA))-RM;
        if (fabs(DLA) < 1.0e-6)
            break;
        DLA = DLA/(1.-(S*cos(*EA)));
        *EA -=  DLA;
    } while (true);

    TNU2 = sqrt( (1.+S)/(1.-S))*tan(*EA/2.);
    *NU = 2.*atan(TNU2);
}


void ShowImageProgress(const char *Label, int percent) {

    static bool Shown = false;

    if (progressDialog == nullptr) {
        progressDialog = new ProgressDialog();
        Shown = false;
    }

    if (Label == nullptr) {
        progressDialog->HideTheDialog();
        Shown = false;
        return;
    } else {
        if (percent == 0) {
            progressDialog->SetProgressLabelText(Label);
        }
        progressDialog->SetProgressBarValue(percent);
    }
    if (! Shown) {
        progressDialog->ShowTheDialog();
        Shown = true;
    }
}


void ShowGuidingProgress(char *Label, int percent) {

    static int Shown=false;

    if (DontShowGuidingProgress)
        return;

    if (guidingProgressDialog == nullptr) {
        guidingProgressDialog = new GuidingProgressDialog();
        Shown = false;
    }

    if (Label == nullptr) {
        guidingProgressDialog->HideTheDialog();
    } else {
        if (percent == 0) {
            guidingProgressDialog->SetProgressLabelText(Label);
        }
        guidingProgressDialog->SetProgressBarValue(percent);
    }
    if (! Shown) {
        guidingProgressDialog->ShowTheDialog();
        Shown = true;
    }

}


void RunMainIteration(double seconds) {

    typedef std::chrono::high_resolution_clock Clock;
    typedef std::chrono::milliseconds milliseconds;
    Clock::time_point startTime;
    Clock::time_point curTime;
    milliseconds ms;
    int mSec = int(seconds*1000.0);

    if (seconds <= 0.01) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    } else {
        startTime = Clock::now();
        do {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            curTime = Clock::now();
            ms = std::chrono::duration_cast<milliseconds>(curTime - startTime);
        } while (ms.count() < mSec);
    }

    return;

}


void ConvertJDtoHJD(double ra, double dec, double jd, double *lt, double *hjd) {

    //  double	ra;    Right ascension of observation (hours)
    //  double	dec;   Declination of observation (degrees)
    //  double	jd;    Geocentric Julian date of observation
    //  double	lt;    Light travel time in seconds
    //  double	hjd;   Helocentric Julian Day

    double t, manom, lperi, oblq, eccen, tanom, slong, r, d, l, b, rsun;

    // JD is the geocentric Julian date.
    // T is the number of Julian centuries since J1900.

    t = (jd - 2415020.0) / 36525.0;

    // MANOM is the mean anomaly of the Earth's orbit (degrees)
    // LPERI is the mean longitude of perihelion (degrees)
    // OBLQ is the mean obliquity of the ecliptic (degrees)
    // ECCEN is the eccentricity of the Earth's orbit (dimensionless)

    manom = 358.47583 +
            t * (35999.04975 - t * (0.000150 + t * 0.000003));
    lperi = 101.22083 +
            t * (1.7191733 + t * (0.000453 + t * 0.000003));
    oblq = 23.452294 -
           t * (0.0130125 + t * (0.00000164 - t * 0.000000503));
    eccen = 0.01675104 - t * (0.00004180 + t * 0.000000126);

    // Convert to principle angles

    manom = fmod(manom,360.0);
    lperi = fmod(lperi,360.0);

    // Convert to radians

    r = ra * 2.0*PI/24.0;
    d = dec * 2.0*PI/360.0;
    manom = manom * 2.0*PI/360.0;
    lperi = lperi * 2.0*PI/360.0;
    oblq = oblq * 2.0*PI/360.0;

    // TANOM is the true anomaly (approximate formula) (radians)

    tanom = manom + (2 * eccen - 0.25 * eccen*eccen*eccen) * sin (manom) +
            1.25 * eccen*eccen * sin (2 * manom) +
            13./12. * eccen*eccen*eccen * sin (3 * manom);

    // SLONG is the true longitude of the Sun seen from the Earth (radians)

    slong = lperi + tanom + PI;

    // L and B are the longitude and latitude of the star in the orbital
    // plane of the Earth (radians)

    ast_coord(0.0, 0.0, -HALFPI, HALFPI - oblq, r, d, &l, &b);

    // R is the distance to the Sun.

    rsun = (1. - eccen*eccen) / (1. + eccen * cos(tanom));

    // LT is the light travel difference to the Sun.

    *lt = -0.005770 * rsun * cos(b) * cos(l - slong);
    *hjd = jd + *lt;

    return;
}


/* AST_COORD -- Convert spherical coordinates to new system.

 This procedure converts the longitude-latitude coordinates (a1, b1)
 of a point on a sphere into corresponding coordinates (a2, b2) in a
 different coordinate system that is specified by the coordinates of its
 origin (ao, bo).  The range of a2 will be from -pi to pi. */

void ast_coord(double ao, double bo, double ap, double bp, double a1,
               double b1, double *a2, double *b2) {

    // double ao, bo;     Origin of new coordinates (radians)
    // double ap, bp;	Pole of new coordinates (radians)
    // double a1, b1;	Coordinates to be converted (radians)
    // double a2, b2;	Converted coordinates (radians)


    double sao, cao, sbo, cbo, sbp, cbp;
    double x, y, z, xp, yp, zp, temp;

    x = cos(a1) * cos(b1);
    y = sin(a1) * cos(b1);
    z = sin(b1);
    xp = cos(ap) * cos(bp);
    yp = sin(ap) * cos(bp);
    zp = sin(bp);

    // Rotate the origin about z.

    sao = sin(ao);
    cao = cos(ao);
    sbo = sin(bo);
    cbo = cos(bo);
    temp = -xp * sao + yp * cao;
    xp = xp * cao + yp * sao;
    yp = temp;
    temp = -x * sao + y * cao;
    x = x * cao + y * sao;
    y = temp;

    // Rotate the origin about y.

    temp = -xp * sbo + zp * cbo;
    //    xp = xp * cbo + zp * sbo;
    zp = temp;
    temp = -x * sbo + z * cbo;
    x = x * cbo + z * sbo;
    z = temp;

    // Rotate pole around x.

    sbp = zp;
    cbp = yp;
    temp = y * cbp + z * sbp;
    y = y * sbp - z * cbp;
    z = temp;

    // Final angular coordinates.

    *a2 = atan2(y, x);
    *b2 = asin(z);

    return;
}

bool GetScopePosition(double *ScopeRA, double *ScopeDEC, double *ScopeAZ, double *ScopeALT) {

    bool success = false;
    FILE *fptr = nullptr;
    int RAHours, RAMins, DECDegs, DECMins, AZDegs, AZMins, ALTDegs, ALTMins;
    int nItems;
    double RASecs, DECSecs, AZSecs, ALTSecs;
    char Message[400], buffer[160];
    struct stat attr;
    time_t currentSecs;

    *ScopeRA = 0.0;
    *ScopeDEC = 0.0;
    *ScopeAZ = 0.0;
    *ScopeALT = 0.0;

    // Check if mount position log file exists and is current

    if (stat(MOUNT_POSITION_LOG_FILE_NAME_THESKYX, &attr) != 0) {
        sprintf(Message, "*** Warning - Can't get status of file: %s (GetScopePosition)", MOUNT_POSITION_LOG_FILE_NAME_THESKYX);
        mainWindow->StatusPrint(Message);
        return false;
    }
    time(&currentSecs);
    double timeDiff = difftime(currentSecs, attr.st_ctim.tv_sec);
    if (timeDiff > 120.0) {
        sprintf(Message, "*** Info - Scope position too old: %lf secs (GetScopePosition)", timeDiff);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Read the mount position from the file that The Sky X logs the position to...

    fptr = fopen(MOUNT_POSITION_LOG_FILE_NAME_THESKYX, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open file: %s (GetScopePosition)", MOUNT_POSITION_LOG_FILE_NAME_THESKYX);
        mainWindow->StatusPrint(Message);
        success = false;
    } else {
        if (fgets(buffer, sizeof(buffer)-1, fptr) == nullptr) {
        }
        nItems = sscanf(buffer, "RA=%02dh %02dm %lfs  DEC=%03d° %02d' %lf\"  AZ=%03d° %02d' %lf\"  ALT=%03d° %02d' %lf\"",
                        &RAHours, &RAMins, &RASecs, &DECDegs, &DECMins, &DECSecs,
                        &AZDegs, &AZMins, &AZSecs, &ALTDegs, &ALTMins, &ALTSecs);
        if (nItems != 12) {
            sprintf(Message, "*** Warning - Invalid format for Mount position log file");
            mainWindow->StatusPrint(Message);
            success = false;
        } else {
            ConvertDMStoDEC(DECDegs, DECMins, DECSecs, ScopeDEC);
            ConvertHMStoRA(RAHours, RAMins, RASecs, ScopeRA);
            ConvertDMStoDEC(AZDegs, AZMins, AZSecs, ScopeAZ);
            ConvertDMStoDEC(ALTDegs, ALTMins, ALTSecs, ScopeALT);
            success = true;
        }
        fclose(fptr);
    }
    return success;
}

/*
void UpdateDarkFrameSettings(void) {

    char buffer[80];

  // Get parms not already gotten

  DarkFrameSettingsDialog::GetFrameTextBox(buffer);
  sscanf_s(buffer, "%d, %d, %d, %d", &darkFrameSettings.x, &darkFrameSettings.y,
     &darkFrameSettings.h, &darkFrameSettings.w);

  DarkFrameSettingsDialog::GetNumFramesTextBox(buffer);
  sscanf_s(buffer, "%d", &darkFrameSettings.numFrames);

  DarkFrameSettingsDialog::GetExpTimeTextBox(buffer);
  sscanf_s(buffer, "%f", &darkFrameSettings.exposureTime);

  DarkFrameSettingsDialog::GetDarkDirTextBox(darkFrameSettings.imageDir);

//  updateStatusInfo();
}
*/

void WriteStatus(char *text) {

    mainWindow->StatusPrint(text);
}

/*
void UpdateFlatFrameSettings(void)
{
  int i, darkOption;
  char Message[120];
  char buffer[80];

  // Get parms not already gotten

  // Get dark frame option

  darkOption = FlatFrameSettingsDialog::GetDarkFrameOptionComboBox() + 1;
  if ((darkOption < 1) || (darkOption > 4)) {
    sprintf(Message, sizeof(Message),
        "*** Internal error - bad dark option: %d (FlatFrameSettings\n)",
        darkOption);
    mainWindow->StatusPrint(Message);
  }

  // Get filter sequence values

  for (i=0; i<NUMFILTERS; i++) {
    if (FlatFrameSettingsDialog::GetFilterCheckBoxState(filterSet[i])) {
      flatFrameSettings.filterSeq.Use[i] = true;
      FlatFrameSettingsDialog::GetFilterExpTimeTextBox(filterSet[i], buffer);
      sscanf_s(buffer, "%f", &flatFrameSettings.filterSeq.exposures[i]);
    }
  }

  FlatFrameSettingsDialog::GetFrameTextBox(buffer);
  sscanf_s(buffer, "%d, %d, %d, %d", &flatFrameSettings.x,
     &flatFrameSettings.y, &flatFrameSettings.h, &flatFrameSettings.w);

  FlatFrameSettingsDialog::GetNumFramesTextBox(buffer);
  sscanf_s(buffer, "%d", &flatFrameSettings.numFrames);

  FlatFrameSettingsDialog::GetFlatDirTextBox(flatFrameSettings.imageDir);

//  updateStatusInfo();
}


void UpdateStackSettings(void)
{
  char buffer[80];

  // Get parms not already gotten

  StackSettingsDialog::GetFrameTextBox(buffer);
  sscanf_s(buffer, "%d, %d, %d, %d", &stackSettings.x, &stackSettings.y,
     &stackSettings.h, &stackSettings.w);

  StackSettingsDialog::GetNumFramesTextBox(buffer);
  sscanf_s(buffer, "%d", &stackSettings.numFrames);

  StackSettingsDialog::GetExpTimeTextBox(buffer);
  sscanf_s(buffer, "%f", &stackSettings.exposureTime);

  StackSettingsDialog::GetImageDirTextBox(stackSettings.imageDir);

//  updateStatusInfo();
}
*/

bool setAlignStar(double *starX, double *starY) {

    char buffer[80];

    if (pickAlignStarDialog == nullptr) {
        pickAlignStarDialog = new PickAlignStarDialog();
    }

    pickAlignStarDialog->SetStarXText("-999");
    pickAlignStarDialog->SetStarYText("-999");
    pickAlignStarDialog->SetStarMaxText("-999");

    CancelSetAlignStar = false;
    AlignStarFound = false;
    pickAlignStarDialog->ShowThisDialog();

    do {
        usleep(100000);
    } while ((! AlignStarFound) && (! CancelSetAlignStar));

    if (CancelSetAlignStar) {
        return false;
    }
    pickAlignStarDialog->GetStarXText(buffer, sizeof(buffer));
    sscanf(buffer,"%lf", starX);
    pickAlignStarDialog->GetStarYText(buffer, sizeof(buffer));
    sscanf(buffer,"%lf", starY);

    return true;
}


bool findAlignStar(FRAME *frame, double starX, double starY, int *offsetX, int *offsetY) {

    bool Found;
    int xmin, xmax, ymin, ymax;
    STAR star;

    // Define search region

    xmin = int(round(starX-10.0));
    if (xmin < 0)
        xmin = 0;
    xmax = int(round(starX + 10));
    if (xmax > frame->w)
        xmax = frame->w;
    ymin = int(round(starY - 10));
    if (ymin < 0)
        ymin = 0;
    ymax = int(round(starY + 10));
    if (ymax > frame->h)
        ymax = frame->h;

    // search for star in this region

    Found = FindStar(frame, xmin, ymin, xmax, ymax, &star);
    if (Found) {
        *offsetX = int(round(star.x - starX));
        *offsetY = int(round(star.y - starY));
    }

    return Found;
}


void sumFrames(IMAGE *Image, IMAGE *workingImage, int offsetX, int offsetY) {

    int h, w, x, y, newx, newy, ipix, newipix;
    FRAME *light, *workingLight;

    // sum pixels from working Image into Image, after shifting by offset

    h = Image->light_frame.h;
    w = Image->light_frame.w;
    light = &Image->light_frame;
    workingLight = &workingImage->light_frame;

    for (y=0; y<h; y++) {
        newy = y + offsetY;
        if ((newy >= 0) && (newy < h)) {
            for (x=0; x<w; x++) {
                newx = x + offsetX;
                if ((newx >= 0) && (newx < w)) {
                    //ipix = y * w + x;
                    ipix = XYtoPixel(light,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
                    //newipix = newy*w + newx;
                    newipix = XYtoPixel(workingLight,newx,newy); // Changed to macro (doRoutines.h) ALS - 04-03-09
                    light->frame[ipix] += workingLight->frame[newipix];
                    if (Image->light_frame.frame[ipix] > 65000)
                        Image->light_frame.frame[ipix] = 65000;
                }
            }
        }
    }

    return;
}


bool FindStar(FRAME *frame, int x1, int y1, int x2, int y2, STAR *star) {

    int w, h, maxval, x, y, ipix, x0, y0;
    int yAtMax, xAtMax, pixval, iVal;
    int numpix;
    double sumx, sumy, sumval, val, r, aveval, background, minPeak;
    double findRad, aveFrameBackground;

    currentImageWindow->GetDisplayBngd(&iVal);
    aveFrameBackground = iVal;
    if (aveFrameBackground > 0.0) {
        minPeak = aveFrameBackground + photometrySettings.minPeak * sqrt(aveFrameBackground);
    } else
        minPeak = 500;

    // Max pixel value in region

    star->found = false;
    w = frame->w;
    h = frame->h;
    x0 = frame->x;
    y0 = frame->y;
    findRad = x2-x1;
    if (x1 < 0)  x1 = 0;
    if (x1 > w)  x1 = w;
    if (y1 < 0)  y1 = 0;
    if (y1 > h)  y1 = h;
    if (x2 < 0)  x2 = 0;
    if (x2 > w)  x2 = w;
    if (y2 < 0)  y2 = 0;
    if (y2 > h)  y2 = h;
    maxval = -999;
    yAtMax = xAtMax = 0;
    for (x=x1; x<=x2; x++) {
        for (y=y1; y<=y2; y++) {
            //ipix =  (y-y0)* w + (x-x0);
            ipix = XYtoPixel(frame,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
            if (ipix < 0)
                continue;
            pixval = frame->frame[ipix];
            if (pixval > maxval) {
                maxval = pixval;
                xAtMax = x;
                yAtMax = y;
            }
        }
    }
    if ((maxval < minPeak) || (maxval > photometrySettings.maxPeak)) return false;

    // Compute "background" around max pixel (centered on max pixel

    sumval = 0.0;
    numpix = 0;
    for (x=x1; x<=x2; x++) {
        for (y=y1; y<=y2; y++) {
            r = (x-xAtMax)*(x-xAtMax);
            if (r > 0.0) r = sqrt(r);
            if (r >= 8.0) {
                //ipix = (y-y0) * w + (x-x0);
                ipix = XYtoPixel(frame,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
                pixval = frame->frame[ipix];
                sumval += pixval;
                numpix++;
            }
        }
    }
    if (numpix > 0) {
        aveval = sumval / double(numpix);
    } else {
        aveval = 0.0;
    }
    background = aveval;

    // compute centroid of "star"

    sumval = 0.0; sumx = 0.0; sumy = 0.0;

    for (x=xAtMax-int(findRad); x<=xAtMax+int(findRad); x++) {
        for (y=yAtMax-int(findRad); y<=yAtMax+int(findRad); y++) {
            if ((x >= x0) && (x < (x0+w)) && (y >= y0) && (y < (y0+h))) {
                //ipix = (y-y0) * w + (x-x0);
                ipix = XYtoPixel(frame,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
                pixval = frame->frame[ipix];
                if (pixval > photometrySettings.maxPeak) return false;
                val = double(pixval) - background;
                if (val > (maxval-background)/2) {
                    sumx += val * x;
                    sumy += val * y;
                    sumval += val;
                }
            }
        }
    }


    if (sumval > 0) {
        star->x = sumx/sumval;
        star->y = sumy/sumval;
        star->max = maxval;
        star->found = true;
        star->x= xAtMax;  // DEBUG ALS  8-30-2021
        star->y = yAtMax;
    }

    return star->found;
}


void freepix(PIXCELL *PixList) {

    PIXCELL *pptr, *next;

    pptr = PixList;
    while (pptr != nullptr) {
        next = pptr->next;
        free(pptr);
        pptr = next;
    }
    return;
}

void putpix(double val, double x, double y, double r, PIXCELL *(*PixList)) {

    PIXCELL *newptr, *endptr, *prevptr;

    newptr = (PIXCELL *) malloc(sizeof(PIXCELL));
    if (newptr == nullptr) {
        printf("\n*** FATAL - Can't allocate memory for pixel list (putpix)");
        exit(-1);
    }
    newptr->x = x;
    newptr->y = y;
    newptr->r = r;
    newptr->val = val;
    newptr->rawval = 0.0;
    newptr->next = nullptr;
    if (*PixList == nullptr) {
        *PixList = newptr;
    } else {
        endptr = *PixList;
        prevptr = nullptr;
        do {
            if (endptr->r > r) {
                if (prevptr == nullptr) {
                    newptr->next = *PixList;
                    *PixList = newptr;
                } else {
                    newptr->next = endptr;
                    prevptr->next = newptr;
                }
                break;
            } else {
                prevptr = endptr;
                endptr = endptr->next;
            }
        } while (endptr != nullptr);

        if (endptr == nullptr) {
            prevptr->next = newptr;
        }
    }
    return;
}


void putpixval(double val, double rawval, double x, double y, double r, PIXCELL *(*PixList)) {

    PIXCELL *newptr, *endptr, *prevptr;

    // Get memory for new pixel node

    newptr = (PIXCELL *) malloc(sizeof(PIXCELL));
    if (newptr == nullptr) {
        mainWindow->StatusPrint("*** Warning - Can't allocate memory for pixel list. (putpixval)");
        return;
    }

    // Setup pixel node

    newptr->x = x;
    newptr->y = y;
    newptr->r = r;
    newptr->val = val;
    newptr->rawval = rawval;
    newptr->next = nullptr;

    // Insert into pixel list (sorted)

    if (*PixList == nullptr) {
        *PixList = newptr;
    } else {

        endptr = *PixList;
        prevptr = nullptr;
        do {
            if (endptr->val > val) {
                if (prevptr == nullptr) {
                    newptr->next = *PixList;
                    *PixList = newptr;
                } else {
                    newptr->next = endptr;
                    prevptr->next = newptr;
                }
                break;
            } else {
                prevptr = endptr;
                endptr = endptr->next;
            }
        } while (endptr != nullptr);

        if (endptr == nullptr) {
            prevptr->next = newptr;
        }
    }
    return;
}


void UpdateImage(void) {

    unsigned short *sp;
    int background, range, d, i, j, h, w;
    int x, y;
    double gamma;
    double f;
    QColor pixel;

    h = ccd->Image.light_frame.h;
    w = ccd->Image.light_frame.w;
    x = ccd->Image.light_frame.x;
    y = ccd->Image.light_frame.y;

    currentImageWindow->GetDisplayBngd(&background);
    currentImageWindow->GetDisplayRange(&range);
    currentImageWindow->GetDisplayGamma(&gamma);

    sp = ccd->Image.light_frame.frame;
    if (range <= 0) range = 10;
    if (background <= 0) background = 0;

    //  for (j = y; j < h; ++j) {
    for (j = h-1; j >= y; --j) {  // Reversed so that (0,0) origin in lower left instead of upper left ALS 04-03-09
        for (i = x; i < w; ++i) {
            f = (double(*sp++) - background)/(range);
            if (f < 0.0) f=0.0;
            d = int(255.0*pow(f, gamma));	// gamma correct
            if (d < 0)
                d = 0;
            else if (d > 255)
                d = 255;
            //if (*(sp-1) == 65000)
            //	pixel = Color::FromArgb(255,0,0);
            //else
            pixel = QColor::fromRgb(d, d, d);
            currentImageWindow->Image->setPixelColor(i, j, pixel);
        }
    }

    currentImageWindow->SetImage(currentImageWindow->Image);
    currentImageWindow->ClearMarkedStarList();
    //  CurrentImageWindow::ShowThisDialog();

}


void UpdateSpectraImage(void) {

    unsigned short *sp;
    int background, range, d, i, j, h, w;
    int x, y;
    double gamma;
    double f;
    QColor pixel;

    h = ccd->Image.light_frame.h;
    w = ccd->Image.light_frame.w;
    x = ccd->Image.light_frame.x;
    y = ccd->Image.light_frame.y;

    spectraImageWindow->GetDisplayBngd(&background);
    spectraImageWindow->GetDisplayRange(&range);
    spectraImageWindow->GetDisplayGamma(&gamma);

    sp = ccd->Image.light_frame.frame;
    if (range <= 0) range = 10;
    if (background <= 0) background = 0;

    //  for (j = y; j < h; ++j) {
    for (j = h-1; j >= y; --j) {  // Reversed so that (0,0) origin in lower left instead of upper left ALS 04-03-09
        for (i = x; i < w; ++i) {
            f = (double(*sp++) - background)/(range);
            if (f < 0.0) f=0.0;
            d = int(255.0*pow(f, gamma));	// gamma correct
            if (d < 0)
                d = 0;
            else if (d > 255)
                d = 255;
            //if (*(sp-1) == 65000)
            //	pixel = Color::FromArgb(255,0,0);
            //else
            pixel = QColor::fromRgb(d, d, d);
            spectraImageWindow->Image->setPixelColor(i, j, pixel);
        }
    }

    spectraImageWindow->SetImage(spectraImageWindow->Image);
    //  CurrentImageWindow::ShowThisDialog();

}


/*
void UpdateGuideImage(void) {

    unsigned short *sp;
    char buffer[80];
    int background, range, d, i, j, npixels, h, w;
    int x, y;
    double gamma;
    double f;
    IMAGE *Image;
    Color pixel;

    Image = &TrackingCCD.Image;

    h = Image->light_frame.h;
    w = Image->light_frame.w;
    x = Image->light_frame.x;
    y = Image->light_frame.y;

    npixels = h * w;
    GuideFrameWindow::FormPtr->GetBgndTextBox(buffer);
    sscanf_s(buffer, "%d", &background);
    GuideFrameWindow::FormPtr->GetRangeTextBox(buffer);
    sscanf_s(buffer, "%d", &range);
    GuideFrameWindow::FormPtr->GetGammaTextBox(buffer);
    sscanf_s(buffer, "%f", &gamma);
    if ((gamma < 0.01) || (gamma > 3.0)) {
        mainWindow->StatusPrint("*** Warning - Gamma out of range (0.01:3.0), "
            "using default of 0.33\n");
        gamma = (double) 0.33;
    }

    sp = Image->light_frame.frame;
    if (background == range)
        background--;

    for (j = y; j < h; ++j) {
        for (i = x; i < w; ++i) {
            f = ((double)*sp++ - background)/(range);
            if (f < 0.0) f=0.0;
            d = (int)(255.0*Math::Pow(f, (double)gamma));	// gamma correct
            if (d < 0)
                d = 0;
            else if (d > 255)
                d = 255;
            //if (*(sp-1) == 65000)
            //	pixel = Color::FromArgb(255,0,0);
            //else
            pixel = Color::FromArgb(d,d,d);

            GuideFrameWindow::FormPtr->Bitmap->SetPixel(i, j, pixel);
        }
    }

    GuideFrameWindow::FormPtr->RefreshImage();

    return;
}
*/


void removeHotPixels(FRAME *light) {

    char Message[160];
    int offset[8], ipix, numpix, pixval, j, jpix;
    int nearpix[8], npixels, i, numReplaced, numsig;
    double medianp=0.0, sigp=0.0;

    // Remove "hot" pixels

    npixels = light->w * light->h;
    offset[0] = - (light->w + 1); offset[1] = offset[0] + 1;
    offset[2] = offset[0] + 2;    offset[3] = -1;
    offset[4] = 1;                offset[5] = light->w - 1;
    offset[6] = light->w;         offset[7] = light->w + 1;

    // Replace extremely hot pixels with average of nearest neighbors

    numReplaced = 0;

    // Loop over all pixels

    for (ipix=0; ipix<npixels; ipix++) {
        pixval = light->frame[ipix];

        // Compute average/median of 8 nearest neighbor pixels

        numpix = 0;
        for (j=0; j<8; j++) {
            jpix = ipix + offset[j];
            if ((jpix >= 0) && (jpix < npixels)) {
                for (i=numpix-1; i>=0; i--) {
                    if (light->frame[jpix] > nearpix[i]) {
                        break;
                    } else {
                        nearpix[i+1] = nearpix[i];
                    }
                }
                nearpix[i+1] = light->frame[jpix];
                numpix++;
            }
        }
        if (numpix > 0) {
            medianp = nearpix[numpix/2];
        }

        // Compute # of sigmas this pixel is away from nearest neighbor average

        if (medianp < 1.0) medianp = 1.0;
        sigp = sqrt(medianp);
        numsig = fabs((double(pixval) - medianp)/sigp);    // need to limit col range for short apertures. Note to self...
        if ((numsig > 50.0) && (pixval > 100)) {
            light->frame[ipix] = medianp;
            numReplaced++;
        }

    }
    sprintf(Message, "*** Info: Replaced %d hot pixels in image\n", numReplaced);
    mainWindow->StatusPrint(Message);

    return;
}


bool establish_link(CCD *ccd, int Open) {

    char Message[160];
    int  status;
    bool success;

    // Establish link if requested to open & not already linked

    if (Open) {  //link

        switch(ccd->make) {
            case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
                status = pCam_EstablishLink(ccd->port);
                if (status == CE_NO_ERROR) {
                    sprintf(Message, "*** INFO - Link Established to SBIG ccd "
                                     "on device %s\n", ccd->port);
                    mainWindow->StatusPrint(Message);
                    success = true;
                } else {
                    sprintf(Message, "*** WARNING - Link Failed, code: %d\n", status);
                    mainWindow->StatusPrint(Message);
                    success = false;
                }
                break;
            case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
                if (! mainWindow->sxpress->EstablishLink(ccd->name)) {
                    sprintf(Message, "*** WARNING - Link to sxpress ccd failed (establish_link).\n");
                    mainWindow->StatusPrint(Message);
                    success = false;
                } else {
                    success = true;
                }
                break;
            case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
                success = mainWindow->asiCamera->EstablishLink(CAMERA_MODELS_DEFINED::ZWO_ASI2600MM);
                break;
            case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
                success = mainWindow->asiCamera->EstablishLink(CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI);
                break;
            default:
                sprintf(Message, "*** Warning - Invalid ccd make: %d (establish_link)", ccd->make);
                mainWindow->StatusPrint(Message);
                success = false;
                break;
        }

    } else { // unlink

        switch(ccd->make) {
            case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
                pCam_Unlink();
                ccd->Linked = false;
                success = true;
                break;
            case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
                mainWindow->sxpress->Unlink();
                ccd->Linked = false;
                success = true;
                break;
            case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
                success = mainWindow->asiCamera->Unlink();
                ccd->Linked = false;
                break;
            case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
                success = mainWindow->asiCamera->Unlink();
                ccd->Linked = false;
                break;
            default:
                sprintf(Message, "*** Warning - Invalid ccd make: %d (establish_link)", ccd->make);
                mainWindow->StatusPrint(Message);
                ccd->Linked = false;
                success = false;
                break;
        }
    }
    return success;

}


bool get_ccd_info(CCD *ccd) {

    char Message[240], statusString[80];
    int result;
    bool success;
    GetCCDInfoParams in;

    /* Get basic imaging ccd info */

    success = false;
    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            in.request = 0;
            result = pCam_GetCCDInfo(&in, (void *)&ccd->info);
            ccd->gain = DEFAULTU8300GAIN;
            ccd->readNoise = DEFAULTU8300READNOISE;
            if (result != CE_NO_ERROR) {
                mainWindow->StatusPrint(    "*** WARNING - Can't get basic imaging CCD info.\n");
                pCam_GetStatusString(statusString);
                sprintf(Message, "              [%d]: %s\n", result,
                        statusString);
                mainWindow->StatusPrint(Message);
                return false;
            }
            ccd->MinExposure = 0.1;  // arbitrary?
            success = true;
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            if (! mainWindow->sxpress->GetCCDInfo(&ccd->sx_info)) {
                mainWindow->StatusPrint("*** WARNING - Can't get basic CCD info. (get_ccd_info)\n");
                return false;
            }
            ccd->gain = ccd->sx_info.Gain;
            ccd->readNoise = ccd->sx_info.Noise;
            for (int ibin=0; ibin<3; ibin++) {
                ccd->info.readoutInfo[ibin].gain = ccd->sx_info.Gain;
                ccd->info.readoutInfo[ibin].width = ccd->sx_info.MaxColumns/(ibin+1);
                ccd->info.readoutInfo[ibin].height = ccd->sx_info.MaxRows/(ibin+1);
                ccd->info.readoutInfo[ibin].pixelWidth = ccd->sx_info.PixelXSize*(ibin+1);
                ccd->info.readoutInfo[ibin].pixelHeight = ccd->sx_info.PixelYSize*(ibin+1);
            }
            ccd->MinExposure = ccd->sx_info.MinExposeTime;
            success = true;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            success = mainWindow->asiCamera->GetCameraInfo(ccd);
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            success = mainWindow->asiCamera->GetCameraInfo(ccd);
            break;
    }

    return success;
}


bool QueryCCDTemperatureStatus(CCD *ccd, bool *enabled, double *ccdTemp, double *airTemp, double *setPointTemp, double *percentTE) {

    char Message[200];
    bool success;
    MY_LOGICAL retEnabled;
    int result;

    *ccdTemp = *airTemp = *setPointTemp = *percentTE = -999.0;

    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            result = pCam_QueryTemperatureStatus(&retEnabled, ccdTemp, airTemp, setPointTemp, percentTE);
            if (result != CE_NO_ERROR) {
                sprintf(Message, "*** WARNING - Can't get SBIG temperature status. (QueryCCDTemperatureStatus)\n");
                mainWindow->StatusPrint(Message);
                success = false;
            } else {
                *enabled = retEnabled;
                success = true;
            }
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            if (! mainWindow->sxpress->QueryTemperatureStatus(enabled, ccdTemp, airTemp, setPointTemp, percentTE)) {
                mainWindow->StatusPrint("*** WARNING - Can't get sx ccd temperature status. (QueryCCDTemperatureStatus)\n");
                success = false;
            } else {
                success = true;
            }
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            success = mainWindow->asiCamera->GetTemperature(ccdTemp, airTemp, setPointTemp, percentTE);
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            success = mainWindow->asiCamera->GetTemperature(ccdTemp, airTemp, setPointTemp, percentTE);
            break;
    default:
        sprintf(Message, "*** Warning - Bad CCD make: %d (QueryCCDTemperatureStatus)\n", ccd->make);
        mainWindow->StatusPrint(Message);
        success = false;
        break;
    }

    return success;
}



void GetCCDFrameSettings(CCD *ccd, int *x, int *y, int *w, int *h, int b) {

    *x = 0;
    *y = 0;
    *h = ccd->info.readoutInfo[b].height;
    *w = ccd->info.readoutInfo[b].width;
    return;
}


bool ExposeSingleFrame(int whichWindow) {

    static int Busy=false;
    int i, d, darkPix;
    bool darkNeeded, biasNeeded, gotFlat, gotDark, gotBias, success;
    int hours, mins, isecs, degs, answer;
    char Message[500];
    double secs;
    double ccd_temp=0, dark_temp, bias_temp;
    double ScopeAZ, ScopeALT;
    OBJECT objectInfo;
    StartExposureParams2 expose;
    StartReadoutParams readout;

    if (!ccd->Linked) {
        mainWindow->StatusPrint("*** WARNING - Can't start exposure, link to camera first.\n");
        return false;
    }

    if (Busy) {
        mainWindow->StatusPrint("*** Warning - CCD is busy, try again later...\n");
        return false;
    }

    Busy = true;
    mainWindow->DontUpdateCCD = true;

    // Get telescopes current position

    if (GetScopeRADEC) {
        success = GetScopePosition(&ScopeRA, &ScopeDEC, &ScopeAZ, &ScopeALT);
        if (! success) {
            success = GetObjectInfo(singleSettings.ObjectName, &objectInfo);
            if (success) {
                sscanf(objectInfo.ra, "%02d:%02d:%lf", &hours, &mins, &secs);
                ScopeRA = hours + double(mins)/60.0 + secs/3600.0;
                sscanf(objectInfo.dec, "%02d:%02d:%02d", &degs, &mins, &isecs);
                ScopeDEC = degs + double(mins)/60.0 + double(isecs)/3600.0;
            }
        }
    }

    // Check if user wants to save previous image

    if ((! ccd->Image.saved) && (ccd->Image.light_frame.active) &&
        (! DontAskSaveImage)) {
        answer = MessageBox("Current Image Not Saved, saved it?", YESNO, true);
        if (answer == CANCEL) {
            Busy = false;
            mainWindow->DontUpdateCCD = false;
            return false;
        } else if (answer == YES) {
            Busy = false;
            mainWindow->DontUpdateCCD = false;
            return false;
        }
    }

    // Get exposure & readout parameters

    expose.ccd = ushort(singleSettings.whichCCD);
    expose.exposureTime = uint(100.0*singleSettings.exposureTime);
    expose.readoutMode = ushort(singleSettings.binning);
    expose.left = ushort(singleSettings.x);
    expose.top = ushort(singleSettings.y);
    expose.width = ushort(singleSettings.w);
    expose.height = ushort(singleSettings.h);

    readout.ccd = ushort(expose.ccd);
    readout.readoutMode = ushort(singleSettings.binning);
    readout.left = ushort(singleSettings.x);
    readout.top = ushort(singleSettings.y);
    readout.width = ushort(singleSettings.w);
    readout.height = ushort(singleSettings.h);

    // Get current ccd temperature

    success = GetCCDTemperature(ccd, &ccd_temp);
    if (! success) {
        mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, "
                                "aborting exposure...\n");
        Busy = false;
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    // Get current air temperature

    double airTemp;
    success = doFocuserGetTemperature(&airTemp);
    if (! success) {
        mainWindow->StatusPrint("*** WARNING - Can't get air temperature from focuser.\n");
        airTemp = -999.0;
    }
    ccd->Image.light_frame.AirTemp = airTemp;

    // Get current focus position

    int focusPosition;
    success = doFocuserGetPosition(&focusPosition);
    if (! success) {
        mainWindow->StatusPrint("*** Warning - Can't get focus position");
        focusPosition = -9999.0;
    }
    ccd->Image.light_frame.focusPosition = focusPosition;

    // Init additional settings for this image

    ccd->Image.DoFrame[BIAS_INDEX] = false; // Assume don't do bias
    ccd->Image.DoFrame[DARK_INDEX] = true;  // Assume do dark
    ccd->Image.DoFrame[LIGHT_INDEX] = true;  // Assume do light
    ccd->Image.light_frame.binning = singleSettings.binning;
    ccd->Image.light_frame.whichCCD = singleSettings.whichCCD;
    ccd->Image.light_frame.x = singleSettings.x;
    ccd->Image.light_frame.y = singleSettings.y;
    ccd->Image.light_frame.w = singleSettings.w;
    ccd->Image.light_frame.h = singleSettings.h;
    ccd->Image.light_frame.CCDTemp = ccd_temp;
    ccd->Image.light_frame.AirTemp = airTemp;
    ccd->Image.light_frame.exposure = singleSettings.exposureTime;
    ccd->Image.bias_frame.exposure = biasFrameSettings.exposureTime;
    ccd->Image.Filter[0] = filterSet[ccd->filterPosition-1];
    ccd->Image.Filter[1] = '\000';
    dark_temp = ccd->Image.dark_frame.CCDTemp;
    bias_temp = ccd->Image.bias_frame.CCDTemp;
    strncpy(ccd->Image.light_frame.UT,"",sizeof(ccd->Image.light_frame.UT)-1);
    strncpy(ccd->Image.light_frame.UTDATE,"",sizeof(ccd->Image.light_frame.UTDATE)-1);
    strncpy(ccd->Image.dark_frame.UT,"",sizeof(ccd->Image.dark_frame.UT)-1);
    strncpy(ccd->Image.dark_frame.UTDATE,"",sizeof(ccd->Image.dark_frame.UTDATE)-1);
    strncpy(ccd->Image.bias_frame.UT, "", sizeof(ccd->Image.bias_frame.UT)-1);
    strncpy(ccd->Image.bias_frame.UTDATE, "", sizeof(ccd->Image.bias_frame.UTDATE)-1);

    // Decide if we need to take a bias frame

    gotBias = false;
    switch (singleSettings.biasOption) {
    case CAL_OPTION_AUTOMATIC:
        gotBias = true;
        break;
    case CAL_OPTION_FORCE:
        gotBias = true;
        ccd->Image.DoFrame[BIAS_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        gotBias = readBias(singleSettings.BiasDir, &ccd->Image, LIGHT_INDEX);
        if (!gotBias) {
            sprintf(Message, "*** Warning - Couldn't find compatible bias frame"
                             "in directory: %s aborting\n", singleSettings.BiasDir);
            mainWindow->StatusPrint(Message);
            Busy = false;
            mainWindow->DontUpdateCCD = false;
            return false;
        }
        bias_temp = ccd->Image.bias_frame.CCDTemp;
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        if (singleSettings.darkMethod == DARK_FRAME_METHODS::RATE) {
            sprintf(Message, "*** Fatal - Can't do dark frame rate method without a bias frame.\n");
            mainWindow->StatusPrint(Message);
            return false;
        }
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    }

    // Decide if we need to take a dark frame

    gotDark = false;
    switch (singleSettings.darkOption) {
    case CAL_OPTION_AUTOMATIC:
        gotDark = true;
        break;
    case CAL_OPTION_FORCE:
        gotDark = true;
        ccd->Image.DoFrame[DARK_INDEX] = true;
        ccd->Image.dark_frame.exposure = singleSettings.exposureTime;
        break;
    case CAL_OPTION_FROMFILE:
        gotDark = readDark(singleSettings.DarkDir, singleSettings.darkMethod, &ccd->Image);
        if (! gotDark) {
            sprintf(Message, "*** Warning - Couldn't find compatible dark frame"
                             "in directory: %s aborting\n", singleSettings.DarkDir);
            mainWindow->StatusPrint(Message);
            Busy = false;
            mainWindow->DontUpdateCCD = false;
            return false;
        }
        dark_temp = ccd->Image.dark_frame.CCDTemp;
        ccd->Image.DoFrame[DARK_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        gotDark = false;
        ccd->Image.DoFrame[DARK_INDEX] = false;
        break;
    }

    // Decide if we need to do flat fielding

    gotFlat = false;
    switch (singleSettings.flatOption) {
    case CAL_OPTION_DONTDO:
        gotFlat = false;
        break;
    case CAL_OPTION_REUSE:
        if ((singleSettings.binning == ccd->FlatImage.light_frame.binning) &&
            (singleSettings.whichCCD == ccd->FlatImage.light_frame.whichCCD) &&
            (singleSettings.x == ccd->FlatImage.light_frame.x) &&
            (singleSettings.y == ccd->FlatImage.light_frame.y) &&
            (singleSettings.h == ccd->FlatImage.light_frame.h) &&
            (singleSettings.w == ccd->FlatImage.light_frame.w)) {
            gotFlat = true;
        } else {
            sprintf(Message, "*** Warning - current flat frame not compatible"
                             " with current settings\n");
            mainWindow->StatusPrint(Message);
            gotFlat = false;
        }
        break;
    case CAL_OPTION_FROMFILE:
        gotFlat = readFlat(singleSettings.FlatDir, ccd);
        if (! gotFlat) {
            sprintf(Message, "*** Warning - couldn't find compatible flat"
                             " frame in directory: %s, aborting\n", singleSettings.FlatDir);
            mainWindow->StatusPrint(Message);
            Busy = false;
            mainWindow->DontUpdateCCD = false;
            return false;
        }
        break;
    }

    // Check if bias frame needed

    if ((singleSettings.biasOption == CAL_OPTION_AUTOMATIC) ||
        (singleSettings.biasOption == CAL_OPTION_FROMFILE)) {
        biasNeeded = ((fabs(bias_temp-ccd_temp) > MAXTEMPDIFF) ||
                      (! ccd->Image.bias_frame.active) ||
                      (singleSettings.binning !=
                       ccd->Image.bias_frame.binning) ||
                      (singleSettings.whichCCD !=
                       ccd->Image.bias_frame.whichCCD) ||
                      (singleSettings.x != ccd->Image.bias_frame.x) ||
                      (singleSettings.y != ccd->Image.bias_frame.y) ||
                      (singleSettings.w != ccd->Image.bias_frame.w) ||
                      (singleSettings.h != ccd->Image.bias_frame.h));
        biasNeeded = (biasNeeded || (! gotBias)); // gotBias set by option 3 (from file)
        if (biasNeeded) {
            gotBias = true;
            ccd->Image.DoFrame[BIAS_INDEX] = true;  // do a bias frame
            ccd->Image.bias_frame.exposure = ccd->MinExposure;
        } else
            ccd->Image.DoFrame[BIAS_INDEX] = false; // already got one
    }

    // Check if dark frame needed

    if ((singleSettings.darkOption == CAL_OPTION_AUTOMATIC) ||
        (singleSettings.darkOption == CAL_OPTION_FROMFILE)) {
        darkNeeded = ((fabs(dark_temp - ccd_temp) > MAXTEMPDIFF) ||
                      (!ccd->Image.dark_frame.active) ||
                      (abs(ccd->Image.dark_frame.exposure-singleSettings.exposureTime) > 0.01) ||
                      (singleSettings.binning !=
                       ccd->Image.dark_frame.binning) ||
                      (singleSettings.whichCCD !=
                       ccd->Image.dark_frame.whichCCD) ||
                      (singleSettings.x != ccd->Image.dark_frame.x) ||
                      (singleSettings.y != ccd->Image.dark_frame.y) ||
                      (singleSettings.w != ccd->Image.dark_frame.w) ||
                      (singleSettings.h != ccd->Image.dark_frame.h));
        darkNeeded = (darkNeeded || (!gotDark)); /* gotdark set by option 3 */
        if (darkNeeded) {
            gotDark = true;
            ccd->Image.DoFrame[DARK_INDEX] = true;  // do a dark frame
            ccd->Image.dark_frame.exposure = singleSettings.exposureTime;
        }
        else
            ccd->Image.DoFrame[DARK_INDEX] = false; // already got one
    }

    /* Do exposure */

    progressDialog->CancelRequested = false;
    success = snapImaging(ccd, &expose, &readout, &ccd->Image);
    if (progressDialog->CancelRequested || (! success)) {
        Busy = false;
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    /* subtract out the bias, and adjust the image if required */

    if (gotBias) {
        for (i = readout.width*readout.height; --i >= 0; ) {
            d = ccd->Image.light_frame.frame[i] - ccd->Image.bias_frame.frame[i];
            if (d < 0)
                d = 0;
            else if (d > 65535)
                d = 65535;
            ccd->Image.light_frame.frame[i] = ushort(d);
        }
    }

    /* subtract out the dark, and adjust the image if required */

    if (gotDark) {
        for (i = readout.width*readout.height; --i >= 0; ) {
            if (singleSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
                darkPix = ccd->Image.dark_frame.frame[i];
            } else {
                darkPix = ccd->Image.dark_frame.frame[i] * ccd->Image.light_frame.exposure/ccd->Image.dark_frame.exposure;
            }
            d = ccd->Image.light_frame.frame[i] - darkPix;
            if (d < 0)
                d = 0;
            else if (d > 65535)
                d = 65535;
            ccd->Image.light_frame.frame[i] = ushort(d);
        }
    }

    /* Flatten field if required */

    if (gotFlat) {
        flattenFrame(&ccd->Image.light_frame, &ccd->FlatImage.light_frame);
    }
    //    } else {
    //        removeHotPixels(&ccd->Image.light_frame);  // else remove hot pixels
    //    }

    /* Display Image */

    if (ccd == &ImagingCCD) {
        if (whichWindow == CURRENTIMAGEWINDOW) {
            loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
            currentImageWindow->ClearMarkedStarList();
        } else {
            loadImageFocusing(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
        }
    } else if (ccd == &SpectroCCD) {
        loadImageSpectra(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
    }

    ccd->Image.saved = false;
    ccd->Image.Filter[0] = filterSet[ccd->filterPosition-1];
    ccd->Image.Filter[1] = '\000';
    strncpy(ccd->Image.FileName, "", sizeof(ccd->Image.FileName)-1);
    strncpy(ccd->Image.ObjectName, singleSettings.ObjectName, sizeof(ccd->Image.ObjectName));

    Busy = false;
    mainWindow->DontUpdateCCD = false;
    return true;
}


bool ExposeSpectraSeriesFrames(void) {

    char objectName[MAX_OBJECT_NAME_CHARS], imageDir[MAX_DIR_CHARS], Message[500];
    char FileName[MAX_FILENAME_CHARS], buffer[120];
    unsigned int iFrame, nFrames;
    int d, darkPix;
    int i, status;
    bool success, gotBias, gotDark, gotFlat, darkNeeded, biasNeeded;
     double eTime;
    double ccd_temp, dark_temp, bias_temp;

    StartExposureParams2 expose;
    StartReadoutParams readout;
    OBJECT objectInfo;

    // Init control flags

    PauseSeries = false;
    StopSeries = false;

    // Check if linked to camera

    if (!ccd->Linked) {
        sprintf(Message, "Can't start spectra series, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Get series parameters

    // Get object name & check if in data base

    strncpy(objectName, spectraSeriesSettings.objectName, sizeof(objectName));
    status = GetObjectInfo(objectName, &objectInfo);
    if (status == -1) {
        sprintf(Message, "*** Warning - Can't find info on %s,"
                         " skipping object info...\n", objectName);
        mainWindow->StatusPrint(Message);
        mainWindow->StatusPrint("Object info won't be in output files\n");
    }

    // Get image directory

    strncpy(imageDir, spectraSeriesSettings.imageDir, sizeof(imageDir));

    // Get number of frames to acquire

    nFrames = spectraSeriesSettings.numFrames;

    // Get binning & which ccd?

    expose.ccd = ushort(spectraSeriesSettings.whichCCD);
    readout.readoutMode = expose.readoutMode = ushort(spectraSeriesSettings.binning);

    /* get info about size of frame */

    readout.ccd = ushort(spectraSeriesSettings.whichCCD);
    readout.left = expose.left = ushort(spectraSeriesSettings.x);
    readout.top = expose.top = ushort(spectraSeriesSettings.y);
    readout.height = expose.height = ushort(spectraSeriesSettings.h);
    readout.width = expose.width = ushort(spectraSeriesSettings.w);

    ccd->Image.light_frame.binning = spectraSeriesSettings.binning;
    ccd->Image.light_frame.whichCCD = spectraSeriesSettings.whichCCD;
    ccd->Image.light_frame.x = spectraSeriesSettings.x;
    ccd->Image.light_frame.y = spectraSeriesSettings.y;
    ccd->Image.light_frame.w = spectraSeriesSettings.w;
    ccd->Image.light_frame.h = spectraSeriesSettings.h;
    ccd->Image.DoFrame[LIGHT_INDEX] = true;

    /* setup bias frame options */

    ccd->Image.DoFrame[BIAS_INDEX] = false;  // assume don't do bias

    gotBias = false;
    switch (spectraSeriesSettings.biasOption) {
    case CAL_OPTION_AUTOMATIC:
        gotBias = ccd->Image.bias_frame.active;
        break;
    case CAL_OPTION_FORCE:
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        if (spectraSeriesSettings.darkMethod == DARK_FRAME_METHODS::RATE) {
            sprintf(Message, "*** Fatal - Can't do dark frame rate method without a bias frame.\n");
            mainWindow->StatusPrint(Message);
            return false;
        }
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    }

    /* setup dark frame options */

    ccd->Image.DoFrame[DARK_INDEX] = true;  // assume do dark

    gotDark = false;
    switch (spectraSeriesSettings.darkOption) {
    case CAL_OPTION_AUTOMATIC:
        gotDark = ccd->Image.dark_frame.active;
        break;
    case CAL_OPTION_FORCE:
        gotDark = false;
        ccd->Image.DoFrame[DARK_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->Image.DoFrame[DARK_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        gotDark = false;
        ccd->Image.DoFrame[DARK_INDEX] = false;
        break;
    }

    gotFlat = false;
    switch (spectraSeriesSettings.flatOption) {
    case CAL_OPTION_DONTDO:
        gotFlat = false;
        break;
    case CAL_OPTION_REUSE:
        if ((spectraSeriesSettings.binning == ccd->FlatImage.light_frame.binning) &&
            (spectraSeriesSettings.whichCCD == ccd->FlatImage.light_frame.whichCCD) &&
            (spectraSeriesSettings.x == ccd->FlatImage.light_frame.x) &&
            (spectraSeriesSettings.y == ccd->FlatImage.light_frame.y) &&
            (spectraSeriesSettings.h == ccd->FlatImage.light_frame.h) &&
            (spectraSeriesSettings.w == ccd->FlatImage.light_frame.w)) {
            gotFlat = true;
        } else {
            sprintf(Message, "*** Warning - current flat frame not compatible"
                             " with current settings\n");
            mainWindow->StatusPrint(Message);
            gotFlat = false;
        }
        break;
    case CAL_OPTION_FROMFILE:
        break;
    }

    /* Start series */

    sprintf(Message, "Starting series...\n");
    mainWindow->StatusPrint(Message);
    mainWindow->SetCurrentSeriesStatusLabel("Running...");

    SeriesStarted = true;
    uint iStart = spectraSeriesSettings.startSeqNum;
    uint iEnd = iStart + nFrames;

    for (iFrame=iStart; iFrame<iEnd; iFrame++) {

        sprintf(buffer, "%d", iFrame);
        mainWindow->SetSequenceNumberLabel(buffer);

        sprintf(buffer, "%d", iFrame);
        mainWindow->SetExposureNumberLabel(buffer);

        /* Check for user intervention */

        if (StopSeries) {  // Set by button click routine
            SeriesStarted = false;
            return true;
        }

        while (PauseSeries) {  // Set by button click routine
            if (StopSeries) {
                SeriesStarted = false;
                return true;
            }
            usleep(100000);
        }

        // Get current ccd temperature

        ccd_temp = 0.0;
        success = GetCCDTemperature(ccd, &ccd_temp);
        if (! success) {
            mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature.\n");
            SeriesStarted = false;
            return true;
        }
        ccd->Image.light_frame.CCDTemp = ccd_temp;

        // Get current air temperature

        double AirTemp;
        success = doFocuserGetTemperature(&AirTemp);
        if (! success) {
            mainWindow->StatusPrint("*** WARNING - Can't get air temperature from focuser.\n");
            AirTemp = -999.0;
        }
        ccd->Image.light_frame.AirTemp = AirTemp;

        // Get current focus position

        int focusPosition;
        success = doFocuserGetPosition(&focusPosition);
        if (! success) {
             mainWindow->StatusPrint("*** Warning - Can't get focuser position.\n");
            focusPosition = -9999.0;
        }
        ccd->Image.light_frame.focusPosition = focusPosition;

        eTime = spectraSeriesSettings.exposureTime;

        // Check if bias frame needed

        if (spectraSeriesSettings.biasOption == CAL_OPTION_AUTOMATIC) {
            bias_temp = ccd->Image.bias_frame.CCDTemp;
            biasNeeded = ((fabs(bias_temp-ccd_temp) > MAXTEMPDIFF) ||
                        (! ccd->Image.bias_frame.active) ||
                        (spectraSeriesSettings.binning != ccd->Image.bias_frame.binning) ||
                        (spectraSeriesSettings.whichCCD != ccd->Image.bias_frame.whichCCD) ||
                        (spectraSeriesSettings.x != ccd->Image.bias_frame.x) ||
                        (spectraSeriesSettings.y != ccd->Image.bias_frame.y) ||
                        (spectraSeriesSettings.w != ccd->Image.bias_frame.w) ||
                        (spectraSeriesSettings.h != ccd->Image.bias_frame.h));
            if (biasNeeded) {
                ccd->Image.DoFrame[BIAS_INDEX] = true;
            } else {
                ccd->Image.DoFrame[BIAS_INDEX] = false;
            }
            gotBias = true;
        } else if (spectraSeriesSettings.biasOption == CAL_OPTION_FROMFILE) {
            ccd->Image.light_frame.exposure = eTime;
            ccd->Image.bias_frame.exposure = biasFrameSettings.exposureTime;
            gotBias = readBias(spectraSeriesSettings.BiasDir, &ccd->Image, LIGHT_INDEX);
            if (! gotBias) {
                sprintf(Message, "*** Warning - Couldn't find compatible bias frame"
                                     " in directory: %s, aborting.", spectraSeriesSettings.DarkDir);
                mainWindow->StatusPrint(Message);
                SeriesStarted = false;
                return false;
            } else {
                ccd->Image.DoFrame[BIAS_INDEX] = false;
            }
        }

        // Check if dark frame needed

        if (spectraSeriesSettings.darkOption == CAL_OPTION_AUTOMATIC) {
            dark_temp = ccd->Image.dark_frame.CCDTemp;
            darkNeeded = ((fabs(dark_temp - ccd_temp) > MAXTEMPDIFF) ||
                        (!ccd->Image.dark_frame.active) ||
                        (abs(ccd->Image.dark_frame.exposure-eTime) < 0.01) ||
                        (spectraSeriesSettings.binning != ccd->Image.dark_frame.binning) ||
                        (spectraSeriesSettings.whichCCD != ccd->Image.dark_frame.whichCCD) ||
                        (spectraSeriesSettings.x != ccd->Image.dark_frame.x) ||
                        (spectraSeriesSettings.y != ccd->Image.dark_frame.y) ||
                        (spectraSeriesSettings.w != ccd->Image.dark_frame.w) ||
                        (spectraSeriesSettings.h != ccd->Image.dark_frame.h));
            if (darkNeeded) {
                 ccd->Image.DoFrame[DARK_INDEX] = true;
            } else {
                ccd->Image.DoFrame[DARK_INDEX] = false;
            }
            gotDark = true;
        } else if (spectraSeriesSettings.darkOption == CAL_OPTION_FROMFILE) {
            ccd->Image.light_frame.exposure = eTime;
            gotDark = readDark(spectraSeriesSettings.DarkDir, spectraSeriesSettings.darkMethod, &ccd->Image);
            if (!gotDark) {
                sprintf(Message, "*** Warning - Couldn't find compatible dark frame"
                                     " in directory: %s, aborting.", spectraSeriesSettings.DarkDir);
                mainWindow->StatusPrint(Message);
                SeriesStarted = false;
                return false;
            } else {
                ccd->Image.DoFrame[DARK_INDEX] = false;
            }
        }

        /* Take exposure */

        sprintf(Message, "Taking frame #%d (%f)\n", iFrame, eTime);
        mainWindow->StatusPrint(Message);
        expose.exposureTime = ulong(eTime*100.0);
        time(&ccd->Image.light_frame.time);
        DontShowImageProgress = true;
        CancelCurrentAcquire = false;
        success = snapImaging(ccd, &expose, &readout, &ccd->Image);
        DontShowImageProgress = false;
        if (progressDialog->CancelRequested || (! success)) {
            SeriesStarted = false;
            return true;
        }

        /* update image parameters */

        ccd->Image.saved = false;
        strncpy(ccd->Image.FileName, "", sizeof(ccd->Image.FileName)-1);
        strncpy(ccd->Image.ObjectName, spectraSeriesSettings.objectName, sizeof(ccd->Image.ObjectName)-1);

        /* Save raw image before calibrations if required */

        ccd->Image.Filter[0] = '\000';
        if (spectraSeriesSettings.SaveRawImages) {
            sprintf(FileName, "%s/%s%03draw.fits", imageDir, objectName,
                        iFrame);
            sprintf(Message, "Writing image to file: %s\n", FileName);
            mainWindow->StatusPrint(Message);
            strncpy(ccd->Image.light_frame.UT, "", sizeof(ccd->Image.light_frame.UT)-1);
            strncpy(ccd->Image.light_frame.UTDATE, "", sizeof(ccd->Image.light_frame.UTDATE)-1);
            writeFITS(&ccd->Image, LIGHT_INDEX, FileName, objectName);
            ccd->Image.saved = true;
            strncpy(ccd->Image.FileName, FileName, sizeof(ccd->Image.FileName));
            mainWindow->SetSeriesFileNameLabel(FileName);
        }

        /* subtract out the bias, and adjust the image if required */

        if (gotBias) {
            for (i = readout.width*readout.height; --i >= 0; ) {
                d = ccd->Image.light_frame.frame[i] - ccd->Image.bias_frame.frame[i];
                if (d < 0) {
                    d = 0;
                } else if (d > 65535) {
                    d = 65535;
                }
                ccd->Image.light_frame.frame[i] = ushort(d);
            }
        }

        /* subtract out the dark, and adjust the image if required */

        if (gotDark) {
            for (i = readout.width*readout.height; --i >= 0; ) {
                if (spectraSeriesSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
                    darkPix = ccd->Image.dark_frame.frame[i];
                } else {
                    darkPix = ccd->Image.dark_frame.frame[i] * ccd->Image.light_frame.exposure/ccd->Image.dark_frame.exposure;
                }
                d = ccd->Image.light_frame.frame[i] - darkPix;
                if (d < 0) {
                    d = 0;
                } else if (d > 65535) {
                    d = 65535;
                }
                ccd->Image.light_frame.frame[i] = ushort(d);
            }
        }

        /* Flatten frame if required */

        if (spectraSeriesSettings.flatOption == 3) {
            gotFlat = readFlat(spectraSeriesSettings.FlatDir, ccd);
            if (! gotFlat) {
                sprintf(Message,
                        "*** Warning - couldn't find compatible flat frame in directory: %s, aborting...\n",
                        spectraSeriesSettings.FlatDir);
                mainWindow->StatusPrint(Message);
                return true;
            }
        }
        if (gotFlat) {
            flattenFrame(&ccd->Image.light_frame, &ccd->FlatImage.light_frame);
        }

        /* Display Image */

        loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
        currentImageWindow->ClearMarkedStarList();
        if (currentImageWindow != nullptr)
            RefreshCurrentImageWindow();

        /* Write out image */

        if (! spectraSeriesSettings.SaveRawImages) {
            sprintf(FileName, "%s/%s%03d.fits", imageDir, objectName,
                    iFrame);
            sprintf(Message, "Writing image to file: %s\n", FileName);
            mainWindow->StatusPrint(Message);
            strncpy(ccd->Image.light_frame.UT, "", sizeof(ccd->Image.light_frame.UT));
            strncpy(ccd->Image.light_frame.UTDATE, "", sizeof(ccd->Image.light_frame.UTDATE));
            writeFITS(&ccd->Image, LIGHT_INDEX, FileName, objectName);
            ccd->Image.saved = true;
            strncpy(ccd->Image.FileName, FileName, sizeof(ccd->Image.FileName));
                mainWindow->SetSeriesFileNameLabel(FileName);
        }
    }

    sprintf(Message, "Finished %d exposures...\n", nFrames);
    mainWindow->StatusPrint(Message);
    SeriesStarted = false;
    mainWindow->SetCurrentSeriesStatusLabel("Not Running...");

    return true;
}


bool ExposeSeriesFrames(void) {

    static int readoutTime[3]={1,1,1};

    char objectName[MAX_OBJECT_NAME_CHARS], imageDir[MAX_DIR_CHARS], Message[500];
    char FileName[MAX_FILENAME_CHARS], buffer[120];
    time_t currentSeconds, startSeconds, endSeconds;
    struct tm startTime, broken_time;
    unsigned int ihours, imins, isecs;
    unsigned int nSequences, nFrames, nExposures;
    int d, darkPix;
    int position, i, status, nfilters;
    int ifilter;
    bool success, gotBias, gotDark, gotFlat, darkNeeded, biasNeeded;
    long int diff;
    double startHours, endHours, prevExposure;
    double duration, interval, sequenceDuration;
    double eTime;
    double ccd_temp, dark_temp, bias_temp;

    StartExposureParams2 expose;
    StartReadoutParams readout;
    OBJECT objectInfo;

    /* Init control flags */

    PauseSeries = false;
    StopSeries = false;

    /* Check if linked to camera */

    if (!ccd->Linked) {
        sprintf(Message, "Can't start series, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return false;
    }

    /* Get series parameters */

    /* Get object name & check if in data base */

    strncpy(objectName, seriesSettings.objectName, sizeof(objectName));
    status = GetObjectInfo(objectName, &objectInfo);
    if (status == -1) {
        sprintf(Message, "*** Warning - Can't find info on %s,"
                         " skipping object info...\n", objectName);
        mainWindow->StatusPrint(Message);
        mainWindow->StatusPrint("Object info won't be in output files\n");
    }

    /* Get image directory */

    strncpy(imageDir, seriesSettings.imageDir, sizeof(imageDir));

    /* start & end times */

    startHours = seriesSettings.startHours;
    endHours = startHours + seriesSettings.duration;
    duration = seriesSettings.duration;

    /* Sequence interval */

    interval = seriesSettings.interval;

    /* get input about which ccd and binning */

    expose.ccd = ushort(seriesSettings.whichCCD);
    readout.readoutMode = expose.readoutMode = ushort(seriesSettings.binning);

    /* get info about size of frame */

    readout.ccd = ushort(seriesSettings.whichCCD);
    readout.left = expose.left = ushort(seriesSettings.x);
    readout.top = expose.top = ushort(seriesSettings.y);
    readout.height = expose.height = ushort(seriesSettings.h);
    readout.width = expose.width = ushort(seriesSettings.w);

    /* Compute sequence duration & # of sequences & frames */

    sequenceDuration = 0.0;
    prevExposure = 0.0;
    nfilters = 0;
    for (i=0; i<NUMFILTERS; i++)
        if (seriesSettings.filterSeq.Use[i])
            nfilters++;

    for (i=0; i<NUMFILTERS; i++) {
        if (seriesSettings.filterSeq.Use[i]) {
            sequenceDuration += seriesSettings.filterSeq.exposures[i] +
                                readoutTime[readout.readoutMode];
            if ((abs(prevExposure-seriesSettings.filterSeq.exposures[i]) <= 0.01) && (nfilters != 1)) {
                sequenceDuration += seriesSettings.filterSeq.exposures[i] +
                                    readoutTime[readout.readoutMode];  /* dark frame */
            }
        }
        prevExposure = seriesSettings.filterSeq.exposures[i];
    }
    sequenceDuration /= 3600.0;

    if (nfilters == 1) {
        nSequences = uint(((duration-seriesSettings.filterSeq.exposures[0]/3600.0) /
                           (interval/3600.0+sequenceDuration)));
    } else {
        nSequences = uint(duration / (interval/3600.0+sequenceDuration));
    }
    nFrames = nSequences * uint(nfilters);

    /* Let user review parameters */

    sprintf(Message,"Your series is:\n"
                     "  Start Time:     %f (hours)\n"
                     "  End Time:       %f (hours)\n"
                     "  Duration:       %f (hours)\n"
                     "  Interval:       %f (seconds)\n"
                     "  # of sequences: %d\n"
                     "  # of frames:    %d\n"
                     "  Binning:        %d\n"
                     "  Frame Size:     %d x %d\n",
            startHours, endHours, duration, interval,
            nSequences, nFrames, readout.readoutMode, readout.width,
            readout.height);
    mainWindow->StatusPrint(Message);
    sprintf(Message, "Using filters: \n");
    mainWindow->StatusPrint(Message);
    for (i=0; i<NUMFILTERS; i++) {
        if (seriesSettings.filterSeq.Use[i]) {
            sprintf(Message, " Filter: %c  -  Exposure: %f (secs)\n",
                    filterSet[i], seriesSettings.filterSeq.exposures[i]);
            mainWindow->StatusPrint(Message);
        }
    }

    ccd->Image.light_frame.binning = seriesSettings.binning;
    ccd->Image.light_frame.whichCCD = seriesSettings.whichCCD;
    ccd->Image.light_frame.x = seriesSettings.x;
    ccd->Image.light_frame.y = seriesSettings.y;
    ccd->Image.light_frame.w = seriesSettings.w;
    ccd->Image.light_frame.h = seriesSettings.h;
    ccd->Image.DoFrame[LIGHT_INDEX] = true;

    /* setup bias frame options */

    ccd->Image.DoFrame[BIAS_INDEX] = false;  // assume don't do bias

    gotBias = false;
    switch (seriesSettings.biasOption) {
    case CAL_OPTION_AUTOMATIC:
        gotBias = ccd->Image.bias_frame.active;
        break;
    case CAL_OPTION_FORCE:
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        if (seriesSettings.darkMethod == DARK_FRAME_METHODS::RATE) {
            sprintf(Message, "*** Fatal - Can't do dark frame rate method without a bias frame.\n");
            mainWindow->StatusPrint(Message);
            return false;
        }
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    }

    /* setup dark frame options */

    ccd->Image.DoFrame[DARK_INDEX] = true;  // assume do dark

    gotDark = false;
    switch (seriesSettings.darkOption) {
    case CAL_OPTION_AUTOMATIC:
        gotDark = ccd->Image.dark_frame.active;
        break;
    case CAL_OPTION_FORCE:
        gotDark = false;
        ccd->Image.DoFrame[DARK_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->Image.DoFrame[DARK_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        gotDark = false;
        ccd->Image.DoFrame[DARK_INDEX] = false;
        break;
    }

    gotFlat = false;
    switch (seriesSettings.flatOption) {
    case CAL_OPTION_DONTDO:
        gotFlat = false;
        break;
    case CAL_OPTION_REUSE:
        if ((seriesSettings.binning == ccd->FlatImage.light_frame.binning) &&
            (seriesSettings.whichCCD == ccd->FlatImage.light_frame.whichCCD) &&
            (seriesSettings.x == ccd->FlatImage.light_frame.x) &&
            (seriesSettings.y == ccd->FlatImage.light_frame.y) &&
            (seriesSettings.h == ccd->FlatImage.light_frame.h) &&
            (seriesSettings.w == ccd->FlatImage.light_frame.w)) {
            gotFlat = true;
        } else {
            sprintf(Message, "*** Warning - current flat frame not compatible"
                             " with current settings\n");
            mainWindow->StatusPrint(Message);
            gotFlat = false;
        }
        break;
    case CAL_OPTION_FROMFILE:
        break;
    }

    /* Start series */

    /* Convert times to seconds from epoch */

    time(&currentSeconds);
    broken_time = *localtime(&currentSeconds);

    ihours = uint(startHours);
    imins  = uint((startHours-ihours)*60.0);
    isecs  = uint((startHours-ihours-imins/60.0)*3600.0);
    startTime.tm_hour = int(ihours);
    startTime.tm_min  = int(imins);
    startTime.tm_sec  = int(isecs);
    startTime.tm_mday  = broken_time.tm_mday;
    startTime.tm_mon  = broken_time.tm_mon;
    startTime.tm_year = broken_time.tm_year;
    startSeconds = mktime(&startTime);
    endSeconds = time_t(startSeconds + duration*3600.0);

    /* Wait for start of series, if required */

    if (! seriesSettings.StartSeriesASAP) {
        diff = int(startSeconds - currentSeconds);
        if (diff > 0.0) {
            ihours = uint(diff/3600.0);
            imins = uint((diff - ihours*3600.0)/60.0);
            isecs = uint(diff - ihours*3600.0 - imins*60.0);
            sprintf(Message, "%02d:%02d:%02d until start...\n",
                    ihours, imins, isecs);
            mainWindow->StatusPrint(Message);
        }

        mainWindow->SetCurrentSeriesStatusLabel("Waiting to start...");
        while (currentSeconds < startSeconds) {
            diff = int(startSeconds - currentSeconds);
            ihours = uint(diff/3600.0);
            imins = uint((diff - ihours*3600.0)/60.0);
            isecs = uint(diff - ihours*3600.0 - imins*60.0);
            fflush(stdout);
            if (diff < 121.0) {
                if (diff%10 == 0) {
                    sprintf(Message, "%02d:%02d:%02d left until start...\n",
                            ihours, imins, isecs);
                    mainWindow->StatusPrint(Message);
                }
                usleep(1000000);
            } else {
                if (diff%60 == 0) {
                    sprintf(Message, "%02d:%02d:%02d left until start...\n",
                            ihours, imins, isecs);
                    mainWindow->StatusPrint(Message);
                }
                usleep(1000000);
            }
            time(&currentSeconds);

            /* Check for user intervention */

            if (StopSeries) {  // Set by button click routine
                SeriesStarted = false;
                return true;
            }
        }
    } else {
        time(&startSeconds);
        endSeconds = time_t(startSeconds + duration*3600.0);
    }

    sprintf(Message, "Starting series...\n");
    mainWindow->StatusPrint(Message);
    mainWindow->SetCurrentSeriesStatusLabel("Running...");

    nExposures = 0;
    nSequences = uint(seriesSettings.startSeqNum);
    SeriesStarted = true;
    if (seriesSettings.AutoBumpScope)
        baseStarList = nullptr;

    do {

        sprintf(buffer, "%d", nSequences);
        mainWindow->SetSequenceNumberLabel(buffer);

        /* Loop over filters in sequence */

        for (ifilter=0; ifilter<NUMFILTERS; ifilter++) {

            sprintf(buffer, "%d", nExposures+1);
            mainWindow->SetExposureNumberLabel(buffer);

            /* Check for user intervention */

            if (StopSeries) {  // Set by button click routine
                SeriesStarted = false;
                return true;
            }

            while (PauseSeries) {  // Set by button click routine
                if (StopSeries) {
                    SeriesStarted = false;
                    return true;
                }
                usleep(100000);
            }

            if (! seriesSettings.filterSeq.Use[ifilter]) continue;

            /* Position filter wheel */

            position = ifilter+1;
            doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
            //            mainWindow->updateStatusInfo();

            // Get current ccd temperature

            ccd_temp = 0.0;
            success = GetCCDTemperature(ccd, &ccd_temp);
            if (! success) {
                mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature.\n");
                SeriesStarted = false;
                return true;
            }
            ccd->Image.light_frame.CCDTemp = ccd_temp;

            // Get current air temperature

            double AirTemp;
            success = doFocuserGetTemperature(&AirTemp);
            if (! success) {
                mainWindow->StatusPrint("*** WARNING - Can't get air temperature from focuser.\n");
                AirTemp = -999.0;
            }
            ccd->Image.light_frame.AirTemp = AirTemp;

            // Get current focus position

            int focusPosition;
            success = doFocuserGetPosition(&focusPosition);
            if (! success) {
                mainWindow->StatusPrint("*** Warning - Can't get focuser position.\n");
                focusPosition = -9999.0;
            }
            ccd->Image.light_frame.focusPosition = focusPosition;

            eTime = seriesSettings.filterSeq.exposures[ifilter];

            // Check if bias frame needed

            if (seriesSettings.biasOption == CAL_OPTION_AUTOMATIC) {
                bias_temp = ccd->Image.bias_frame.CCDTemp;
                biasNeeded = ((fabs(bias_temp-ccd_temp) > MAXTEMPDIFF) ||
                              (! ccd->Image.bias_frame.active) ||
                              (seriesSettings.binning != ccd->Image.bias_frame.binning) ||
                              (seriesSettings.whichCCD != ccd->Image.bias_frame.whichCCD) ||
                              (seriesSettings.x != ccd->Image.bias_frame.x) ||
                              (seriesSettings.y != ccd->Image.bias_frame.y) ||
                              (seriesSettings.w != ccd->Image.bias_frame.w) ||
                              (seriesSettings.h != ccd->Image.bias_frame.h));
                if (biasNeeded) {
                    ccd->Image.DoFrame[BIAS_INDEX] = true;
                } else {
                    ccd->Image.DoFrame[BIAS_INDEX] = false;
                }
                gotBias = true;
            } else if (seriesSettings.biasOption == CAL_OPTION_FROMFILE) {
                ccd->Image.light_frame.exposure = eTime;
                ccd->Image.bias_frame.exposure = biasFrameSettings.exposureTime;
                gotBias = readBias(seriesSettings.BiasDir, &ccd->Image, LIGHT_INDEX);
                if (! gotBias) {
                    sprintf(Message, "*** Warning - Couldn't find compatible bias frame"
                                     " in directory: %s, aborting.", seriesSettings.DarkDir);
                    mainWindow->StatusPrint(Message);
                    SeriesStarted = false;
                    return false;
                } else {
                    ccd->Image.DoFrame[BIAS_INDEX] = false;
                }
            }

            // Check if dark frame needed

            if (seriesSettings.darkOption == CAL_OPTION_AUTOMATIC) {
                dark_temp = ccd->Image.dark_frame.CCDTemp;
                darkNeeded = ((fabs(dark_temp - ccd_temp) > MAXTEMPDIFF) ||
                              (!ccd->Image.dark_frame.active) ||
                              (abs(ccd->Image.dark_frame.exposure-eTime) < 0.01) ||
                              (seriesSettings.binning != ccd->Image.dark_frame.binning) ||
                              (seriesSettings.whichCCD != ccd->Image.dark_frame.whichCCD) ||
                              (seriesSettings.x != ccd->Image.dark_frame.x) ||
                              (seriesSettings.y != ccd->Image.dark_frame.y) ||
                              (seriesSettings.w != ccd->Image.dark_frame.w) ||
                              (seriesSettings.h != ccd->Image.dark_frame.h));
                if (darkNeeded) {
                    ccd->Image.DoFrame[DARK_INDEX] = true;
                } else {
                    ccd->Image.DoFrame[DARK_INDEX] = false;
                }
                gotDark = true;
            } else if (seriesSettings.darkOption == CAL_OPTION_FROMFILE) {
                ccd->Image.light_frame.exposure = eTime;
                gotDark = readDark(seriesSettings.DarkDir, seriesSettings.darkMethod, &ccd->Image);
                if (!gotDark) {
                    sprintf(Message, "*** Warning - Couldn't find compatible dark frame"
                                     " in directory: %s, aborting.", seriesSettings.DarkDir);
                    mainWindow->StatusPrint(Message);
                    SeriesStarted = false;
                    return false;
                } else {
                    ccd->Image.DoFrame[DARK_INDEX] = false;
                }
            }

            /* Take exposure */

            sprintf(Message, "Taking frame #%d (%c,%f)\n", ++nExposures, filterSet[position-1], eTime);
            mainWindow->StatusPrint(Message);
            expose.exposureTime = ulong(eTime*100.0);
            time(&ccd->Image.light_frame.time);
            DontShowImageProgress = true;
            CancelCurrentAcquire = false;
            success = snapImaging(ccd, &expose, &readout, &ccd->Image);
            DontShowImageProgress = false;
            if (progressDialog->CancelRequested || (! success)) {
                SeriesStarted = false;
                return true;
            }

            /* update image parameters */

            ccd->Image.saved = false;
            strncpy(ccd->Image.FileName, "", sizeof(ccd->Image.FileName)-1);
            strncpy(ccd->Image.ObjectName, seriesSettings.objectName, sizeof(ccd->Image.ObjectName)-1);

            /* Save raw image before calibrations if required */

            ccd->Image.Filter[0] = filterSet[position-1];
            ccd->Image.Filter[1] = '\000';
            if (seriesSettings.SaveRawImages) {
                if (ccd == &SpectroCCD) {
                    sprintf(FileName, "%s/%s%03draw.fits", imageDir, objectName,
                            nSequences);
                } else {
                    sprintf(FileName, "%s/%s%03d%craw.fits", imageDir, objectName,
                            nSequences, filterSet[position-1]);
                }
                sprintf(Message, "Writing image to file: %s\n", FileName);
                mainWindow->StatusPrint(Message);
                strncpy(ccd->Image.light_frame.UT, "", sizeof(ccd->Image.light_frame.UT)-1);
                strncpy(ccd->Image.light_frame.UTDATE, "", sizeof(ccd->Image.light_frame.UTDATE)-1);
                writeFITS(&ccd->Image, LIGHT_INDEX, FileName, objectName);
                ccd->Image.saved = true;
                strncpy(ccd->Image.FileName, FileName, sizeof(ccd->Image.FileName));
                mainWindow->SetSeriesFileNameLabel(FileName);
            }

            /* subtract out the bias, and adjust the image if required */

            if (gotBias) {
                for (i = readout.width*readout.height; --i >= 0; ) {
                    d = ccd->Image.light_frame.frame[i] - ccd->Image.bias_frame.frame[i];
                    if (d < 0) {
                        d = 0;
                    } else if (d > 65535) {
                        d = 65535;
                    }
                    ccd->Image.light_frame.frame[i] = ushort(d);
                }
            }

            /* subtract out the dark, and adjust the image if required */

            if (gotDark) {
                for (i = readout.width*readout.height; --i >= 0; ) {
                    if (seriesSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
                        darkPix = ccd->Image.dark_frame.frame[i];
                    } else {
                        darkPix = ccd->Image.dark_frame.frame[i] * ccd->Image.light_frame.exposure/ccd->Image.dark_frame.exposure;
                    }
                    d = ccd->Image.light_frame.frame[i] - darkPix;
                    if (d < 0) {
                        d = 0;
                    }
                    else if (d > 65535) {
                        d = 65535;
                    }
                    ccd->Image.light_frame.frame[i] = ushort(d);
                }
            }

            /* Flatten frame if required */

            if (seriesSettings.flatOption == 3) {
                gotFlat = readFlat(seriesSettings.FlatDir, ccd);
                if (! gotFlat) {
                    sprintf(Message,
                            "*** Warning - couldn't find compatible flat frame in directory: %s, aborting...\n",
                            seriesSettings.FlatDir);
                    mainWindow->StatusPrint(Message);
                    return true;
                }
            }
            if (gotFlat) {
                flattenFrame(&ccd->Image.light_frame, &ccd->FlatImage.light_frame);
            }

            /* Display Image */

            loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
            currentImageWindow->ClearMarkedStarList();
            if (currentImageWindow != nullptr)
                RefreshCurrentImageWindow();

            /* Write out image */

            if (! seriesSettings.SaveRawImages) {
                if (ccd == &SpectroCCD) {
                    sprintf(FileName, "%s/%s%03d.fits", imageDir, objectName,
                            nSequences);
                } else {
                    sprintf(FileName, "%s/%s%03d%c.fits", imageDir, objectName,
                            nSequences, filterSet[position-1]);
                }
                sprintf(Message, "Writing image to file: %s\n", FileName);
                mainWindow->StatusPrint(Message);
                strncpy(ccd->Image.light_frame.UT, "", sizeof(ccd->Image.light_frame.UT));
                strncpy(ccd->Image.light_frame.UTDATE, "", sizeof(ccd->Image.light_frame.UTDATE));
                writeFITS(&ccd->Image, LIGHT_INDEX, FileName, objectName);
                ccd->Image.saved = true;
                strncpy(ccd->Image.FileName, FileName, sizeof(ccd->Image.FileName));
                mainWindow->SetSeriesFileNameLabel(FileName);
            }

            /* Do auto photometry if requested */

            if (photometrySettings.autoFind) {
                success = updateListStars(&ccd->Image, CurrentStarList);
                if (! success) {
                    sprintf(buffer, "*** WARNING - Couldn't update stars' positions, \n"
                                    "              Skipping image # %d\n", nSequences);
                    mainWindow->StatusPrint(buffer);
                }
                success = measureListStars(&ccd->Image, CurrentStarList);
                if (! success) {
                    sprintf(buffer, "*** WARNING - Couldn't measure stars in frame\n"
                                    "              Skipping frame # %d\n", nSequences);
                    mainWindow->StatusPrint(buffer);
                } else if (seriesSettings.AutoBumpScope) {
                    AutoBumpScope(CurrentStarList);
                }
            }
        }

        /* Tell user time left in series */

        nSequences++;
        time(&currentSeconds);
        if (currentSeconds < startSeconds)
            currentSeconds += 86400;
        diff = int(endSeconds-currentSeconds);
        if (diff > 0.0) {
            ihours = uint(diff/3600.0);
            imins = uint((diff - ihours*3600.0)/60.0);
            isecs = uint(diff - ihours*3600.0 - imins*60.0);
            sprintf(Message, "%02d:%02d:%02d left in series...\n", ihours, imins, isecs);
            mainWindow->StatusPrint(Message);
            sprintf(Message, "%02d:%02d:%02d", ihours, imins, isecs);
            mainWindow->SetTimeToSeriesEndLabel(Message);
        } else {
            break;
        }

        /* Wait until time for next sequence */

        if (seriesSettings.interval > 0.0) {
            interval = seriesSettings.interval;
            sprintf(Message, "Sequence done, sleeping for %6.2f seconds\n",
                    interval);
            mainWindow->StatusPrint(Message);
            do {

                /* Check for user intervention */

                if (StopSeries) {  // Set by button click routine
                    SeriesStarted = false;
                    return true;
                }
                while (PauseSeries) { // Set by button click routine
                    if (StopSeries) {
                        SeriesStarted = false;
                        return true;
                    }
                    usleep(100000);
                }
                sprintf(Message, "%6.1f", interval);
                mainWindow->SetTimeToNextExposureLabel(Message);
                usleep(1000000);
                interval--;
            } while (interval > 0);

        }

    } while (currentSeconds < endSeconds);

    sprintf(Message, "Finished %d exposures...\n", nExposures);
    mainWindow->StatusPrint(Message);
    SeriesStarted = false;
    mainWindow->SetCurrentSeriesStatusLabel("Not Running...");

    // Check if need to close observatory

    //    if (seriesSettings.CloseObservatoryWhenDone)
    //        SendOSUrobMessage('C', &idum, &ddum);

    return true;
}


/*bool ExposeFocusFrame(int x, int y, int w, int h, double exposureTime) {

    static int Busy = false;
    int i, d;
    bool darkNeeded, gotDark, success, gotFlat;
    char Message[300];
    double ccd_temp, dark_temp;
    double RA, DEC, AZ, ALT;
    int hours, degs, mins, answer;
    double secs;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    OBJECT objectInfo;

    if (!ccd->Linked) {
        mainWindow->StatusPrint("*** WARNING - Can't start focus exposure, link to camera first.\n");
        return false;
    }

    if (Busy) {
        mainWindow->StatusPrint("*** Warning - Imaging CCD is busy, try again later...\n");
        return false;
    }

    Busy = true;
    mainWindow->DontUpdateCCD = true;

    // Get telescopes current position

    if (GetScopeRADEC) {
        success = GetScopePosition(&RA, &DEC, &AZ, &ALT);
        if (!success) {
            success = GetObjectInfo(singleSettings.ObjectName, &objectInfo);
            if (success) {
                sscanf(objectInfo.ra, "%d:%d:%lf", &hours, &mins, &secs);
                ConvertHMStoRA(hours, mins, secs, &RA);
                sscanf(objectInfo.dec, "%d:%d:%lf", &degs, &mins, &secs);
                ConvertDMStoDEC(degs, mins, secs, &DEC);
            }
        }
    }

    // Check if user wants to save previous image

    if ((!ccd->Image.saved) && (ccd->Image.light_frame.active) &&
        (!DontAskSaveImage)) {
        answer = MessageBox("Current Image Not Saved, saved it?", YESNO, true);
        if (answer == CANCEL) {
            Busy = false;
            mainWindow->DontUpdateCCD = false;
            return false;
        }
        else if (answer == YES) {
            Busy = false;
            mainWindow->DontUpdateCCD = false;
            return false;
        }
    }

    // Get exposure & readout parameters

    expose.ccd = ushort(singleSettings.whichCCD);
    expose.exposureTime = uint(100.0*singleSettings.exposureTime);
    expose.readoutMode = ushort(singleSettings.binning);
    expose.left = ushort(singleSettings.x);
    expose.top = ushort(singleSettings.y);
    expose.width = ushort(singleSettings.w);
    expose.height = ushort(singleSettings.h);

    readout.ccd = ushort(expose.ccd);
    readout.readoutMode = ushort(singleSettings.binning);
    readout.left = ushort(singleSettings.x);
    readout.top = ushort(singleSettings.y);
    readout.width = ushort(singleSettings.w);
    readout.height = ushort(singleSettings.h);

    // Get current ccd temperature

    success = GetCCDTemperature(ccd, &ccd_temp);
    if (!success) {
        mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, "
            "aborting exposure...\n");
        Busy = false;
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    ccd->Image.darkOnly = false;
    ccd->Image.lightOnly = false;
    ccd->Image.light_frame.binning = singleSettings.binning;
    ccd->Image.light_frame.whichCCD = singleSettings.whichCCD;
    ccd->Image.light_frame.x = x;
    ccd->Image.light_frame.y = y;
    ccd->Image.light_frame.w = w;
    ccd->Image.light_frame.h = h;
    ccd->Image.light_frame.temp = ccd_temp;
    ccd->Image.light_frame.exposure = exposureTime;
    ccd->Image.Filter[0] = filterSet[ccd->filterPosition - 1];
    ccd->Image.Filter[1] = '\000';
    dark_temp = ccd->Image.dark_frame.temp;
    strncpy(ccd->Image.light_frame.UT, "", sizeof(ccd->Image.light_frame.UT));
    strncpy(ccd->Image.light_frame.UTDATE, "", sizeof(ccd->Image.light_frame.UTDATE));
    strncpy(ccd->Image.dark_frame.UT, "", sizeof(ccd->Image.dark_frame.UT));
    strncpy(ccd->Image.dark_frame.UTDATE, "", sizeof(ccd->Image.dark_frame.UTDATE));

    gotDark = false;
    switch (singleSettings.darkOption) {
    case 1:
        gotDark = true;
        break;
    case 2:
        gotDark = true;
        ccd->Image.lightOnly = false;
        break;
    case 3:
        gotDark = readDark(singleSettings.DarkDir, &ccd->Image);
        if (!gotDark) {
            sprintf(Message, "*** Warning - Couldn't find compatible dark frame"
                "in directory: %s aborting\n", singleSettings.DarkDir);
            mainWindow->StatusPrint(Message);
            Busy = false;
            return false;
        }
        dark_temp = ccd->Image.dark_frame.temp;
        ccd->Image.lightOnly = true;
        break;
    case 4:
        gotDark = false;
        ccd->Image.lightOnly = true;
        break;
    }

    gotFlat = false;
    switch (singleSettings.flatOption) {
    case 1:
        gotFlat = false;
        break;
    case 2:
        if ((singleSettings.binning == ccd->FlatImage.light_frame.binning) &&
            (singleSettings.whichCCD == ccd->FlatImage.light_frame.whichCCD) &&
            (singleSettings.x == ccd->FlatImage.light_frame.x) &&
            (singleSettings.y == ccd->FlatImage.light_frame.y) &&
            (singleSettings.h == ccd->FlatImage.light_frame.h) &&
            (singleSettings.w == ccd->FlatImage.light_frame.w)) {
            gotFlat = true;
        }
        else {
            sprintf(Message, "*** Warning - current flat frame not compatible"
                " with current settings\n");
            mainWindow->StatusPrint(Message);
            gotFlat = false;
        }
        break;
    case 3:
        gotFlat = readFlat(singleSettings.FlatDir, ccd);
        if (!gotFlat) {
            sprintf(Message, "*** Warning - couldn't find compatible flat"
                " frame in directory: %s, aborting\n", singleSettings.FlatDir);
            mainWindow->StatusPrint(Message);
            Busy = false;
            return false;
        }
        break;
    }

    // Check if dark frame needed

    if ((singleSettings.darkOption == 1) ||
        (singleSettings.darkOption == 3)) {
        darkNeeded = ((fabs(dark_temp - ccd_temp) > MAXTEMPDIFF) ||
            (!ccd->Image.dark_frame.active) ||
            (abs(ccd->Image.dark_frame.exposure-exposureTime) < 0.01) ||
            (singleSettings.binning !=
                ccd->Image.dark_frame.binning) ||
            (singleSettings.whichCCD !=
                ccd->Image.dark_frame.whichCCD) ||
            (x != ccd->Image.dark_frame.x) ||
            (y != ccd->Image.dark_frame.y) ||
            (w != ccd->Image.dark_frame.w) ||
            (h != ccd->Image.dark_frame.h));
        darkNeeded = (darkNeeded || (!gotDark)); // gotdark set by option 3
        if (darkNeeded) {
            gotDark = true;
            ccd->Image.lightOnly = false;
        }
        else
            ccd->Image.lightOnly = true;
    }

    // Do exposure

    CancelCurrentAcquire = false;
    success = snapImaging(ccd, &expose, &readout, &ccd->Image);
    if (progressDialog->CancelRequested || (!success)) {
        Busy = false;
        return false;
    }

    // subtract out the dark, and adjust the image if required

    if (gotDark) {
        for (i = readout.width*readout.height; --i >= 0; ) {
            d = ccd->Image.light_frame.frame[i] - ccd->Image.dark_frame.frame[i];
            if (d < 0)
                d = 0;
            else if (d > 65535)
                d = 65535;
            ccd->Image.light_frame.frame[i] = ushort(d);
        }
    }

    // Flatten field if required

    if (gotFlat) {
        flattenFrame(&ccd->Image.light_frame, &ccd->FlatImage.light_frame);
    } else {
        removeHotPixels(&ccd->Image.light_frame);  // else remove hot pixels
    }

    // Display Image

    loadImageFocusing(ccd->Image.light_frame.frame, ccd->Image.light_frame.x,
        ccd->Image.light_frame.y, ccd->Image.light_frame.w,
        ccd->Image.light_frame.h, ccd->Image.light_frame.binning);

    ccd->Image.Filter[0] = filterSet[ccd->filterPosition - 1];
    ccd->Image.Filter[1] = '\000';
    strncpy(ccd->Image.FileName, "", sizeof(ccd->Image.FileName));
    strncpy(ccd->Image.ObjectName, singleSettings.ObjectName, sizeof(ccd->Image.ObjectName));

    Busy = false;
    return true;
}
*/


bool writePhotometryRecord(FILE *fptr, STAR *sPtr, IMAGE *iPtr, PHOTOMETRY_RECORD_TYPE type) {

    char Message[400], c, imageFileName[200], *cPtr, *dotPtr;
    int status, groupNum;
    OBJECT objectInfo;
    double AirMass, JD, HJD, x, y;
    STAR *sPtrComp, *sPtrCheck, *sPtrVar;

    c = '/';

    // Set image file name for photometry listing

    if (strlen(iPtr->FileName) <= 0) {
        strncpy(imageFileName, "NotSaved", sizeof(imageFileName)-1);
    } else {
        cPtr = strrchr(iPtr->FileName, c);
        if (cPtr != nullptr) {
            strncpy(imageFileName, cPtr+1, sizeof(imageFileName)-1);
        } else {
            strncpy(imageFileName, iPtr->FileName, sizeof(imageFileName));
        }
    }

    // Get time and airmass parms

    status = GetObjectInfo(iPtr->ObjectName, &objectInfo);
    if (status) {
        CalcObsParms(&AirMass, &JD, &HJD, &objectInfo, &ObsSettings, iPtr->light_frame.UT, iPtr->light_frame.UTDATE,
                     iPtr->light_frame.exposure);
    } else {
        AirMass = 999.0;
        JD = 999.0;
        HJD = 999.0;
    }

    // Use either RA/DEC or x/y pixels

    if ((ccd->Image.plateSolution.status == 0) || (ccd->Image.wcsValid)) {
        Pixel2Equatorial(sPtr->x, sPtr->y, &sPtr->ra, &sPtr->dec);
        x = sPtr->ra;
        y = sPtr->dec;
    } else {
        x = sPtr->x;
        y = sPtr->y;
    }


    // If file is not open, write to screen

    // If file open, write to file

    switch (type) {
    case PHOTOMETRY_RECORD_TYPE::AAVSO_EXTENDED:
        if (photometrySettings.AAVSOPrintHeading) {
            fprintf(fptr, "#TYPE=%s\n", AAVSOTYPE);
            fprintf(fptr, "#OBSCOD=%s\n", AAVSOOBSCOD);
            fprintf(fptr, "#SOFTWARE=%s\n", AAVSOSOFTWARE);
            fprintf(fptr, "#DELIM=%s\n", AAVSODELIM);
            fprintf(fptr, "#DATE=%s\n", AAVSODATE);
            fprintf(fptr, "#OBSTYPE=%s\n", AAVSOOBSTYPE);
            fprintf(fptr, "#%s","NAME,DATE,MAG,MERR,FILT,TRANS,MTYPE,CNAME,CMAG,KNAME,KMAG,AMASS,GROUP,CHART,NOTES\n");
            fflush(fptr);
            photometrySettings.AAVSOPrintHeading = false;
        }
        sPtrVar = sPtr;
        sPtrComp = sPtr->next;
        if (sPtrComp == nullptr) {
            MessageBox("Warning - Need to have comp star for AAVSO format!", OKAY, true);
            return false;
        }
        sPtrCheck = sPtrComp->next;
        if (sPtrCheck == nullptr) {
            MessageBox("Warning - Need to have check star for AAVSO format!", OKAY, true);
            return false;
        }
        dotPtr = strstr(iPtr->FileName,"raw.fits");
        if (dotPtr == nullptr)
            dotPtr = strstr(iPtr->FileName,".fits");
        sscanf(dotPtr-3, "%3d", &groupNum);
        sprintf(Message, "%s,%13.5lf,%7.3f,%6.3f,%s,%s,%s,%s,%7.3f,%s,%7.3f,%6.4f,%d,%s,%s\n",
                photometrySettings.AAVSOVarStarID, HJD, sPtrVar->mag, sPtrVar->magErr, iPtr->Filter, "NO", "ABS",
                photometrySettings.AAVSOCompStarID, sPtrComp->mag, photometrySettings.AAVSOCheckStarID,
                sPtrCheck->mag, AirMass, groupNum, photometrySettings.AAVSOChartDate, "na");
        fprintf(fptr, "%s", Message);
        fflush(fptr);
        break;
    case PHOTOMETRY_RECORD_TYPE::CCDAUTO:
        if (sPtr->standardStar != nullptr) {
            sprintf(Message, "%20s\t%8s\t%13.5lf\t%5.1lf\t%5.1lf\t%8.0f\t%8.0f\t"
                             "%7.0f\t%5.1f\t%7.3f\t%6.3f\t%6.4f\t%s\t%20s\n", sPtr->standardStar->AUID, iPtr->light_frame.UT, HJD, x, y, sPtr->skyFlux,
                    sPtr->flux, sPtr->peak, sPtr->fwhm, sPtr->mag, sPtr->magErr, AirMass, iPtr->Filter, imageFileName);
        } else {
            sprintf(Message, "%20s\t%8s\t%13.5lf\t%5.1lf\t%5.1lf\t%8.0f\t%8.0f\t"
                             "%7.0f\t%5.1f\t%7.3f\t%6.3f\t%6.4f\t%s\t%20s\n", sPtr->starID, iPtr->light_frame.UT, HJD, x, y, sPtr->skyFlux,
                    sPtr->flux, sPtr->peak, sPtr->fwhm, sPtr->mag, sPtr->magErr, AirMass, iPtr->Filter, imageFileName);
        }
        fprintf(fptr, "%s", Message);
        fflush(fptr);
        break;
    case PHOTOMETRY_RECORD_TYPE::SCREEN:
        if (sPtr->standardStar != nullptr) {
            sprintf(Message, "%20s %8s %13.5lf %5.1lf %5.1lf %8.0f %8.0f %7.0f %5.1f %7.3f +/- %6.3f %6.4f %s %20s",
                    sPtr->standardStar->AUID, iPtr->light_frame.UT, HJD, sPtr->x, sPtr->y, sPtr->skyFlux, sPtr->flux, sPtr->peak, sPtr->fwhm, sPtr->mag, sPtr->magErr,
                    AirMass, iPtr->Filter, imageFileName);
        } else {
            sprintf(Message, "%20s %8s %13.5lf %5.1lf %5.1lf %8.0f %8.0f %7.0f %5.1f %7.3f +/- %6.3f %6.4f %s %20s",
                    sPtr->starID, iPtr->light_frame.UT, HJD, sPtr->x, sPtr->y, sPtr->skyFlux, sPtr->flux, sPtr->peak, sPtr->fwhm, sPtr->mag, sPtr->magErr,
                    AirMass, iPtr->Filter, imageFileName);
        }
        mainWindow->StatusPrint(Message);
        break;
    }

    return true;
}

bool measureListStars(IMAGE *Image, STAR *List) {

    STAR *sptr;
    char Message[1000];
    int starNum, AnyStarFailed, status;
    double HJD, sumFWHM, aveFWHM, AirMass, JD;
    OBJECT objectInfo;

    if (List == nullptr) return true;  // No stars in list

    // Get time and airmass parms

    status = GetObjectInfo(Image->ObjectName, &objectInfo);
    if (status) {
        CalcObsParms(&AirMass, &JD, &HJD, &objectInfo, &ObsSettings, Image->light_frame.UT, Image->light_frame.UTDATE,
                     Image->light_frame.exposure);
    } else {
        AirMass = 999.0;
        JD = 999.0;
        HJD = 999.0;
    }

    // Compute average FWHM (from PSF) to set aperature radius if necessary

    starNum = 1;
    if (photometrySettings.AperatureScaledToFWHM) {
        sptr = List;
        sumFWHM = 0.0;
        while (sptr != nullptr) {
            if (sptr->found) {
                if (doHalfFluxDiameter(&ccd->Image, sptr)) {
                    sptr->fwhm = sptr->hfd;
                    doPhotometry(&ccd->Image, CURRENTIMAGEWINDOW, true, sptr);
                    currentImageWindow->MarkStar(sptr);
                    //                    sptr->fwhm = 1.0 * sptr->hfd;  // Testing  ALS
                    if ((sptr->fwhm >= photometrySettings.minFWHM) && (sptr->fwhm <= photometrySettings.maxFWHM)) {
                        sumFWHM += sptr->fwhm;
                        starNum++;
                    }
                }
            }
            sptr = sptr->next;
        }
        if (starNum > 1) {
            aveFWHM = sumFWHM/(starNum-1);
            sprintf(Message, "*** Info - Average FWHM is %7.3f pixels\n", aveFWHM);
            mainWindow->StatusPrint(Message);
        } else {
            aveFWHM = sumFWHM;
        }
        photometrySettings.aperatureRadius = aveFWHM * photometrySettings.ApFWHMScale;
    }

    // Measure list stars

    AnyStarFailed = false;
    sumFWHM = 0.0;
    sptr = List;
    starNum = 1;
    while (sptr != nullptr) {
        if (! sptr->found) {
            sptr->measured = false;
            sptr = sptr->next;
            continue;
        }
        if (doHalfFluxDiameter(&ccd->Image, sptr)) {
            sptr->fwhm = sptr->hfd;
            doPhotometry(&ccd->Image, CURRENTIMAGEWINDOW, false, sptr);
            currentImageWindow->MarkStar(sptr);
            writePhotometryRecord(nullptr, sptr, Image, PHOTOMETRY_RECORD_TYPE::SCREEN);
            if ((sptr->fwhm < photometrySettings.minFWHM) || (sptr->fwhm > photometrySettings.maxFWHM) || (sptr->mag < 0.0)) {
                mainWindow->StatusPrint("*** WARNING - Skipping measurement of above star...\n");
                AnyStarFailed = true;
                starNum++;  // skip # to stay "in sync"
                sptr->measured = false;
                sptr = sptr->next;
                continue;
            }
            sumFWHM += sptr->fwhm;
            sptr->measured = true;
            if (photometrySettings.logCCDAutoFormat) {  // CCDAuto Format
                writePhotometryRecord(photometrySettings.logCCDAutoFilePtr, sptr, Image, PHOTOMETRY_RECORD_TYPE::CCDAUTO);
            }
            if (photometrySettings.logAAVSOFormat) {  // AAVSO format
                if (starNum == 1) {
                    writePhotometryRecord(photometrySettings.logAAVSOFilePtr, sptr, Image, PHOTOMETRY_RECORD_TYPE::AAVSO_EXTENDED);
                }
            }
            if (photometrySettings.plotResults && (! AnyStarFailed)) {
                AddToPhotPlot(starNum, sptr, Image->light_frame.UT, HJD, Image->Filter[0]);
            }
        } else {
            if (sptr->standardStar != nullptr) {
                sprintf(Message,"*** WARNING - Star %s photometry failed in HFD calc\n", sptr->standardStar->AUID);
            } else {
                sprintf(Message,"*** WARNING - Star %i photometry failed in HFD calc\n", starNum);
            }
        }
        sptr = sptr->next;
        starNum++;
    }
    if (starNum > 1) {
        aveFWHM = sumFWHM/(starNum-1);
        sprintf(Message, "*** Info - Average FWHM is %7.3f pixels\n", aveFWHM);
        mainWindow->StatusPrint(Message);
    }
    if (photometrySettings.plotResults && (! AnyStarFailed))
        AddToPhotPlot(0, sptr, Image->light_frame.UT, HJD, Image->Filter[0]);  // Display plot

    return (! AnyStarFailed);
}
