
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
#include "wcslib/wcs.h"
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
#include "dataplotwindow.h"
#include "definelistdialog.h"
#include "photometrysettingsdialog.h"
#include "photometryplotwindow.h"
#include "objectlistdialog.h"
//#include "queryrdialog.h"
#include "astrometrywindow.h"
#include "initializeastrometrydialog.h"
#include "doroutines.h"
#include "aavsophotodialog.h"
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

    return indiClient->ConnectToFocuser(INDI_FOCUSER_NAME);
}


bool doFocuserDisconnect() {

    return indiClient->DisconnectFromFocuser(INDI_FOCUSER_NAME);
}


bool doFocuserIsConnected() {

    return indiClient->isFocuserConnected(INDI_FOCUSER_NAME);
}


bool doFocuserGetPosition(int *position) {

    char Message[300];

    if (! indiClient->getFocuserPosition(INDI_FOCUSER_NAME, position)) {
        sprintf(Message, "*** Warning - Can't get focuser position from focuser: %s", INDI_FOCUSER_NAME);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;
}


bool doFocuserGetTemperature(double *temperature) {

    char Message[300];

    if (! indiClient->getFocuserTemperature(INDI_FOCUSER_NAME, temperature)) {
        sprintf(Message, "*** Warning - Can't get focuser temperature from focuser: %s", INDI_FOCUSER_NAME);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;

}


bool doFocuserMoveAbs(int position) {

    char Message[300];

    if (! indiClient->moveFocuserAbsolute(INDI_FOCUSER_NAME, position)) {
        sprintf(Message, "*** Warning - Can't move focuser: %s to absolute position: %d", INDI_FOCUSER_NAME, position);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;

}


bool doFocuserIsMoving() {

    return indiClient->isFocuserMoving(INDI_FOCUSER_NAME);
}


bool doFocuserSyncPosition(int position) {

    char Message[300];

    if (! indiClient->syncFocuser(INDI_FOCUSER_NAME, position)) {
        sprintf(Message, "*** Warning - Can't move focuser: %s to absolute position: %d", INDI_FOCUSER_NAME, position);
        mainWindow->StatusPrint(Message);
        return false;
    }
    return true;

}


bool GetCCDTemperature(CCD *ccd, double *ccd_temp) {

    bool success;

    if (! ccd->Linked) return false;

    success = false;
    switch (ccd->make) {
        case SBIG_MAKE:
            success = (pCam_GetCCDTemperature(ccd_temp) == CE_NO_ERROR);
            break;
        case APOGEE47P_MAKE:
//			*ccd_temp = apCam_GetCCDTemperature();
            success = true;
            break;
        case APOGEEU8300_MAKE:
//			*ccd_temp = altaCam_GetCCDTemperature();
            success = true;
            break;
        case SXPRESS_MAKE:
            success = mainWindow->sxpress->GetTemperature(ccd_temp);
            break;
        case MEADE_MAKE:
            *ccd_temp = 999.0;
            success = true;
            break;
        case SSPRO_MAKE:
            *ccd_temp = 999.0;
            success = true;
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
			return true;
		}
		if (! AddObject(&obj)) {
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
    case SBIG_MAKE:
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
    case APOGEE47P_MAKE:
//      ccd_temp = apCam_GetCCDTemperature();
      sprintf(Message, "ccd temp: %f\n", ccd_temp);
      mainWindow->StatusPrint(Message);
      break;
    case APOGEEU8300_MAKE:
//      ccd_temp = altaCam_GetCCDTemperature();
      sprintf(Message, "ccd temp: %f\n", ccd_temp);
      mainWindow->StatusPrint(Message);
      break;
    case SXPRESS_MAKE:
      bool enabled;
      if (! mainWindow->sxpress->QueryTemperatureStatus(&enabled, &ccd_temp, &air_temp,
                                                &setpointTemp, &percentTE)) {
          mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature aborting exposure...\n");
          return;
      }
      break;
	case SSPRO_MAKE:
//	  ccd_temp = ssCam_GetCCDTemperature();
      sprintf(Message, "ccd temp: %f\n", ccd_temp);
      mainWindow->StatusPrint(Message);
      break;

  }

  return;
}



void doFilterWheel(CCD *ccd, int function, int *status, int *Position) {

    char Message[120];
    int itry;
    CFWParams cfwp;
    CFWResults cfwr;

    switch (ccd->make) {
        case SBIG_MAKE:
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
//            updateStatusInfo();
            break;
        case APOGEE47P_MAKE:
        case APOGEEU8300_MAKE:
        case SXPRESS_MAKE:
        case CANON_MAKE:
        case SSPRO_MAKE:
        case SSAG_MAKE:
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
        case SBIG_MAKE:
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
        case APOGEE47P_MAKE:
//            apCam_SetTemperatureRegulation(true,f);
            sprintf(Message, "*** Info - Setting cooling to: %5.1f\n", f);
            mainWindow->StatusPrint(Message);
            Success = true;
            break;
        case APOGEEU8300_MAKE:
//            altaCam_SetTemperatureRegulation(true,f);
            sprintf(Message, "*** Info - Setting cooling to: %5.1f\n", f);
            mainWindow->StatusPrint(Message);
            Success = true;
            break;
        case SXPRESS_MAKE:
            if (! mainWindow->sxpress->SetTemperature(true, f)) {
                mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation...\n");
                Success = false;
            } else {
                sprintf(Message, "*** Info - Setting cooling to: %5.1f\n", f);
                mainWindow->StatusPrint(Message);
                Success = true;
            }
            break;
        case MEADE_MAKE:
            mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation on Meade LPI cameras\n");
            Success = false;
            break;
        case SSPRO_MAKE:
            mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation on StarShootPro cameras\n");
            Success = false;
            break;
        case SSAG_MAKE:
            mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation on StarShoot Autoguider cameras\n");
            Success = false;
            break;
    }

    return Success;
}



void doSetTempOffCamera(CCD *ccd) {

    int status;

    if (!ccd->Linked) {
        mainWindow->StatusPrint("*** WARNING - Can't turn regulation off, link to ccd first");
        return;
    }

    switch (ccd->make) {
        case SBIG_MAKE:
            status = pCam_SetTemperatureRegulation(false, 0.0);
            if (status != CE_NO_ERROR) {
                mainWindow->StatusPrint("*** WARNING - Can't turn off temperature regulation...\n");
            }
            break;
        case APOGEE47P_MAKE:
//            apCam_SetTemperatureRegulation(false,0);
            break;
        case APOGEEU8300_MAKE:
//            altaCam_SetTemperatureRegulation(false,0);
            break;
        case SXPRESS_MAKE:
            if (! mainWindow->sxpress->SetTemperature(false, 0.0)) {
                mainWindow->StatusPrint("*** WARNING - Can't turn off temperature regulation...\n");
            }
            break;
        case MEADE_MAKE:
            mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation on Meade LPI\n");
            break;
        case SSPRO_MAKE:
            mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation on StarShoot Pro cameras\n");
            break;
        case SSAG_MAKE:
            mainWindow->StatusPrint("*** WARNING - Can't set temperature regulation on StarShoot Autoguider cameras\n");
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
    bool done;
    QueryCommandStatusParams  query_command_status_params;
    QueryCommandStatusResults  query_command_status_results;

    done = false;
    switch (ccd->make) {
        case SBIG_MAKE:
            query_command_status_params.command = CC_START_EXPOSURE;
            pCam_QueryCommandStatus(&query_command_status_params,
                &query_command_status_results);
            if (expose->ccd == 0)
                status = query_command_status_results.status & 3;
            else
                status = (query_command_status_results.status >> 2) & 3;
            done = (status == CS_INTEGRATION_COMPLETE);
            break;
        case SXPRESS_MAKE:
            unsigned long TimerValue;
            if (! mainWindow->sxpress->ReadStatus(&TimerValue)) {
                mainWindow->StatusPrint("*** WARNING - Can't read exposure status... (QueryCCDExposureStatus)\n");
                return true;
            }
            done = (TimerValue <= 100);
            break;
        case MEADE_MAKE:
//			status = LPI_GetStatus();
//			done = (status == (int) Meade::Imager::AImager::ImagerStatusType::Idle);
            break;
        case SSPRO_MAKE:
//			done = ssCam_ImageReady();
            break;
        case SSAG_MAKE:
            done = false;
            break;
    }

    return done;

}


bool GetImage(CCD *ccd, StartReadoutParams *readout, bool Light, unsigned short *image_data) {

    char Message[120];
//    short xbinning, ybinning;
    int i, status, percent;
//    int nBytesToRead;
    ReadoutLineParams  readout_line_params;

    switch (ccd->make) {
        case SBIG_MAKE:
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
        case SXPRESS_MAKE:
            if (Light) {
                ShowImageProgress("Downloading - Light Frame", 0);
            } else {
                ShowImageProgress("Downloading - Dark Frame", 0);
            }
            RunMainIteration(0.5);
//            int nPixelsToRead = (readout->width-readout->left)*(readout->height-readout->top);
            int nPixelsToRead = (readout->width)*(readout->height);
            bool success = mainWindow->sxpress->GetImage(readout, image_data, nPixelsToRead);
            if (! success) {
                sprintf(Message, "*** WARNING - Error reading out image\n");
                mainWindow->StatusPrint(Message);
                ShowImageProgress(nullptr, 0);
                return false;
            }
            ShowImageProgress(nullptr, 0);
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
                sprintf(Message, "Exposing - %s Frame", FrameName[iFrameType]);
                ShowImageProgress(Message, 0);
                ShowedImageProgress = true;
                for (int i = 0; i < int(expose->exposureTime); i += 100) {
                    ShowImageProgress(Message, int(100.0*i/expose->exposureTime));
                    sprintf(buffer, "Expose: %4.1f%%", 100.0*i / expose->exposureTime);
                    mainWindow->SetCCDStatusText(buffer);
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

            for (int i = 0; i < 1000; ++i) {
                done = QueryCCDExposureStatus(ccd, expose);
                if (done) {
                    EndCCDExposure(ccd, expose);  // digitize
                    break;
                }
                usleep(50000);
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
                return false;
            }
            if (ShowedImageProgress)
                ShowImageProgress(nullptr, 0);

            /* Readout frame */

            image_data = framePtr[iFrameType]->frame;
            memset(image_data, 0, readout->height*readout->width * 2);
            ImagingDownloadInProgress = true;
            sprintf(buffer, "Reading %s", FrameName[iFrameType]);
            mainWindow->SetCCDStatusText(buffer);
            usleep(500000);
            success = GetImage(ccd, readout, ! ImagingShutterClosed, image_data);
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


bool readDark(char *Dir, IMAGE *Image) {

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

    if (Image->light_frame.exposure >= 10.0) {
        sprintf(fileName, "%s/Dark%s_%d.fits",
                Dir, binningString[Image->light_frame.binning],
                int(Image->light_frame.exposure));
    } else {
        sprintf(fileName, "%s/Dark%s_%dms.fits",
                Dir, binningString[Image->light_frame.binning],
                int(Image->light_frame.exposure*1000.0));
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

    static bool Shown;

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
            case SBIG_MAKE:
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
            case SXPRESS_MAKE:
                if (! mainWindow->sxpress->EstablishLink(ccd->name)) {
                    sprintf(Message, "*** WARNING - Link to sxpress ccd failed (establish_link).\n");
                    mainWindow->StatusPrint(Message);
                    success = false;
                } else {
                    success = true;
                }
                break;
            case SSPRO_MAKE:
                success = false;
                break;
            default:
                sprintf(Message, "*** Warning - Invalid ccd make: %d (establish_link)", ccd->make);
                mainWindow->StatusPrint(Message);
                success = false;
                break;
        }

    } else { // unlink

        switch(ccd->make) {
            case SBIG_MAKE:
                pCam_Unlink();
                ccd->Linked = false;
                success = true;
                break;
            case SXPRESS_MAKE:
                mainWindow->sxpress->Unlink();
                ccd->Linked = false;
                success = true;
                break;
            case SSPRO_MAKE:
                success = false;
                break;
            default:
                sprintf(Message, "*** Warning - Invalid ccd make: %d (establish_link)", ccd->make);
                mainWindow->StatusPrint(Message);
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
        case SBIG_MAKE:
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
        case SXPRESS_MAKE:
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
                ccd->MinExposure = ccd->sx_info.MinExposeTime;
            }
            success = true;
            break;
        case SSPRO_MAKE:
            break;
    }

    return success;
}


bool QueryCCDTemperatureStatus(CCD *ccd, bool *enabled, double *ccdTemp, double *airTemp, double *setPointTemp, double *percentTE) {

    char Message[200];
    bool success;
    MY_LOGICAL retEnabled;
    int result;

    success = false;
    switch (ccd->make) {
        case SBIG_MAKE:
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
        case SXPRESS_MAKE:
            if (! mainWindow->sxpress->QueryTemperatureStatus(enabled, ccdTemp, airTemp, setPointTemp, percentTE)) {
                mainWindow->StatusPrint("*** WARNING - Can't get sx ccd temperature status. (QueryCCDTemperatureStatus)\n");
                success = false;
            } else {
                success = true;
            }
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
    int i, d;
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
        gotDark = readDark(singleSettings.DarkDir, &ccd->Image);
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
            d = ccd->Image.light_frame.frame[i] - ccd->Image.dark_frame.frame[i];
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


bool ExposeSeriesFrames(void) {
    static int readoutTime[3]={1,1,1};

    char objectName[MAX_OBJECT_NAME_CHARS], imageDir[MAX_DIR_CHARS], Message[500];
    char FileName[MAX_FILENAME_CHARS], buffer[120];
    time_t currentSeconds, startSeconds, endSeconds;
    struct tm startTime, broken_time;
    unsigned int ihours, imins, isecs;
    unsigned int nSequences, nFrames, nExposures;
    int d;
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
                gotDark = readDark(seriesSettings.DarkDir, &ccd->Image);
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
                    sprintf(FileName, "%s/%s%c%03draw.fits", imageDir, objectName,
                            filterSet[position-1], nSequences);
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
                    d = ccd->Image.light_frame.frame[i] - ccd->Image.dark_frame.frame[i];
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
                    sprintf(FileName, "%s/%s%c%03d.fits", imageDir, objectName,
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

    char Message[200], c, imageFileName[200], *cPtr, *dotPtr;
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
                sprintf(Message, "%20s\t%8s\t%13.5lf\t%10.6lf\t%10.6lf\t%8.0f\t%8.0f\t"
                                 "%7.0f\t%5.1f\t%7.3f\t%6.3f\t%6.4f\t%s\t%20s\n", sPtr->standardStar->AUID, iPtr->light_frame.UT, HJD, x, y, sPtr->skyFlux,
                        sPtr->flux, sPtr->peak, sPtr->fwhm, sPtr->mag, sPtr->magErr, AirMass, iPtr->Filter, imageFileName);
            } else {
                sprintf(Message, "%20s\t%8s\t%13.5lf\t%10.6lf\t%10.6lf\t%8.0f\t%8.0f\t"
                        "%7.0f\t%5.1f\t%7.3f\t%6.3f\t%6.4f\t%s\t%20s\n", sPtr->starID, iPtr->light_frame.UT, HJD, x, y, sPtr->skyFlux,
                        sPtr->flux, sPtr->peak, sPtr->fwhm, sPtr->mag, sPtr->magErr, AirMass, iPtr->Filter, imageFileName);
            }
        fprintf(fptr, "%s", Message);
        fflush(fptr);
            break;
        case PHOTOMETRY_RECORD_TYPE::SCREEN:
            if (sPtr->standardStar != nullptr) {
                sprintf(Message, "%20s %8s %13.5lf %10.6lf %10.6lf %8.0f %8.0f %7.0f %5.1f %7.3f +/- %6.3f %6.4f %s %20s",
                        sPtr->standardStar->AUID, iPtr->light_frame.UT, HJD, sPtr->x, sPtr->y, sPtr->skyFlux, sPtr->flux, sPtr->peak, sPtr->fwhm, sPtr->mag, sPtr->magErr,
                        AirMass, iPtr->Filter, imageFileName);
            } else {
                sprintf(Message, "%20s %8s %13.5lf %10.6lf %10.6lf %8.0f %8.0f %7.0f %5.1f %7.3f +/- %6.3f %6.4f %s %20s",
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


bool doHalfFluxDiameter(IMAGE *Image, STAR *star) {

    FRAME *light;
    int imageMinX, imageMaxX, imageMinY, imageMaxY;
    int minX, maxX, minY, maxY, x, y, ipix, pixval;
    int numPixels, w, h;
    double r, val, medianSky, sigma;
    PIXCELL *PixList, *pptr, *prev, *next;
    char Message[500];

    // Debug values

//    if (autoFocusCalDialog->Debugging) {
//        double delF = autoFocusCalDialog->curFocusPosDebug-autoFocusCalDialog->centerFocusPosDebug;
//        *HFD = 0.0001*delF*delF + 3.0 + QRandomGenerator::global()->generateDouble()/2.0;
//        *starFlux = 100000.0;
//        *skyFlux = 2000.0;
//        return true;
//    }

    // Default values

    star->hfd = -999.0;
    star->skyFlux = -999.0;
    star->flux = -999.0;

    // Get needed image parameters

    light = &Image->light_frame;
    h = Image->light_frame.h;
    w = Image->light_frame.w;
    imageMinX = Image->light_frame.x;
    imageMaxX = Image->light_frame.x + w;
    imageMinY = Image->light_frame.y;
    imageMaxY = Image->light_frame.y + h;

    // Get needed photometry parameters

    minX = int(star->x - photometrySettings.skyOuterRadius + 1);
    if (minX < imageMinX) minX = imageMinX;
    maxX = int(star->x+ photometrySettings.skyOuterRadius + 1);
    if (maxX > imageMaxX) maxX = imageMaxX;

    minY = int(star->y - photometrySettings.skyOuterRadius + 1);
    if (minY < imageMinY) minY = imageMinY;
    maxY = int(star->y + photometrySettings.skyOuterRadius + 1);
    if (maxY > imageMaxY) maxY = imageMaxY;

    // Find median sky pixel value (1st with no cuts)

    PixList = nullptr;
    numPixels = 0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            //ipix = (y-imageMinY) * w + (x-imageMinX);
            ipix = XYtoPixel(light,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
            pixval = light->frame[ipix];
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if ((r >= photometrySettings.skyInnerRadius) &&
                    (r <= photometrySettings.skyOuterRadius)) {
                val = pixval;
                putpixval(val, 0.0, x, y, r, &PixList);
                numPixels++;
            }
        }
    }
    if (PixList == nullptr) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus...\n");
        freepix(PixList);
        return false;
    } else {
        pptr = PixList;
        while ((pptr->next != nullptr) && (ipix < numPixels/2)) {
             pptr = pptr->next;
             ipix++;
        }
        medianSky = pptr->val;
    }

    // Find median sky pixel value (now with cuts)

    pptr = PixList;
    prev = nullptr;
    while (pptr != nullptr) {
        val = pptr->val;
        if (val > 0.0)
            sigma = sqrt(val);
        else
            sigma = 1.0;
        if (abs(val-medianSky)/sigma > photometrySettings.skySigmaCut) {
            if (prev == nullptr) {
                PixList = pptr->next;
                next = pptr->next;
            } else {
                prev->next = pptr->next;
                next = pptr->next;
            }
            free(pptr);
            numPixels--;
            pptr = next;
        } else {
            prev = pptr;
            pptr = pptr->next;
        }
    }
    if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus (after cuts)...\n");
        freepix(PixList);
        return false;
    } else {
        pptr = PixList;
        while ((pptr->next != nullptr) && (ipix < numPixels/2)) {
             pptr = pptr->next;
             ipix++;
        }
        medianSky = pptr->val;
    }
    freepix(PixList);
    PixList = nullptr;

    // Find star flux & setup pixel list for half flux diameter

    numPixels = 0;
    star->flux = 0.0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
            pixval = light->frame[ipix];
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            putpix(double(pixval), double(x), double(y), r, &PixList);
            if (r <= photometrySettings.aperatureRadius) {
                star->flux += pixval;
                numPixels++;
            }
        }
    }

    // compute sky flux inside star aperature

    star->skyFlux = medianSky * numPixels;

    // Subtract sky flux from star

    star->flux -= star->skyFlux;
    if (star->flux <= 0.0) {
        sprintf(Message, "*** WARNING - star flux (%lf) <= 0.0 in photometry...\n", star->flux);
        mainWindow->StatusPrint(Message);
        freepix(PixList);
        return false;
    }

    // Finally, compute the distance from the center where we get half the starFlux

    double halfStarFlux = 0.0;
    int numPixsHalfFlux = 0;

    bool gotHalf = false;
    numPixsHalfFlux = 0;
    halfStarFlux = 0.0;
    pptr = PixList;
    while (pptr != nullptr) {
        pixval = pptr->val;
        halfStarFlux += pixval;
        numPixsHalfFlux++;
        gotHalf = (halfStarFlux-(medianSky*numPixsHalfFlux)) >= star->flux/2.0;
        if (gotHalf) break;
        pptr = pptr->next;
    }
    freepix(PixList);
    PixList = nullptr;

    if (gotHalf)
        star->hfd = pptr->r * 2.0;

    return true;
}

bool doPhotometry(IMAGE *Image, short Window, bool JustPSF, STAR *star) {

    FRAME *light, *dark;
//    unsigned int rx, ry;
    int imageMinX, imageMaxX, imageMinY, imageMaxY;
    int minX, maxX, minY, maxY, x, y, ipix, pixval, centerVal;
    int numPixels, w, h, ntries, hours, degs, mins;
    double r, val, medianSky, sigma, error, fitFlux, fitFWHM, fitSigma, fitX, fitY, ChiSq, rmin, secs;
    double medianSkyRaw, StarFluxRaw, SkyFluxRaw, rawval;
    char buffer[80];
    PIXCELL *PixList, *pptr, *prev, *next;
    double bestFlux, bestFWHM, bestX, bestY, bestChiSq;
    char Message[500];

    // Default values

    fitX = fitY = fitFWHM = 0.0;

    // Get needed image parameters

    light = &Image->light_frame;
    dark  = &Image->dark_frame;
    h = Image->light_frame.h;
    w = Image->light_frame.w;
    imageMinX = Image->light_frame.x;
    imageMaxX = Image->light_frame.x + w;
    imageMinY = Image->light_frame.y;
    imageMaxY = Image->light_frame.y + h;

    // Get needed photometry parameters

    minX = int(star->x - photometrySettings.skyOuterRadius + 1);
    if (minX < imageMinX) minX = imageMinX;
    maxX = int(star->x + photometrySettings.skyOuterRadius + 1);
    if (maxX > imageMaxX) maxX = imageMaxX;

    minY = int(star->y - photometrySettings.skyOuterRadius + 1);
    if (minY < imageMinY) minY = imageMinY;
    maxY = int(star->y + photometrySettings.skyOuterRadius + 1);
    if (maxY > imageMaxY) maxY = imageMaxY;

    // Find median sky pixel value (1st with no cuts)

    PixList = nullptr;
    numPixels = 0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y);
            pixval = light->frame[ipix];
            rawval = 0;
            if (dark->frame != nullptr)
                rawval = dark->frame[ipix];
            if ((rawval > 0) && (rawval < 32767))
                rawval += pixval;
            else
                rawval = pixval + 1400+ccd->Image.light_frame.exposure*0.1; // guesstimate of dark+bias
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if ((r >= photometrySettings.skyInnerRadius) &&
                    (r <= photometrySettings.skyOuterRadius)) {
                val = pixval;
                putpixval(val, rawval, x, y, r, &PixList);
                numPixels++;
            }
        }
    }
    if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus...\n");
        return false;
    } else {
        pptr = PixList;
        for (ipix=0; ipix<(numPixels/2); ipix++) {
            pptr = pptr->next;
        }
        medianSky = pptr->val;
    }

    // Find median sky pixel value (now with cuts)

    pptr = PixList;
    prev = nullptr;
    while (pptr != nullptr) {
        val = pptr->val;
        if (val > 0.0)
            sigma = sqrt(val);
        else
            sigma = 1.0;
        if (abs(val-medianSky)/sigma > photometrySettings.skySigmaCut) {
            if (prev == nullptr) {
                PixList = pptr->next;
                next = pptr->next;
            } else {
                prev->next = pptr->next;
                next = pptr->next;
            }
            free(pptr);
            numPixels--;
            pptr = next;
        } else {
            prev = pptr;
            pptr = pptr->next;
        }
    }
    if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus (after cuts)...\n");
        return false;
    } else {
        pptr = PixList;
        for (ipix=0; ipix<(numPixels/2); ipix++) {
            pptr = pptr->next;
        }
        medianSky = pptr->val;
        medianSkyRaw = pptr->rawval;
    }

    // Fit PSF

    freepix(PixList);
    PixList = nullptr;
    numPixels = 0;
    rmin = 99999.0;
    centerVal = 0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y);
            pixval = light->frame[ipix];
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if (r <= photometrySettings.skyOuterRadius) {
                val = pixval - medianSky;
                putpix(val, x, y, r, &PixList);
                numPixels++;
                if (r < rmin) {
                    rmin = r;
                    centerVal = pixval;
                }
            }
        }
    }

    ChiSq = 99999.0;
    fitSigma = star->hfd/2.34;
    fitFlux = centerVal*(PI2*fitSigma*fitSigma);
    if (numPixels > 0) {
        bestY = bestX = bestFWHM = bestFlux = 0;
        ntries = 0;
        bestChiSq = 9.0e+10;
        do {
            fitX = star->x;
            fitY = star->y;
            FitPSF(PixList, &fitFlux, &fitSigma, &fitX, &fitY, &ChiSq);
            if (ChiSq > 0.0) {
                fitFWHM = fitSigma * 2.34;
                if ((ChiSq > 0.0) && (ChiSq < bestChiSq)) {
                    bestChiSq = ChiSq;
                    bestFWHM = fitFWHM;
                    bestX = fitX;
                    bestY = fitY;
                    bestFlux = fitFlux;
                }
            }
            ntries++;
        } while (ntries < 5);  // was 5 ALS
        if (bestChiSq >= 8.0e+10) {
            sprintf(Message, "*** Warning - PSF Fit failed on star: %20s. (doPhotometry)", star->starID);
            mainWindow->StatusPrint(Message);
        }
        star->fwhm = bestFWHM;
        star->x = bestX;
        star->y = bestY;
        ChiSq = bestChiSq;
        fitFlux = bestFlux;

        // Recompute r distribution w/ new fitted x & y

        freepix(PixList);
        PixList = nullptr;
        numPixels = 0;
        int peak = 0.0;
        for (x=minX; x<=maxX; x++) {
            for (y=minY; y<=maxY; y++) {
                 ipix = XYtoPixel(light,x,y);
                pixval = light->frame[ipix];
                if (pixval > peak)
                    peak = pixval;
                r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
                if (r > 0.0) r = sqrt(r);
                if (r <= photometrySettings.skyOuterRadius) {
                    val = pixval - medianSky;
                    putpix(val, x, y, r, &PixList);
                    numPixels++;
                }
            }
        }
        star->peak = peak;
    }

    if (JustPSF) {
        freepix(PixList);
        return true;
    }

    // Find star flux

    numPixels = 0;
    double StarFlux = StarFluxRaw = 0.0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y);
            pixval = light->frame[ipix];
            rawval = 0;
            if (dark->frame != nullptr)
                rawval = dark->frame[ipix];
            if ((rawval > 0) && (rawval < 32767))
                rawval += pixval;
            else
                rawval = pixval + 1400+ccd->Image.light_frame.exposure*DEFAULTU8300DARKNOISE; // guesstimate of dark+bias
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if (r <= photometrySettings.aperatureRadius) {
                StarFlux += pixval;
                StarFluxRaw += rawval;
                numPixels++;
            }
        }
    }

    // compute sky flux inside star aperature

    double SkyFlux = medianSky * numPixels;
    SkyFluxRaw = medianSkyRaw * numPixels;

    // Subtract sky flux from star

    StarFlux -= SkyFlux;
    if (StarFlux <= 0.0) {
        sprintf(Message, "*** WARNING = star flux (%lf) <= 0.0 on star %20s (doPhotometry)", StarFlux, star->starID);
        mainWindow->StatusPrint(Message);
        freepix(PixList);
        return false;
    }

    // Convert star flux to magnitude & save all measures in star

    star->mag = photometrySettings.zeroPoint - 2.5 * log10(StarFlux) +
                          2.5 * log10(Image->light_frame.exposure);
    star->flux = StarFlux;
    error = sqrt(StarFluxRaw*ccd->gain + SkyFluxRaw*ccd->gain + ccd->readNoise*ccd->readNoise);
    star->magErr = 2.5*log10(1.0 + error / (StarFlux*ccd->gain));
    star->skyFlux = SkyFlux;
    star->measured = true;

    // Show results on current image window, Guiding window, or astrometry window

    switch (Window) {
        case CURRENTIMAGEWINDOW:
            sprintf(buffer, "%5.1f", star->fwhm);
            currentImageWindow->SetStellarPSFFWHM(buffer);
            sprintf(buffer, "%6.1lf", ChiSq);
            currentImageWindow->SetStellarPSFChiSq(buffer);
            sprintf(buffer, "%6.1lf", star->x);
            currentImageWindow->SetStellarPSFX(buffer);
            sprintf(buffer, "%6.1lf", star->y);
            currentImageWindow->SetStellarPSFY(buffer);
            if ((Image->plateSolution.status == 0) || (Image->wcsValid)) {
                Pixel2Equatorial(fitX, fitY, &star->ra, &star->dec);
                ConvertRAtoHMS(star->ra, &hours, &mins, &secs);
                double RADeg = star->ra * 360.0/24.0;
                sprintf(buffer, "%02d:%02d:%04.2f\n%8.4lf", hours, mins, secs, RADeg);
                currentImageWindow->SetStellarPSFRA(buffer);
                ConvertDECtoDMS(star->dec, &degs, &mins, &secs);
                sprintf(buffer, "%03d:%02d:%04.2f\n%8.4lf", degs, mins, secs, star->dec);
                currentImageWindow->SetStellarPSFDEC(buffer);
            } else {
                currentImageWindow->SetStellarPSFRA(" ");
                currentImageWindow->SetStellarPSFDEC(" ");
                star->ra = star->dec = -999.0;
            }

            // Show PSF plot if requested

            if (currentImageWindow->isPSFPlotChecked()) {
                DisplayPSF(PixList, fitFlux, fitFWHM);
            }
            break;
        case GUIDEIMAGEWINDOW:
            sprintf(buffer, "%5.1f", star->fwhm);
//            GuideFrameWindow::FormPtr->SetFWHMTextBox(buffer);
            sprintf(buffer, "%7.2f", fitX);
//            GuideFrameWindow::FormPtr->SetStarXTextBox(buffer);
            sprintf(buffer, "%7.2f", fitY);
//            GuideFrameWindow::FormPtr->SetStarYTextBox(buffer);

            // Show PSF plot if requested

//            if (GuideFrameWindow::FormPtr->PlotCheckBoxChecked()) {
//                DisplayPSF(PixList, fitMax, fitFWHM);
//            }
//            GuideFrameWindow::FormPtr->MarkStar(starX, starY);
            break;
        case ASTROMETRYWINDOWIMAGE:
            sprintf(buffer, "%6.2f", star->fwhm);
            astrometryWindow->SetObjectFWHMLabel(buffer);
            sprintf(buffer, "%6.3f+/-%5.3f", star->mag, star->magErr);
            astrometryWindow->SetObjectMagLabel(buffer);

        // Show PSF plot if requested

//        if (CurrentImageWindow::FormPtr->PlotCheckBoxChecked()) {
//            DisplayPSF(PixList, fitMax, fitFWHM);
//        }

            astrometryWindow->MarkStar(star);
            break;
    }

    freepix(PixList);

    return true;
}


bool FitPSF(PIXCELL *PixList, double *fitFlux, double *fitSigma, double *fitX, double *fitY, double *ChiSq) {

    int NumPoints, i;
    static double covar[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], parms[MAX_NUM_FIT_PARMS];
	static double chisq, ochisq, alambda;
    double x[2000], y[2000], val[2000], sig[2000], delx, dely;
	PIXCELL *pptr;
    bool Success;

    pptr = PixList;
    i = 0;
    while (pptr != nullptr) {
        delx = pptr->x - *fitX;
        dely = pptr->y - *fitY;
        if (delx*delx+dely*dely < 10.0) {
            x[i] = pptr->x;
            y[i] = pptr->y;
            val[i] = pptr->val;
            if (pptr->val > 1.0)
                sig[i] = sqrt(pptr->val);
            else
                sig[i] = 1.0;
            i++;
            if (i > 1999) break;
        }
        pptr = pptr->next;
    }
    NumPoints = i;
    parms[0] = *fitX;    // Starting x & y values to fit
    parms[1] = *fitY;
    parms[2] = *fitSigma;      // Starting sigma;
    parms[3] = *fitFlux;  // Starting content;

    alambda = -1.0;
    fitFunctionType = FIT_FUNCTION_GAUSSIAN2D;
    Success = mrqmin(x,y,val,sig,NumPoints,parms,covar,alpha,&chisq,&alambda, 4);
    if (! Success) {
        *ChiSq = -1.0;
        return false;
    }

    do {
        ochisq = chisq;
        Success = mrqmin(x,y,val,sig,NumPoints,parms,covar,alpha,&chisq,&alambda, 4);
        if (! Success) {
            *ChiSq = -2.0;
            return false;
        }
    } while (((chisq>=ochisq) || (fabs(ochisq-chisq)>1.0)) &&
			 (fabs(log10(alambda)) < 30.0));

    alambda = 0.0;
    Success = mrqmin(x,y,val,sig,NumPoints,parms,covar,alpha,&chisq,&alambda, 4);
    if (! Success) {
        *ChiSq = -3.0;
        return false;
    }
    *fitFlux = parms[3];
    *fitSigma = parms[2];
    *fitX = parms[0];
    *fitY = parms[1];
    *ChiSq = chisq/NumPoints;

    return true;
}


void funcsGaussian2D(double x, double y, double a[4], double *zmod, double dzda[4]) {

    double argx, argy, expx, expy, argx2, argy2;

    argx = (x-a[0])/a[2];
    argx2 = argx*argx;
    argy = (y-a[1])/a[2];
    argy2 = argy*argy;
    if (fabs(argx) > 5.0)
        expx = 0.0;
    else
        expx = exp(-0.5*argx2);
    if (fabs(argy) > 5.0)
        expy = 0.0;
    else
        expy = exp(-0.5*argy2);
    *zmod = a[3]/(PI2*a[2]*a[2])*expx*expy;
    dzda[0] = argx/a[2] * *zmod;
    dzda[1] = argy/a[2] * *zmod;
    dzda[2] = *zmod/a[2]*(argx2 + argy2 - 2.0);
    dzda[3] = *zmod/a[3];
}


void funcsGaussian1D(double x, double a[4], double *zmod, double dzda[4]) {

    double argx, expx, argx2;

    argx = (x-a[0])/a[1];
    argx2 = argx*argx;
    if (fabs(argx) > 5.0)
        expx = 0.0;
    else
        expx = exp(-0.5*argx2);
//    *zmod = a[2]*expx + a[3];
    *zmod = a[2]*expx;
    dzda[0] = *zmod * argx/a[1];
//    dzda[1] = - *zmod*(a[1]*a[1]-x*x+2*a[0]*x - a[0]*a[0])/(a[1]*a[1]*a[1]);
    dzda[1] = *zmod * argx2/a[1];
    dzda[2] = *zmod/a[2];
    dzda[3] = 10.0;
}


void funcs(double x, double y, double a[4], double *zmod, double dzda[4]) {

    switch (fitFunctionType) {
        case FIT_FUNCTION_GAUSSIAN2D:
            funcsGaussian2D(x, y, a, zmod, dzda);
            break;
        case FIT_FUNCTION_GAUSSIAN1D:
            funcsGaussian1D(x, a, zmod, dzda);
            break;
    }
}

#define PI2  6.28318530718


bool mrqmin(double x[], double y[], double z[], double sig[], int ndata,
        double a[MAX_NUM_FIT_PARMS], double covar[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS],
            double alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS],
            double *chisq, double *alambda, int numParms) {

/* Levenberg-Marquardt Method:  attempting to reduce the value of Chi-sq of a
fit between a set of data points x[1..ndata], y[1...ndata], and z[1..ndata]
with individual standard deviations sig[1..ndata], and a nonlinear function
dependent on ma coefficients a[1..ma].  The input array ia[1..ma] indicates
by non-zero entries those components of a that should be fitted for, and by
zero entries those components which should be held fixed at their input values.
The routine returns current best-fit values for the parameters a[1..ma], and
chisq.  The arrays covar[1..ma][1..ma], alpha[1..ma][1..ma] are used as
working space during most iterations.  Supply a routine
funcs(x,y,a,zfit,dzda,ma) that evaluates the fitting function, yfit, its
derivatives dyda[1..ma] with respect to the fitting parameters a at (x,y). On
the first call provide an initial guess for the parameters a, and set alamda
< 0 for initialization (which then sets alambda = 0.001).  If a step succeeds
chisq becomes smaller and alambda decreases by a factor of 10.  If a step
fails alambda grows by a factor of 10.  You must call this routine repeatedly
until convergence is achieved.  Then make one final call with alambda=0, so
that covar[1..ma][1..ma] returns the covariance matrix, and alpha the
curvature matrix.  (Parameters held fixed will return zero covariances)
NOTE: modified for only 4 parameters */

    void covsrt(double **covar, int ma, int ia[], int mfit);

    int j,k;
    static double ochisq, atry[MAX_NUM_FIT_PARMS], beta[MAX_NUM_FIT_PARMS],
            da[MAX_NUM_FIT_PARMS], oneda[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS];
    double temp;

    if (*alambda < 0.0) {            // Initialization
        *alambda = 1.0;
        mrqcof(x,y,z,sig,ndata,a,alpha,beta,chisq, numParms);
        ochisq = *chisq;
        for (j=0; j<numParms; j++)
            atry[j] = a[j];
        for (j=0; j<numParms; j++)
            for (k=0; k<numParms; k++) oneda[j][k] = 0.0;
    }
    temp = 1.0 + *alambda;
    for (j=0; j<numParms; j++) {
        for (k=0; k<numParms; k++) covar[j][k] = alpha[j][k];
        covar[j][j] *= temp;
        oneda[j][0] = beta[j];
    }
    if (! gaussj(covar,oneda, numParms)) {  // terminate fit
        return false;
    }
    da[0] = oneda[0][0];
    da[1] = oneda[1][0];
    da[2] = oneda[2][0];
    da[3] = oneda[3][0];
    if (*alambda == 0.0) {
        // covsrt(covar);
        return true;
    }
    atry[0] = a[0] + da[0];
    atry[1] = a[1] + da[1];
    atry[2] = fabs(a[2]+da[2]);
    atry[3] = a[3] + da[3];
    mrqcof(x,y,z,sig,ndata,atry,covar,da,chisq, numParms);
    if (*chisq < ochisq) {
        *alambda *= 0.1;
        ochisq = *chisq;
        for (j=0; j<4; j++) {
            for (k=0; k<4; k++) alpha[j][k] = covar[j][k];
            beta[j] = da[j];
        }
        a[0] = atry[0];
        a[1] = atry[1];
        a[2] = atry[2];
        a[3] = atry[3];
    } else {
        *alambda *= 10.0;
        *chisq = ochisq;
    }
    return true;
}

void mrqcof(double x[], double y[], double z[], double sig[], int ndata,
            double a[MAX_NUM_FIT_PARMS], double alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], double beta[MAX_NUM_FIT_PARMS], double *chisq, int numParms) {

    int i,j,k;
    double zmod,wt,sig2i,dz,dzda[4];

    for (j=0; j<numParms; j++) {
        for (k=0; k<=j; k++) alpha[j][k] = 0.0;
        beta[j] = 0.0;
    }
    *chisq = 0.0;
    for (i=0; i<ndata; i++) {
        funcs(x[i],y[i],a,&zmod,dzda);
        //    if ((zmod < 0.5) && (z[i]< 0.5)) continue;
        sig2i = sig[i];
        dz = z[i] - zmod;
        for (j=0; j<numParms; j++) {
            wt = dzda[j]*sig2i;
            for (k=0; k<=j; k++) alpha[j][k] += wt*dzda[k];
            beta[j] += dz*wt;
        }
        *chisq += dz*dz/(sig[i]*sig[i]);
    }
    for (j=1; j<numParms; j++)
        for (k=0; k<j; k++) alpha[k][j] = alpha[j][k];
}


#define SWAP(a,b) {temp=(a);(a)=(b);(b)=temp;}

bool gaussj(double a[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], double b[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], int size) {

    static int indxc[MAX_NUM_FIT_PARMS]={0}, indxr[MAX_NUM_FIT_PARMS]={0}, ipiv[MAX_NUM_FIT_PARMS]={0};
    static int i, icol, irow, j, k, l, ll;
    static double big, dum, pivinv, temp;

    ipiv[0] = 0;
    ipiv[1] = 0;
    ipiv[2] = 0;
    ipiv[3] = 0;

    for (i=0; i<size; i++) {
        big = 0.0;
        for (j=0; j<size; j++)
            if (ipiv[j] != 1)
                for (k=0; k<size; k++) {
                    if (ipiv[k] == 0) {
                        if (fabs(a[j][k]) > big) {
                            big = fabs(a[j][k]);
                            irow = j;
                            icol = k;
                        }
                    } else if (ipiv[k] > 1) {
                        //	    printf("\ngaussj: Singular Matrix-1");
                        return false;
                    }
                }
        ++(ipiv[icol]);
        if (irow != icol) {
            for (l=0; l<size; l++) SWAP(a[irow][l],a[icol][l])
            for (l=0; l<size; l++) SWAP(b[irow][l],b[icol][l])
        }
        indxr[i] = irow;
        indxc[i] = icol;
        if (a[icol][icol] == 0.0) {
            //      printf("\ngaussj: Singular Matrix-2");
            return false;
        }
        pivinv = 1.0/a[icol][icol];
        a[icol][icol] = 1.0;
        for (l=0; l<size; l++) a[icol][l] *= pivinv;
        for (l=0; l<size; l++) b[icol][l] *= pivinv;
        for (ll=0; ll<size; ll++)
            if (ll != icol) {
                dum = a[ll][icol];
                a[ll][icol] = 0.0;
                for (l=0; l<size; l++) a[ll][l] -= a[icol][l]*dum;
                for (l=0; l<size; l++) b[ll][l] -= b[icol][l]*dum;
            }
    }
    for (l=size-1; l>=0; l--) {
        if (indxr[l] != indxc[l])
            for (k=0; k<size; k++)
                SWAP(a[k][indxr[l]],a[k][indxc[l]])
    }
    return true;
}

void AutoBumpScope(STAR *starList) {

    char Message[160];
    STAR *sptr, *bptr, *ptr;
    int numStars;
    double delXSum, delYSum, DeltaRA, DeltaDEC, deltaX, deltaY;

    // If 1st time, define base star positions & exit (no bump 1st time)

    mainWindow->StatusPrint("*** DEBUG - Starting AutoBumpScope\n");
    if (baseStarList == nullptr) {
        mainWindow->StatusPrint("*** DEBUG - Saving base star list\n");
        sptr = starList;
        while (sptr != nullptr) {
            bptr = (STAR *) malloc(sizeof(STAR));
            if (bptr == nullptr) {
                mainWindow->StatusPrint("*** Warning - Can' allocate memory for star list,"
                                   "AutoBump scope is turned off\n");
                seriesSettings.AutoBumpScope = false;
                return;
            }
            memcpy(bptr, sptr, sizeof(STAR));
            bptr->next = nullptr;
            bptr->prev = nullptr;
            if (baseStarList == nullptr) {
                baseStarList = bptr;
            } else {
                ptr = baseStarList;
                while (ptr->next != nullptr) {
                    ptr = ptr->next;
                }
                ptr->next = bptr;
                bptr->prev = ptr;
            }
            sptr = sptr->next;
        }
        mainWindow->StatusPrint("*** DEBUG - Got AutoBumpScope\n");
    } else {

        // Computer average star offset in current frame

        bptr = baseStarList;
        sptr = starList;

        delXSum = 0.0;
        delYSum = 0.0;
        numStars = 0;
        mainWindow->StatusPrint("*** DEBUG - Computing average offset\n");
        while (sptr != nullptr) {
            delXSum += sptr->x - bptr->x;
            delYSum += bptr->y - sptr->y;
            numStars++;
            bptr = bptr->next;
            sptr = sptr->next;
        }

        // Average & Covert to arcsecs;

        if (numStars > 0) {
            deltaX = delXSum / numStars;
            deltaY = delYSum / numStars;
        } else {
            deltaX = 0.0;
            deltaY = 0.0;
        }
        sprintf(Message, "*** DEBUG - Offsets: %d %f %f\n",
                numStars, deltaX, deltaY);
        mainWindow->StatusPrint(Message);

        DeltaRA = (deltaX*GuidingSlitSettings.XScale)/cos(ScopeDEC*3.14159/180.0);
        DeltaDEC = (deltaY*GuidingSlitSettings.YScale);

        sprintf(Message, "*** DEBUG - Offsets(arcsec): %d %f %f\n",
                numStars, DeltaRA, DeltaDEC);
        mainWindow->StatusPrint(Message);

        // Move scope

        //    SendTCS200Step(DeltaRA, DeltaDEC);
        //    RunMainIteration(5.0);  // wait 5 secs
    }

    return;
}


void AddToPhotPlot(int starNum, STAR *sptr, char *UT, double HJD, char Filter) {

    static DIFFPHOT diffPhot;
    int hour, min, sec;
    double UTTime;
    char Message[500];

    if (photometryPlotWindow == nullptr) {
        photometryPlotWindow = new PhotometryPlotWindow();
        photometryPlotWindow->ShowTheWindow();
    }

    if ((HJD < 2450000.0) || (HJD > 2500000.0)) {
        sprintf(Message, "*** WARNING - Bad HJD for photometry point: %lf, point not plotted.", HJD);
        mainWindow->StatusPrint(Message);
        return;
    }

    if (starNum == 0) {  // Update plots
        diffPhot.Filter = Filter;
        sscanf(UT, "%2d:%2d:%2d", &hour, &min, &sec);
        UTTime = double(hour) + double(min)/60.0 + double(sec)/3600.0;
        diffPhot.UT = UTTime;
        diffPhot.HJD = HJD;
        diffPhot.next = nullptr;
        diffPhot.prev = nullptr;
        photometryPlotWindow->AddGraphPoint(&diffPhot, true);
        photometryPlotWindow->ShowTheWindow();
    } else {  // Save star mags & errs
        diffPhot.Mag[starNum-1] = sptr->mag;
        diffPhot.MagErr[starNum-1] = sptr->magErr;
    }
    return;
}


void flattenFrame(FRAME *light, FRAME *flat) {

    int ipix, npixels;

    npixels = flat->h*flat->w;

    // Flatten light frame

    for (ipix=0; ipix<npixels; ipix++) {
        light->frame[ipix] =  ushort(
                round(light->frame[ipix]/(double(flat->frame[ipix])/10000.0)));
    }

    // Remove "hot" pixels

//    removeHotPixels(light);

    return;
}

bool updateListStars(IMAGE *Image, STAR *List) {

    char Message[300], AUID[20];
    STAR *sptr;
    FRAME *frame;
    double starX, starY, findRad, failFindPercent, mag;
    int xmin, xmax, ymin, ymax, iFilter;
    int starNum, numNotFound, numShifts, numStars;
    bool Found;
    double sumXShift, sumYShift, aveXShift, aveYShift;

    frame = &Image->light_frame;
    findRad = photometrySettings.findRadius;
    failFindPercent = photometrySettings.failFindPercent;

    sumXShift = sumYShift = 0.0;
    numShifts = 0;
    for (int iPass=0; iPass<2; iPass++) {
        numNotFound = numStars = 0;
        starNum = 1;
        sptr = List;
        while (sptr != nullptr) {

            sptr->found = false;
            numStars++;
            if (ccd->Image.wcsValid) {
                Equatorial2Pixel(sptr->ra, sptr->dec, &sptr->x, &sptr->y);
            }
            starX = sptr->x;
            starY = sptr->y;
            xmin = int(round(starX - findRad));
            xmax = int(round(starX + findRad));
            ymin = int(round(starY - findRad));
            ymax = int(round(starY + findRad));
            iFilter = 0;
            switch(ccd->Image.Filter[0]) {
                case 'B': iFilter = 0; break;
                case 'V': iFilter = 1; break;
                case 'R': iFilter = 2; break;
                case 'I': iFilter = 3; break;
            }
            if (sptr->standardStar != nullptr) {
                mag = sptr->standardStar->mags[iFilter];
                strncpy(AUID, sptr->standardStar->AUID, sizeof(AUID));
            } else {
                mag = sptr->mag;
                strncpy(AUID, "unknown", sizeof(AUID));
            }

            Found = FindStar(frame, xmin, ymin, xmax, ymax, sptr);
            if (! Found) {
                sprintf(Message, "*** WARNING - Can't find star #%d at (%7.2f,%7.2f) (%s, %6.2f) (pass=%d)",
                        starNum, starX, starY, AUID, mag, iPass);
                mainWindow->StatusPrint(Message);
                numNotFound++;
            } else if ((fabs(starX-sptr->x) > findRad) || (fabs(starY-sptr->y) > findRad)) {
                sprintf(Message, "*** WARNING - Star #%d at (%7.2f,%7.2f) shifted by: "
                                " (%5.1f,%5.1f) (%s %6.2f) (pass=%d)",
                        starNum, starX, starY, (starX-sptr->x), (starY-sptr->y), AUID, mag, iPass);
                mainWindow->StatusPrint(Message);
                if (iPass == 0) {
                    sumXShift += (starX-sptr->x);
                    sumYShift += (starY-sptr->y);
                    numShifts++;
                } else {
                    sptr->found = false;
                    numNotFound++;
                }
            } else {
                sprintf(Message, "*** Info - Star #%d at (%7.2f,%7.2f) shifted by: (%7.2f,%7.2f) (%s %6.2f) (pass=%d)",
                        starNum, starX, starY, starX-sptr->x, starY-sptr->y, AUID, mag, iPass);
                mainWindow->StatusPrint(Message);
                starNum++;
                if (iPass == 1) {
                } else {
                    sumXShift += (starX-sptr->x);
                    sumYShift += (starY-sptr->y);
                    numShifts++;
                }
            }
            sptr = sptr->next;
        }
        if (iPass == 0) {
            if (numShifts > 0) {
                aveXShift = sumXShift/numShifts;
                aveYShift = sumYShift/numShifts;
            } else {
                aveXShift = 0.0;
                aveYShift = 0.0;
            }
            sprintf(Message, "*** Info - Average shifts: (%7.2f,%7.2f)", aveXShift, aveYShift);
            mainWindow->StatusPrint(Message);
            sptr = List;
            while (sptr != nullptr) {
                sptr->x -= aveXShift;
                sptr->y -= aveYShift;
                sptr = sptr->next;
            }
        }
    }

    mainWindow->StatusPrint("*** Info - Finished updating star list positions...\n");
    double percentFound = double(numStars - numNotFound)/double(numStars) * 100.0;
    sprintf(Message, "*** Info - Star find percentage: %4.0lf\n", percentFound);
    mainWindow->StatusPrint(Message);
    return (percentFound >= failFindPercent);
}


void DisplayPSF(PIXCELL *PixList, double fitFlux, double fitFWHM) {

    PIXCELL *pptr;
    double xData[2000], yData[2000], maxval, maxr, r;
    double xFit[200], yFit[200];
    int i, numDataPts, numFitPts;

    // Find max and min x & y

    pptr = PixList;
    maxval = -999.0;
    maxr = -999.0;
    i = 0;
    while (pptr != nullptr) {
        if (pptr->val > maxval) {
            maxval = pptr->val;
        }
        if (pptr->r > maxr) {
            maxr = pptr->r;
        }
        yData[i] = pptr->val;
        xData[i++] = pptr->r;
        pptr = pptr->next;
    }
    numDataPts = i;


    i = 0;
    for (r=0.0; r<maxr; r += maxr/100.0) {
        xFit[i] = r;
        yFit[i++] = gaussian2D(fitFlux, fitFWHM/2.34, r);
    }
    numFitPts = i;

    if (dataPlotWindow == nullptr)
        dataPlotWindow = new DataPlotWindow();

    dataPlotWindow->InitGraphs("Star Point Spread Function Plot", "Distance from Centroid (pixels)", "Pixel Value (ADC units)");
    for (i=0; i<numDataPts; i++)
        dataPlotWindow->AddDataPointData(xData[i], yData[i]);
    for (i=0; i<numFitPts; i++)
        dataPlotWindow->AddDataPointFit(xFit[i], yFit[i]);

    dataPlotWindow->ShowTheWindow();

    return;
}


double gaussian2D(double fitFlux, double sigma, double r) {
  double arg, norm;
  double g;

  arg = r / sigma;
  norm = PI*2.0*sigma*sigma;

  g = fitFlux/norm * exp(- 0.5 * arg*arg);

  return g;
}


double gaussian1D(double fitMax, double sigma, double mu, double x) {
  double arg;
  double g;

  arg = (x-mu) / sigma;
  g = fitMax * exp(- 0.5 * arg*arg);

  return g;
}


void ShowDefineListDialog(void) {

	STAR *save_sptr, *list_sptr, *sptr;

	// Create dialog if doesn't exist

    if (defineListDialog == nullptr)
        defineListDialog = new DefineListDialog();

	// Save "old" star list in case of "cancel"

    if (CurrentStarList != nullptr) {
		save_sptr = (STAR *) malloc(sizeof(STAR));
        if (save_sptr == nullptr) {
            mainWindow->StatusPrint("*** WARNING - Can't allocate memory for 'saved' star list...\n");
		} else {
			CurrentStarListSave = save_sptr;
			list_sptr = CurrentStarList;
            memcpy(save_sptr, list_sptr, sizeof(STAR));
            save_sptr->next = save_sptr->prev = nullptr;
            while (list_sptr->next != nullptr) {
				list_sptr = list_sptr->next;
				sptr = (STAR *) malloc(sizeof(STAR));
                if (sptr == nullptr) {
                    mainWindow->StatusPrint("*** WARNING - Can't allocate memory for 'saved' star list...\n");
					break;
				}
                memcpy(sptr, list_sptr, sizeof(STAR));
				save_sptr->next = sptr;
				sptr->prev = save_sptr;
                sptr->next = nullptr;
				save_sptr = sptr;
			}
		}
	}

    defineListDialog->ShowTheDialog();
}


bool AddStar(STAR **starList, STAR *theStarPtr) {

	char buffer[160];
    STAR *sptr, *ptr;
    double min;

    // Allocate memory for new star

	sptr = (STAR *) malloc(sizeof(STAR));
    if (sptr == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't allocate memory for new star...\n");
		return false;
	}

    memcpy(sptr, theStarPtr, sizeof(STAR));
	
    // currentImageWindow->GetStellarPSFX(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->x);
    // currentImageWindow->GetStellarPSFY(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->y);
    // currentImageWindow->GetStellarPSFMax(buffer, sizeof(buffer));
    // sscanf(buffer, "%d", &sptr->max);
    // currentImageWindow->GetStellarPSFFWHM(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->fwhm);
    // currentImageWindow->GetPhotometryMag(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf -/+ %lf", &sptr->mag, &sptr->magErr);
    // currentImageWindow->GetStarFlux(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->flux);
    // currentImageWindow->GetSkyFlux(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->skyFlux);
    // if (ccd->Image.plateSolution.status == 0) {

    // }
	
    // Check if star already in list (choose largest flux)
	
    ptr = *starList;
	min = photometrySettings.minSeparation;
    while (ptr != nullptr) {
		if ((fabs(ptr->x-sptr->x) < min) && (fabs(ptr->y-sptr->y) < min)) {
			if (ptr->flux < sptr->flux) {
				ptr->x = sptr->x;  ptr->y = sptr->y; ptr->max = sptr->max;
				ptr->fwhm = sptr->fwhm; ptr->mag = sptr->mag;
				ptr->magErr = sptr->magErr;
				ptr->flux = sptr->flux; ptr->skyFlux = sptr->skyFlux;
                sprintf(buffer, "*** INFO - Replacing star: (%7.2f,%7.2f), "
                    "max: %d, FWHM: %6.2f", sptr->x, sptr->y, sptr->max, sptr->fwhm);
                mainWindow->StatusPrint(buffer);
			}
            free(sptr);
			return false;
		}
		ptr = ptr->next;
	}
	
    // Add to list
	
    sptr->next = nullptr;
    sptr->prev = nullptr;
	
    if (*starList == nullptr) {
        *starList = sptr;
	} else {
        ptr = *starList;
        while (ptr->next != nullptr) {
			ptr = ptr->next;
		}
		ptr->next = sptr;
		sptr->prev = ptr;
	}
	
    sprintf(buffer, "*** INFO - Adding star: (%7.2f,%7.2f), max: %d, FWHM: %6.2f (%20s)",
            sptr->x, sptr->y, sptr->max, sptr->fwhm, sptr->starID);
    mainWindow->StatusPrint(buffer);
	
	return true;
}


void DeleteStar(STAR **starList) {

    char buffer[120];
    double starX, starY;
    STAR *sptr;

    // Get Current Star's parameters

    currentImageWindow->GetStellarPSFX(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &starX);
    currentImageWindow->GetStellarPSFY(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &starY);

    if (*starList == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't delete star, list is empty...\n");
        return;
    }

    sptr = *starList;
    while (sptr != nullptr) {
        if ((fabs(sptr->x-starX) < 3.0) && (fabs(sptr->y-starY) < 3.0)) {
            if (sptr == *starList) {
                *starList = sptr->next;
                (*starList)->prev = nullptr;
            } else {
                (sptr->prev)->next = sptr->next;
                if (sptr->next != nullptr)
                    (sptr->next)->prev = sptr->prev;
            }
            free(sptr);
            break;
        }
        sptr = sptr->next;
    }

    if (sptr == nullptr) {
        mainWindow->StatusPrint("*** Warning - Could find star in list, not deleted...\n");
    } else {
        sprintf(buffer, "*** INFO - Star at: (%5.1f,%5.1f) was deleted...\n",
                starX, starY);
        mainWindow->StatusPrint(buffer);
    }

    return;
}


void clearListStars(STAR **starList) {

    STAR *sptr, *next;

  sptr = *starList;

  while (sptr != nullptr) {
    next = sptr->next;
    free(sptr);
    sptr = next;
  }

  *starList = nullptr;
  defineListDialog->currentStarNum = 0;

  return;
}


void SetPhotometrySettingsDialogValues(void) {

    photometrySettingsDialog->SetAperatureRadiusSpinBox(photometrySettings.aperatureRadius);
    photometrySettingsDialog->SetAperatureRadiusFWHMSpinBox(photometrySettings.ApFWHMScale);
    photometrySettingsDialog->SetFWHMRadioButton(photometrySettings.AperatureScaledToFWHM);
    photometrySettingsDialog->SetZeroPointMagSpinBox(photometrySettings.zeroPoint);
    photometrySettingsDialog->SetFindRadiusSpinBox(photometrySettings.findRadius);
    photometrySettingsDialog->SetMinPeakSpinBox(int(photometrySettings.minPeak));
    photometrySettingsDialog->SetMaxPeakSpinBox(int(photometrySettings.maxPeak));
    photometrySettingsDialog->SetMinFWHMSpinBox(photometrySettings.minFWHM);
    photometrySettingsDialog->SetMaxFWHMSpinBox(photometrySettings.maxFWHM);
    photometrySettingsDialog->SetMinSeparationSpinBox(int(photometrySettings.minSeparation));
    photometrySettingsDialog->SetSkySigmaCut(photometrySettings.skySigmaCut);
    photometrySettingsDialog->SetSkyInnerRadiusSpinBox(photometrySettings.skyInnerRadius);
    photometrySettingsDialog->SetSkyOuterRadiusSpinBox(photometrySettings.skyOuterRadius);
    photometrySettingsDialog->SetLogDirTextEdit(photometrySettings.logDir);
    photometrySettingsDialog->SetLogFileBaseNameTextEdit(photometrySettings.logBaseName);
    photometrySettingsDialog->SetCCDAutoFormatCheckBox(photometrySettings.logCCDAutoFormat);
    photometrySettingsDialog->SetAAVSOFormatCheckBox(photometrySettings.logAAVSOFormat);

    photometrySettingsDialog->SetPlotResultsCheckBox(photometrySettings.plotResults);
    photometrySettingsDialog->SetAutoFindCheckBox(photometrySettings.autoFind);
    photometrySettingsDialog->SetOffsetSkyCheckBox(photometrySettings.offsetSky);
    photometrySettingsDialog->SetCalibrateCheckBox(photometrySettings.CalibrateImages);
    photometrySettingsDialog->SetInteractiveCheckBox(photometrySettings.Interactive);
}


void GetPhotometrySettingsDialogValues(void) {

    char Message[500];
    char Dir[MAX_DIR_CHARS], BaseName[MAX_OBJECT_NAME_CHARS], NewLogFileName[300], LogFileName[MAX_FILENAME_CHARS];
	int answer;
	FILE *fptr;

    photometrySettings.aperatureRadius = photometrySettingsDialog->GetAperatureRadiusSpinBox();
    photometrySettings.ApFWHMScale = photometrySettingsDialog->GetAperatureRadiusFWHMSpinBox();
    photometrySettings.AperatureScaledToFWHM = photometrySettingsDialog->GetFWHMRadioButton();
    photometrySettings.zeroPoint = photometrySettingsDialog->GetZeroPointMagSpinBox();
    photometrySettings.findRadius = photometrySettingsDialog->GetFindRadiusSpinBox();
    photometrySettings.minPeak = photometrySettingsDialog->GetMinPeakSpinBox();
    photometrySettings.maxPeak = photometrySettingsDialog->GetMaxPeakSpinBox();
    photometrySettings.minFWHM = photometrySettingsDialog->GetMinFWHMSpinBox();
    photometrySettings.maxFWHM = photometrySettingsDialog->GetMaxFWHMSpinBox();
    photometrySettings.minSeparation = photometrySettingsDialog->GetMinSeparationSpinBox();
    photometrySettings.skyInnerRadius = photometrySettingsDialog->GetSkyInnerRadiusSpinBox();
    photometrySettings.skyOuterRadius = photometrySettingsDialog->GetSkyOuterRadiusSpinBox();
    photometrySettings.skySigmaCut = photometrySettingsDialog->GetSkySigmaCut();
    photometrySettings.plotResults = photometrySettingsDialog->GetPlotResultsCheckBox();
    photometrySettings.autoFind = photometrySettingsDialog->GetAutoFindCheckBox();
    photometrySettings.offsetSky = photometrySettingsDialog->GetOffsetSkyCheckBox();
    photometrySettingsDialog->GetLogFileBaseNameTextEdit(&BaseName[0], sizeof(BaseName));
    photometrySettingsDialog->GetLogDirTextEdit(&Dir[0], sizeof(Dir));
    photometrySettings.logCCDAutoFormat = photometrySettingsDialog->GetCCDAutoFormatCheckBox();
    photometrySettings.logAAVSOFormat = photometrySettingsDialog->GetAAVSOFormatCheckBox();
    photometrySettings.CalibrateImages = photometrySettingsDialog->GetCalibrateCheckBox();
    photometrySettings.Interactive = photometrySettingsDialog->GetInteractiveCheckBox();
    photometrySettings.failFindPercent = photometrySettingsDialog->GetFailFindPercent();

	// If not checked, stop logging if logging & close file if open

    strncpy(NewLogFileName, Dir, sizeof(NewLogFileName)-1);
    strncat(NewLogFileName, "/", sizeof(NewLogFileName)-strlen(NewLogFileName)-1);
    strncat(NewLogFileName, BaseName, sizeof(NewLogFileName)-strlen(NewLogFileName)-1);
	
    strncpy(LogFileName, photometrySettings.logDir, sizeof(LogFileName)-1);
    strncat(LogFileName, "/", sizeof(LogFileName)-strlen(LogFileName)-1);
    strncat(LogFileName, photometrySettings.logBaseName, sizeof(LogFileName)-strlen(LogFileName)-1);

	// Open/Close CCDAuto log file

	if (! photometrySettings.logCCDAutoFormat) {    // CCDAuto Format log file
        if (photometrySettings.logCCDAutoFilePtr != nullptr) {
		    fclose(photometrySettings.logCCDAutoFilePtr);
            photometrySettings.logCCDAutoFilePtr = nullptr;
            sprintf(Message, "*** Info - Closed photometry log file: %s\n",
				photometrySettings.logCCDAutoFileName);
            mainWindow->StatusPrint(Message);
		}

		  //  If checked, check for different log file name

	} else {

		if (strcmp(NewLogFileName, LogFileName) != 0) { // If different log file name
            if (photometrySettings.logCCDAutoFilePtr != nullptr) {  // close old log file
				fclose(photometrySettings.logCCDAutoFilePtr);
                photometrySettings.logCCDAutoFilePtr = nullptr;
                sprintf(Message, "*** Info - Closed photometry log file: %s (CCDAuto format)",
					LogFileName);
                mainWindow->StatusPrint(Message);
			}
		}
        strncpy(photometrySettings.logBaseName, BaseName, sizeof(photometrySettings.logBaseName));
        strncpy(photometrySettings.logDir, Dir, sizeof(photometrySettings.logDir));
        strncpy(LogFileName, photometrySettings.logDir, sizeof(LogFileName));
        strncat(LogFileName, "/", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, photometrySettings.logBaseName, sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, "CCDAuto.log", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncpy(photometrySettings.logCCDAutoFileName, LogFileName, sizeof(photometrySettings.logCCDAutoFileName));
        if (photometrySettings.logCCDAutoFilePtr == nullptr) {
            fptr = fopen(LogFileName, "r"); // check if log file exists
            if (fptr != nullptr) {
				fclose(fptr);
                sprintf(Message, "Photometry Log File: %s exists, want to append to it?", LogFileName);
				answer = MessageBox(Message, YESNO, true);
				if (answer != YES) {
					answer = MessageBox("Want to overwrite it?", YESNO, true);
					if (answer != YES) {
						MessageBox("Then change log file name and try again", OKAY, true);
                        mainWindow->StatusPrint("*** Info - Photometry logging remains off\n");
						photometrySettings.logCCDAutoFormat = false;
                        photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
					} else {
                        mainWindow->StatusPrint("*** Info - Overwriting log file...\n");
                        fptr = fopen(LogFileName, "w");
                        if (fptr == nullptr) {
                            sprintf(Message, "*** WARNING - Can't create log file: %s\n", LogFileName);
                            mainWindow->StatusPrint(Message);
							photometrySettings.logCCDAutoFormat = false;
                            photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
						} else {
                            sprintf(Message, "*** Info - Photometry log file %s is open (overwrite)\n",
										LogFileName);
                            mainWindow->StatusPrint(Message);
							photometrySettings.logCCDAutoFilePtr = fptr;
                            fprintf(fptr, "Format: %d\n", CURRENT_PHOTOMETRY_FORMAT);
						}
					}
				} else {
                    fptr = fopen(LogFileName, "a");
                    if (fptr == nullptr) {
                        sprintf(Message, "*** WARNING - Can't open log file %s for appending...\n",
									LogFileName);
                        mainWindow->StatusPrint(Message);
						photometrySettings.logCCDAutoFormat = false;
                        photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
					} else {
                        sprintf(Message, "*** Info - Photometry log file %s is open (append)\n",
									LogFileName);
                        mainWindow->StatusPrint(Message);
						photometrySettings.logCCDAutoFilePtr = fptr;
					}
				}
			} else {
                fptr = fopen(LogFileName, "w");
                if (fptr == nullptr) {
                    sprintf(Message, "*** WARNING - Can't open log file %s for overwriting...\n",
								LogFileName);
                    mainWindow->StatusPrint(Message);
					photometrySettings.logCCDAutoFormat = false;
                    photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
				} else {
                    sprintf(Message, "*** INFO - Photometry log file %s is open (new)\n", LogFileName);
                    mainWindow->StatusPrint(Message);
					photometrySettings.logCCDAutoFilePtr = fptr;
                    fprintf(fptr, "Format: %d\n", CURRENT_PHOTOMETRY_FORMAT);
                }
			}
		}
	}

	// Open/Close AAVSO log file

	if (! photometrySettings.logAAVSOFormat) {    // AAVSO Format log file
        if (photometrySettings.logAAVSOFilePtr != nullptr) {
		    fclose(photometrySettings.logAAVSOFilePtr);
            photometrySettings.logAAVSOFilePtr = nullptr;
            sprintf(Message, "*** Info - Closed photometry log file: %s\n",
				photometrySettings.logAAVSOFileName);
            mainWindow->StatusPrint(Message);
		}

		  //  If checked, check for different log file name

	} else {

		if (strcmp(NewLogFileName, LogFileName) != 0) { // If different log file name
            if (photometrySettings.logAAVSOFilePtr != nullptr) {  // close old log file
				fclose(photometrySettings.logAAVSOFilePtr);
                photometrySettings.logAAVSOFilePtr = nullptr;
                sprintf(Message, "*** Info - Closed photometry log file: %s (AAVSO format)\n",
					LogFileName);
                mainWindow->StatusPrint(Message);
			}
		}
        strncpy(photometrySettings.logBaseName, BaseName, sizeof(photometrySettings.logBaseName)-1);
        strncpy(photometrySettings.logDir, Dir, sizeof(photometrySettings.logDir)-1);
        strncpy(LogFileName, photometrySettings.logDir, sizeof(LogFileName)-1);
        strncat(LogFileName, "/", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, photometrySettings.logBaseName, sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, "AAVSO.log", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncpy(photometrySettings.logAAVSOFileName, LogFileName, sizeof(photometrySettings.logAAVSOFileName)-1);
        if (photometrySettings.logAAVSOFilePtr == nullptr) {
            fptr = fopen(LogFileName, "r"); // check if log file exists
            if (fptr != nullptr) {
				fclose(fptr);
                sprintf(Message, "Photometry Log File: %s exists, want to append to it?", LogFileName);
				answer = MessageBox(Message, YESNO, true);
				if (answer != YES) {
					answer = MessageBox("Want to overwrite it?", YESNO, true);
					if (answer != YES) {
						MessageBox("Then change log file name and try again", OKAY, true);
                        mainWindow->StatusPrint("*** Info - Photometry logging remains off\n");
						photometrySettings.logAAVSOFormat = false;
                        photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
					} else {
                        mainWindow->StatusPrint("*** Info - Overwriting log file...\n");
                        fptr = fopen(LogFileName, "w");
                        if (fptr == nullptr) {
                            sprintf(Message, "*** WARNING - Can't create log file: %s\n", LogFileName);
                            mainWindow->StatusPrint(Message);
							photometrySettings.logAAVSOFormat = false;
                            photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
						} else {
                            sprintf(Message, "*** Info - Photometry log file %s is open (overwrite)\n",
										LogFileName);
                            mainWindow->StatusPrint(Message);
							photometrySettings.logAAVSOFilePtr = fptr;
							photometrySettings.AAVSOPrintHeading = true;
						}
					}
				} else {
                    fptr = fopen(LogFileName, "a");
                    if (fptr == nullptr) {
                        sprintf(Message, "*** WARNING - Can't open log file %s for appending...\n",
									LogFileName);
                        mainWindow->StatusPrint(Message);
						photometrySettings.logAAVSOFormat = false;
                        photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
					} else {
                        sprintf(Message, "*** Info - Photometry log file %s is open (append)\n",
									LogFileName);
                        mainWindow->StatusPrint(Message);
						photometrySettings.logAAVSOFilePtr = fptr;
						photometrySettings.AAVSOPrintHeading =false;
					}
				}
			} else {
                fptr = fopen(LogFileName, "w");
                if (fptr == nullptr) {
                    sprintf(Message, "*** WARNING - Can't open log file %s for overwriting...\n",
								LogFileName);
                    mainWindow->StatusPrint(Message);
					photometrySettings.logAAVSOFormat = false;
                    photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
				} else {
                    sprintf(Message, "*** INFO - Photometry log file %s is open (new)\n", LogFileName);
                    mainWindow->StatusPrint(Message);
					photometrySettings.logAAVSOFilePtr = fptr;
					photometrySettings.AAVSOPrintHeading = true;					
				}
			}
		}
	}
	if (photometrySettings.AAVSOPrintHeading) {
        if (aavsoPhotoDialog == nullptr) {
            aavsoPhotoDialog = new AAVSOPhotoDialog();
            if (! aavsoPhotoDialog->ShowTheDialog())
				return;
		}

	}
}

void ShowPhotometrySettingsDialog(void) {

    if (photometrySettingsDialog == nullptr) {
        photometrySettingsDialog = new PhotometrySettingsDialog();
    }

	SetPhotometrySettingsDialogValues();
    photometrySettingsDialog->ShowTheDialog();
}


void ShowObjectListDialog(void) {

	char buffer[80];
	OBJECT obj;
	OBJNODE *optr;

    if (objectListDialog == nullptr) {
        objectListDialog = new ObjectListDialog();
    }

    // Read in object list from file in case changed

	InitObjectList(objectListFileName);

    // update the dialog components

      // Combo box

    objectListDialog->ClearObjectListComboBox();
	optr = ObjectListHead;
    while (optr != nullptr) {
        objectListDialog->AddObjectNameToList(optr->obj.name);
		optr = optr->next;
	}

    objectListDialog->SetEditCheckBox(false);

    // select object from combo box

	obj = ObjectListHead->obj;
    objectListDialog->SetComboBoxSelectedText(obj.name);

    // Display object's info

    objectListDialog->SetNameTextEdit(obj.name);
    objectListDialog->SetTypeTextEdit(obj.objectType);
    objectListDialog->SetSpectralTypeTextEdit(obj.specType);
    objectListDialog->SetVarTypeTextEdit(obj.varType);
    objectListDialog->SetRATextEdit(obj.ra);
    objectListDialog->SetDECTextEdit(obj.dec);
    sprintf(buffer, "%6.3f", obj.Mags[0]);
    objectListDialog->SetBTextEdit(buffer);
    sprintf(buffer, "%6.3f", obj.Mags[1]);
    objectListDialog->SetVTextEdit(buffer);
    sprintf(buffer, "%6.3f", obj.Mags[2]);
    objectListDialog->SetRTextEdit(buffer);
    sprintf(buffer, "%6.3f", obj.Mags[3]);
    objectListDialog->SetITextEdit(buffer);
    sprintf(buffer, "%15.10lf", obj.Period);
    objectListDialog->SetPeriodTextEdit(buffer);
    sprintf(buffer, "%15.7lf", obj.Epoch);
    objectListDialog->SetEpochTextEdit(buffer);

	ObjectListEditable = false;
    objectListDialog->ShowTheDialog();
}


void RefreshCurrentImageWindow(void) {
    currentImageWindow->repaint();
}


void RefreshPhotometryPlotWindow(void) {

    photometryPlotWindow->repaint();
}


void RefreshPhotometySettingsDialog(void) {

    photometrySettingsDialog->repaint();
}


void DoMainEvents(void) {

    QCoreApplication::processEvents();
}


void DoDarkFrameSeries(void) {

    int i, iframe, sumd, pixval;
    int d[MAXNUMDARKS], m;
    int numFrames, nrows, ncols, npixels, nbytes;
    IMAGE darkFrames[MAXNUMDARKS], *iptr;
 //   unsigned short *DFptr;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    char Message[500], FileName[300];
 //   unsigned short *savePtr;
    bool gotBias, biasNeeded, success;
    double ccd_temp, bias_temp;

    // Check if linked to camera

    if (! ccd->Linked) {
        sprintf(Message, "Can't start dark frames, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return;
    }

    /* Init controls */

    StopSeries = false;
    PauseSeries = false;

    /* Init frames */

    numFrames = darkFrameSettings.numFrames;
    nrows = darkFrameSettings.h;
    ncols = darkFrameSettings.w;
    npixels = nrows*ncols;
    nbytes = npixels * int(sizeof(unsigned short));
    for (iframe=0; iframe<numFrames; iframe++) {
        iptr = &darkFrames[iframe];
        strncpy(iptr->Filter, "C", sizeof(iptr->Filter));
        strncpy(iptr->FileName, "", sizeof(iptr->Filter));
        strncpy(iptr->ObjectName, DARK_FRAME_OBJECT_NAME, sizeof(iptr->ObjectName)-1);
        iptr->dark_frame.whichCCD = darkFrameSettings.whichCCD;
        iptr->dark_frame.binning = darkFrameSettings.binning;
        iptr->dark_frame.x = darkFrameSettings.x;
        iptr->dark_frame.y = darkFrameSettings.y;
        iptr->dark_frame.h = darkFrameSettings.h;
        iptr->dark_frame.w = darkFrameSettings.w;
        iptr->dark_frame.active = false;
        iptr->light_frame.active = false;
        iptr->saved = false;
        iptr->DoFrame[BIAS_INDEX] = false;
        iptr->DoFrame[DARK_INDEX] = true;
        iptr->DoFrame[LIGHT_INDEX] = false;
        iptr->dark_frame.CCDTemp = 999.0;
        iptr->dark_frame.exposure = darkFrameSettings.exposureTime;
        iptr->bias_frame.exposure = biasFrameSettings.exposureTime;
        iptr->dark_frame.time = time_t(0.0);
        iptr->dark_frame.frame = (ushort *) realloc(nullptr, size_t(nbytes));
        iptr->bias_frame.frame = (ushort *) realloc(nullptr, size_t(nbytes));
        iptr->light_frame.frame = iptr->dark_frame.frame;
    }

    // Set the bias frame settings

    gotBias = false;
    switch (darkFrameSettings.biasOption) {
    case CAL_OPTION_AUTOMATIC:
        break;
    case CAL_OPTION_FORCE:
        gotBias = true;
        ccd->Image.DoFrame[BIAS_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    }

    /* Init expose/readout data */

    expose.ccd = ushort(darkFrameSettings.whichCCD);
    expose.abgState = 0;
    expose.exposureTime = ulong(100.0 * darkFrameSettings.exposureTime);
    expose.readoutMode = ushort(darkFrameSettings.binning);
    expose.left = ushort(darkFrameSettings.x);
    expose.top = ushort(darkFrameSettings.y);
    expose.width = ushort(darkFrameSettings.w);
    expose.height = ushort(darkFrameSettings.h);
    readout.ccd = expose.ccd;
    readout.readoutMode = ushort(darkFrameSettings.binning);
    readout.left = ushort(darkFrameSettings.x);
    readout.top = ushort(darkFrameSettings.y);
    readout.width = ushort(darkFrameSettings.w);
    readout.height = ushort(darkFrameSettings.h);

    /* Loop over exposing dark frames */

    ccd->Image.light_frame.w = darkFrameSettings.w;
    ccd->Image.light_frame.h = darkFrameSettings.h;
    if (ccd == &ImagingCCD) {
//        DFptr = ImagingDarkFrame;
    } else if (ccd == &SpectroCCD) {
//        DFptr = SpectroDarkFrame;
    } else {
//        DFptr = TrackingDarkFrame;
    }
    SeriesStarted = true;
    for (iframe=0; iframe<numFrames; iframe++) {

        /* Expose dark */

        sprintf(Message, "%d", iframe+1);
        mainWindow->SetExposureNumberLabel(Message);

        iptr = &darkFrames[iframe];
        sprintf(Message, "Exposing dark frame #%d, %f sec.\n",
            iframe, darkFrameSettings.exposureTime);
        mainWindow->StatusPrint(Message);

        // Get current ccd temp

        success = GetCCDTemperature(ccd, &ccd_temp);
        if (!success) {
            mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure...\n");
            SeriesStarted = false;
            return;
        }
        iptr->dark_frame.CCDTemp = ccd_temp;

        /* Check if bias frame needed */

        if (darkFrameSettings.biasOption == CAL_OPTION_AUTOMATIC) {
            bias_temp = ccd->Image.bias_frame.CCDTemp;
            biasNeeded = ((fabs(bias_temp - ccd_temp) > MAXTEMPDIFF) ||
                (!ccd->Image.bias_frame.active) ||
                (darkFrameSettings.binning != ccd->Image.bias_frame.binning) ||
                (darkFrameSettings.whichCCD != ccd->Image.bias_frame.whichCCD) ||
                (darkFrameSettings.x != ccd->Image.bias_frame.x) ||
                (darkFrameSettings.y != ccd->Image.bias_frame.y) ||
                (darkFrameSettings.w != ccd->Image.bias_frame.w) ||
                (darkFrameSettings.h != ccd->Image.bias_frame.h));
            if (biasNeeded) {
                iptr->DoFrame[BIAS_INDEX] = true;
            } else {
                iptr->DoFrame[BIAS_INDEX] = false;
            }
            gotBias = true;
        } else if (darkFrameSettings.biasOption == CAL_OPTION_FROMFILE) {
            gotBias = readBias(darkFrameSettings.BiasDir, iptr, DARK_INDEX);
            if (!gotBias) {
                sprintf(Message, "*** Warning - Couldn't find compatible bias frame\n"
                    " in directory: %s, forcing bias frame\n", darkFrameSettings.BiasDir);
                mainWindow->StatusPrint(Message);
                iptr->DoFrame[BIAS_INDEX] = true;
                gotBias = true;
            } else {
                iptr->DoFrame[BIAS_INDEX] = false;
            }
        }
        else if (darkFrameSettings.biasOption == CAL_OPTION_FORCE) {
            gotBias = true;
            iptr->DoFrame[BIAS_INDEX] = true;
        }

        CancelCurrentAcquire = false;
//        savePtr = iptr->dark_frame.frame;
//        iptr->dark_frame.frame = DFptr;
        snapImaging(ccd, &expose, &readout, iptr);
//        iptr->dark_frame.frame = savePtr;
//        memcpy(iptr->dark_frame.frame, DFptr, size_t(nbytes));
        if (progressDialog->CancelRequested || StopSeries) {

            // Free up dark frame memory

            for (iframe=0; iframe<numFrames; iframe++) {
                free(darkFrames[iframe].dark_frame.frame);
                free(darkFrames[iframe].bias_frame.frame);
            }
            StopSeries = false;
            SeriesStarted = false;
            return;
        }

        /* subtract out the bias, and adjust the image if required */

        if (gotBias) {
            for (i = readout.width*readout.height; --i >= 0; ) {
                pixval = iptr->dark_frame.frame[i] - iptr->bias_frame.frame[i];
                if (pixval < 0)
                    pixval = 0;
                else if (pixval > 65535)
                    pixval = 65535;
                iptr->dark_frame.frame[i] = ushort(pixval);
            }
        }

        /* Display dark */

        memcpy(ccd->Image.light_frame.frame, iptr->dark_frame.frame, size_t(nbytes));
        loadImageImaging(iptr->dark_frame.frame, iptr->dark_frame.w, iptr->dark_frame.h);


        /* update frame parms */

        iptr->dark_frame.active = true;
        iptr->light_frame.active = true;
        iptr->saved = false;
        if (ccd->filterPosition <= 0) {
            iptr->Filter[0] = 'C';
        }
        else {
            iptr->Filter[0] = filterSet[ccd->filterPosition];
        }
        iptr->Filter[1] = '\000';

        /* Save dark frame if required */

        if (darkFrameSettings.saveEachFrame) {
            if (darkFrameSettings.exposureTime >= 10.0) {
                sprintf(FileName, "%s/Dark%s_%d_%03d.fits",
                    darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
                    int(darkFrameSettings.exposureTime), iframe);
            } else {
                sprintf(FileName, "%s/Dark%s_%dms_%03d.fits",
                    darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
                    int(darkFrameSettings.exposureTime*1000), iframe);
            }
            strncpy(iptr->dark_frame.UT, "", sizeof(iptr->dark_frame.UT)-1);
            strncpy(iptr->dark_frame.UTDATE, "", sizeof(iptr->dark_frame.UTDATE)-1);
            writeFITS(iptr, DARK_INDEX, FileName, iptr->ObjectName);
        }
    }

    /* Combine dark frames */

    for (i=npixels; --i>=0; ) {
        sumd = 0;
        for (iframe=0; iframe<numFrames; iframe++) {
            iptr = &darkFrames[iframe];
            d[iframe] = iptr->dark_frame.frame[i];
            sumd += d[iframe];
        }
        if (darkFrameSettings.combineMethod == 1) {
            m = imedian(d, numFrames);
        } else {
            m = int(double(sumd)/numFrames);
        }
        ccd->Image.dark_frame.frame[i] = ushort(m);
    }
    ccd->Image.dark_frame.active = true;
    ccd->Image.dark_frame.whichCCD = darkFrameSettings.whichCCD;
    ccd->Image.dark_frame.binning = darkFrameSettings.binning;
    ccd->Image.dark_frame.x = darkFrameSettings.x;
    ccd->Image.dark_frame.y = darkFrameSettings.y;
    ccd->Image.dark_frame.w = darkFrameSettings.w;
    ccd->Image.dark_frame.h = darkFrameSettings.h;
    ccd->Image.dark_frame.exposure = darkFrameSettings.exposureTime;
    ccd->Image.dark_frame.CCDTemp = darkFrames[numFrames/2].dark_frame.CCDTemp;
    ccd->Image.dark_frame.AirTemp = darkFrames[numFrames/2].dark_frame.AirTemp;
    ccd->Image.dark_frame.focusPosition = darkFrames[numFrames/2].dark_frame.focusPosition;
    if (ccd->filterPosition <= 0) {
        ccd->Image.Filter[0] = 'C';
    } else {
        ccd->Image.Filter[0] = filterSet[ccd->filterPosition];
    }
    ccd->Image.Filter[1] = '\000';

    /* Write out combined dark frame */

    iptr = &ccd->Image;
    if (darkFrameSettings.exposureTime >= 10.0) {
        sprintf(FileName, "%s/Dark%s_%d.fits",
            darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
            int(darkFrameSettings.exposureTime));
    } else {
        sprintf(FileName, "%s/Dark%s_%dms.fits",
            darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
            int(darkFrameSettings.exposureTime*1000));
    }
    strncpy(iptr->dark_frame.UT, "", sizeof(ccd->Image.dark_frame.UT)-1);
    strncpy(iptr->dark_frame.UTDATE, "", sizeof(ccd->Image.dark_frame.UTDATE)-1);
    strncpy(ccd->Image.ObjectName, DARK_FRAME_OBJECT_NAME, sizeof(ccd->Image.ObjectName)-1);
    iptr->dark_frame.time = darkFrames[0].dark_frame.time;
    writeFITS(&ccd->Image, DARK_INDEX, FileName, ccd->Image.ObjectName);

    // Display combined dark frame

    memcpy(iptr->light_frame.frame, iptr->dark_frame.frame, size_t(nbytes));
    loadImageImaging(iptr->dark_frame.frame, iptr->dark_frame.w, iptr->dark_frame.h);

    // Free up dark frame memory

    for (iframe=0; iframe<numFrames; iframe++) {
        free(darkFrames[iframe].dark_frame.frame);
        free(darkFrames[iframe].bias_frame.frame);
    }
    SeriesStarted = false;

    return;
}


void DoBiasFrameSeries(void) {

    int iframe, sumd, i;
    int b[MAXNUMBIASES], m;
    int numFrames;
    size_t nrows, ncols;
    size_t npixels, nbytes;
    IMAGE biasFrames[MAXNUMBIASES], *iptr;
//    unsigned short *BFptr;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    char Message[160], FileName[300];
//    unsigned short *savePtr;

    // Check if linked to camera

    if (!ccd->Linked) {
        sprintf(Message, "Can't start bias frames, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return;
    }

    /* Init controls */

    StopSeries = false;
    PauseSeries = false;

    /* Init frames */

    numFrames = biasFrameSettings.numFrames;
    nrows = size_t(biasFrameSettings.h);
    ncols = size_t(biasFrameSettings.w);
    npixels = nrows*ncols;
    nbytes = npixels * sizeof(unsigned short);
    for (iframe = 0; iframe<numFrames; iframe++) {
        iptr = &biasFrames[iframe];
        strncpy(iptr->Filter, "C", sizeof(iptr->Filter));
        strncpy(iptr->FileName, "", sizeof(iptr->Filter));
        strncpy(iptr->ObjectName, BIAS_FRAME_OBJECT_NAME, sizeof(iptr->ObjectName)-1);
        iptr->bias_frame.whichCCD = biasFrameSettings.whichCCD;
        iptr->bias_frame.binning = biasFrameSettings.binning;
        iptr->bias_frame.x = biasFrameSettings.x;
        iptr->bias_frame.y = biasFrameSettings.y;
        iptr->bias_frame.h = biasFrameSettings.h;
        iptr->bias_frame.w = biasFrameSettings.w;
        iptr->bias_frame.active = false;
        iptr->dark_frame.active = false;
        iptr->light_frame.active = false;
        iptr->saved = false;
        iptr->DoFrame[BIAS_INDEX] = true;
        iptr->DoFrame[DARK_INDEX] = false;
        iptr->DoFrame[LIGHT_INDEX] = false;
        iptr->bias_frame.CCDTemp = 999.0;
        iptr->bias_frame.exposure = biasFrameSettings.exposureTime;
        iptr->bias_frame.time = time_t(0.0);
        iptr->bias_frame.frame = (ushort *) realloc(nullptr, nbytes);
        iptr->light_frame.frame = iptr->dark_frame.frame = iptr->bias_frame.frame;
    }

    /* Init expose/readout data */

    expose.ccd = ushort(biasFrameSettings.whichCCD);
    expose.abgState = 0;
    expose.exposureTime = ushort(100.0 * biasFrameSettings.exposureTime);
    expose.readoutMode = ushort(biasFrameSettings.binning);
    expose.left = ushort(biasFrameSettings.x);
    expose.top = ushort(biasFrameSettings.y);
    expose.width = ushort(biasFrameSettings.w);
    expose.height = ushort(biasFrameSettings.h);
    readout.ccd = expose.ccd;
    readout.readoutMode = ushort(biasFrameSettings.binning);
    readout.left = ushort(biasFrameSettings.x);
    readout.top = ushort(biasFrameSettings.y);
    readout.width = ushort(biasFrameSettings.w);
    readout.height = ushort(biasFrameSettings.h);

    /* Loop over exposing bias frames */

    ccd->Image.light_frame.w = biasFrameSettings.w;
    ccd->Image.light_frame.h = biasFrameSettings.h;
    if (ccd == &ImagingCCD) {
//        BFptr = ImagingBiasFrame;
    } else if (ccd == &SpectroCCD) {
//        BFptr = SpectroBiasFrame;
    } else {
//        BFptr = TrackingDarkFrame;
    }
    SeriesStarted = true;
    iptr = nullptr;
    for (iframe = 0; iframe<numFrames; iframe++) {

        /* Expose bias */

        sprintf(Message, "%d", iframe + 1);
        mainWindow->SetExposureNumberLabel(Message);

        iptr = &biasFrames[iframe];
        sprintf(Message, "Exposing bias frame #%d, %f sec.\n",
            iframe, biasFrameSettings.exposureTime);
        mainWindow->StatusPrint(Message);
        CancelCurrentAcquire = false;
//        savePtr = iptr->bias_frame.frame;
//        iptr->bias_frame.frame = BFptr;
        snapImaging(ccd, &expose, &readout, iptr);
//        iptr->bias_frame.frame = savePtr;
//        memcpy(iptr->bias_frame.frame, BFptr, nbytes);
        if (progressDialog->CancelRequested || StopSeries) {

            // Free up bias frame memory

            for (iframe = 0; iframe<numFrames; iframe++) {
                free(biasFrames[iframe].bias_frame.frame);
            }
            StopSeries = false;
            SeriesStarted = false;
            return;
        }

        /* Display bias */

        memcpy(ccd->Image.light_frame.frame, iptr->bias_frame.frame, nbytes);
        loadImageImaging(iptr->bias_frame.frame, iptr->bias_frame.w, iptr->bias_frame.h);

        /* update frame parms */

        iptr->bias_frame.active = true;
        iptr->bias_frame.active = true;
        iptr->saved = false;
        if (ccd->filterPosition <= 0) {
            iptr->Filter[0] = 'C';
        } else {
            iptr->Filter[0] = filterSet[ccd->filterPosition];
        }
        iptr->Filter[1] = '\000';

        /* Save bias frame if required */

        if (biasFrameSettings.saveEachFrame) {
            sprintf(FileName, "%s/Bias%s_%03d.fits",
                    biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning], iframe);
//            if (biasFrameSettings.exposureTime >= 10.0) {
//                sprintf(FileName, "%s/Bias%s_%d_%03d.fits",
//                    biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//                    int(biasFrameSettings.exposureTime), iframe);
//            } else {
//                sprintf(FileName, "%s/Bias%s_%dms_%03d.fits",
//                    biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//                    int(biasFrameSettings.exposureTime * 1000), iframe);
//            }
            strncpy(iptr->bias_frame.UT, "", sizeof(iptr->bias_frame.UT)-1);
            strncpy(iptr->bias_frame.UTDATE, "", sizeof(iptr->bias_frame.UTDATE)-1);
            iptr->bias_frame.active = true;
            writeFITS(iptr, BIAS_INDEX, FileName, iptr->ObjectName);
        }
    }

    /* Combine bias frames */

    for (i = int(npixels); --i >= 0; ) {
        sumd = 0;
        for (iframe = 0; iframe<numFrames; iframe++) {
            iptr = &biasFrames[iframe];
            b[iframe] = iptr->bias_frame.frame[i];
            sumd += b[iframe];
        }
        if (biasFrameSettings.combineMethod == 1) {
            m = imedian(b, numFrames);
        }
        else {
            m = int(double(sumd) / numFrames);
        }
        ccd->Image.bias_frame.frame[i] = ushort(m);
    }
    ccd->Image.bias_frame.active = true;
    ccd->Image.bias_frame.whichCCD = biasFrameSettings.whichCCD;
    ccd->Image.bias_frame.binning = biasFrameSettings.binning;
    ccd->Image.bias_frame.x = biasFrameSettings.x;
    ccd->Image.bias_frame.y = biasFrameSettings.y;
    ccd->Image.bias_frame.w = biasFrameSettings.w;
    ccd->Image.bias_frame.h = biasFrameSettings.h;
    ccd->Image.bias_frame.exposure = biasFrameSettings.exposureTime;
    ccd->Image.bias_frame.CCDTemp = biasFrames[numFrames / 2].bias_frame.CCDTemp;
    ccd->Image.bias_frame.AirTemp = biasFrames[numFrames / 2].bias_frame.AirTemp;
    ccd->Image.bias_frame.focusPosition = biasFrames[numFrames / 2].bias_frame.focusPosition;

    /* Write out combined bias frame */

    iptr = &ccd->Image;
    sprintf(FileName, "%s/Bias%s.fits",
            biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning]);
//    if (biasFrameSettings.exposureTime >= 10.0) {
//        sprintf(FileName, "%s/Bias%s_%d.fits",
//            biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//            int(biasFrameSettings.exposureTime));
//    } else {
//        sprintf(FileName, "%s/Bias%s_%dms.fits",
//            biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//            int(biasFrameSettings.exposureTime * 1000));
//    }
    strncpy(ccd->Image.bias_frame.UT, "", sizeof(iptr->bias_frame.UT)-1);
    strncpy(ccd->Image.bias_frame.UTDATE, "", sizeof(iptr->bias_frame.UTDATE)-1);
    strncpy(ccd->Image.ObjectName, BIAS_FRAME_OBJECT_NAME, sizeof(ccd->Image.ObjectName)-1);
    iptr->bias_frame.time = biasFrames[0].bias_frame.time;
    iptr->bias_frame.active = true;
    writeFITS(&ccd->Image, BIAS_INDEX, FileName, ccd->Image.ObjectName);

    // Display combined bias frame

    memcpy(iptr->light_frame.frame, iptr->bias_frame.frame, nbytes);
    loadImageImaging(iptr->bias_frame.frame, iptr->bias_frame.w, iptr->bias_frame.h);

    // Free up bias frame memory

    for (iframe = 0; iframe<numFrames; iframe++) {
        free(biasFrames[iframe].dark_frame.frame);
    }
    SeriesStarted = false;

    return;

}


int imedian(int *data, int num) {

    int max, i, j, jmax;
    int list[100], temp[100];

    memcpy(temp, data, ulong(num)*sizeof(int));
    jmax = 0;
    for (i=0; i<num; i++) {
        max = 0;
        for (j=0; j<num; j++) {
            if (temp[j] > max) {
                jmax = j;
                max = temp[j];
            }
        }
        list[i] = max;
        temp[jmax] = 0;
    }
    return list[num/2];
}

/*
bool GetAFolder(const char *description, char *folder) {

    QString buffer, InitFolder;

    buffer = QString(description);
    InitFolder = QString(folder);

    QString dirPath = QFileDialog::getExistingDirectory(nullptr, buffer, InitFolder);

    return true;
}
*/

void DoFlatFrameSeries(void) {

    unsigned short *saveptr;
    bool darkNeeded, biasNeeded, gotDark, gotBias, success;
    int iframe, sumd, ifilter, status;
    int pixval;
    int numFrames, nrows, ncols;
    size_t npixels, nbytes;
    double sumpixval;
    int d[MAXNUMFLATS], m;
    double eTime, meanpixval, normpixval;
    FLATNODE *ffptr, *next;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    char Message[500], FileName[300];
    double ccd_temp=0, dark_temp=0, bias_temp=0;

    /* Check if linked to camera */

    if (!ccd->Linked) {
        sprintf(Message, "Can't start flat frames, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return;
    }

    // Init control flags

    PauseSeries = false;
    StopSeries = false;

    // Set general settings

    ccd->FlatImage.DoFrame[DARK_INDEX] = true;
    ccd->FlatImage.DoFrame[LIGHT_INDEX] = true;
    ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
    ccd->FlatImage.light_frame.binning = flatFrameSettings.binning;
    ccd->FlatImage.light_frame.whichCCD = flatFrameSettings.whichCCD;
    ccd->FlatImage.light_frame.x = ccd->Image.light_frame.x = flatFrameSettings.x;
    ccd->FlatImage.light_frame.y = ccd->Image.light_frame.y = flatFrameSettings.y;
    ccd->FlatImage.light_frame.w = ccd->Image.light_frame.w = flatFrameSettings.w;
    ccd->FlatImage.light_frame.h = ccd->Image.light_frame.h = flatFrameSettings.h;
    strncpy(ccd->FlatImage.ObjectName, FLAT_FRAME_OBJECT_NAME, sizeof(ccd->FlatImage.ObjectName)-1);

    // Set the bias frame settings

    gotBias = false;
    switch (flatFrameSettings.biasOption) {
        case CAL_OPTION_AUTOMATIC:
            break;
        case CAL_OPTION_FORCE:
            gotBias = true;
            ccd->FlatImage.DoFrame[BIAS_INDEX] = true;
            break;
        case CAL_OPTION_FROMFILE:
            ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
            break;
        case CAL_OPTION_DONTDO:
            gotBias = false;
            ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
            break;
    }

    // Set the dark frame settings

    gotDark = false;
    switch (flatFrameSettings.darkOption) {
    case CAL_OPTION_AUTOMATIC:
        break;
    case CAL_OPTION_FORCE:
        gotDark = true;
        ccd->FlatImage.DoFrame[DARK_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->FlatImage.DoFrame[DARK_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        gotDark = false;
        ccd->FlatImage.DoFrame[DARK_INDEX] = false;
        break;
    }

    /* Init frames */

    numFrames = flatFrameSettings.numFrames;
    nrows = flatFrameSettings.h;
    ncols = flatFrameSettings.w;
    npixels = size_t(nrows*ncols);
    nbytes = npixels * sizeof(unsigned short);

    /* If reusing dark frame, copy it from Image frame if active */

    if ((flatFrameSettings.darkOption == CAL_OPTION_AUTOMATIC) && (ccd->Image.dark_frame.active)) {
        saveptr = ccd->FlatImage.dark_frame.frame;
        memcpy(&ccd->FlatImage.dark_frame, &ccd->Image.dark_frame, sizeof(FRAME));
        ccd->FlatImage.dark_frame.frame = saveptr;
        memcpy(ccd->FlatImage.dark_frame.frame, ccd->Image.dark_frame.frame, nbytes);
    }

    /* Init expose/readout data */

    expose.ccd = ushort(flatFrameSettings.whichCCD);
    expose.abgState = 0;
    expose.readoutMode = ushort(flatFrameSettings.binning);
    expose.left = ushort(flatFrameSettings.x);
    expose.top = ushort(flatFrameSettings.y);
    expose.width = ushort(flatFrameSettings.w);
    expose.height = ushort(flatFrameSettings.h);
    readout.ccd = expose.ccd;
    readout.readoutMode = ushort(flatFrameSettings.binning);
    readout.left = ushort(flatFrameSettings.x);
    readout.top = ushort(flatFrameSettings.y);
    readout.width = ushort(flatFrameSettings.w);
    readout.height = ushort(flatFrameSettings.h);

    /* Loop over exposing flat frames */

    SeriesStarted = true;
    for (ifilter=0; ifilter<NUMFILTERS; ifilter++) {

        /* If filter not required, skip it */

        if (! flatFrameSettings.filterSeq.Use[ifilter])
            continue;

        sprintf(Message, "*** Info - Doing filter: %c, exposures: %7.2f sec\n",
            filterSet[ifilter], flatFrameSettings.filterSeq.exposures[ifilter]);
        mainWindow->StatusPrint(Message);
        sprintf(Message, "Running Flats: %c", filterSet[ifilter]);
        mainWindow->SetCurrentSeriesStatusLabel(Message);

        /* Set the filter position */

        int position = ifilter+1;
        doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
        usleep(1000000);

        for (iframe=0; iframe<numFrames; iframe++) {

            sprintf(Message, "%d", iframe+1);
            mainWindow->SetExposureNumberLabel(Message);

            // Get current ccd temp

            ccd_temp = 0;
            success = GetCCDTemperature(ccd, &ccd_temp);
            if (!success) {
                mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure...\n");
                SeriesStarted = false;
                return;
            }
            ccd->FlatImage.light_frame.CCDTemp = ccd_temp;

            // Get current air temp

            double airTemp;
            success = doFocuserGetTemperature(&airTemp);
            if (!success) {
                mainWindow->StatusPrint("*** WARNING - Can't get air temperature from focuser.\n");
                airTemp = -999.0;
            }
            ccd->FlatImage.light_frame.AirTemp = airTemp;

            // Get current focus position

            int focusPosition;
            success = doFocuserGetPosition(&focusPosition);
            if (!success) {
                mainWindow->StatusPrint("*** WARNING - Can't get focuser position.\n");
                focusPosition = -9999.0;
            }
            ccd->FlatImage.light_frame.focusPosition = focusPosition;

            /* Check if bias frame needed */

            eTime = flatFrameSettings.filterSeq.exposures[ifilter];
            if (flatFrameSettings.biasOption == CAL_OPTION_AUTOMATIC) {
                bias_temp = ccd->FlatImage.bias_frame.CCDTemp;
                biasNeeded = ((fabs(bias_temp-ccd_temp) > MAXTEMPDIFF) ||
                              (! ccd->FlatImage.bias_frame.active) ||
                              (flatFrameSettings.binning != ccd->FlatImage.bias_frame.binning) ||
                              (flatFrameSettings.whichCCD != ccd->FlatImage.bias_frame.whichCCD) ||
                              (flatFrameSettings.x != ccd->FlatImage.bias_frame.x) ||
                              (flatFrameSettings.y != ccd->FlatImage.bias_frame.y) ||
                              (flatFrameSettings.w != ccd->FlatImage.bias_frame.w) ||
                              (flatFrameSettings.h != ccd->FlatImage.bias_frame.h));
                if (biasNeeded) {
                    ccd->FlatImage.DoFrame[BIAS_INDEX] = true;
                } else {
                    ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
                }
                gotBias = true;
            } else if (flatFrameSettings.biasOption == CAL_OPTION_FROMFILE) {
                ccd->FlatImage.light_frame.exposure = eTime;
                ccd->FlatImage.bias_frame.exposure = biasFrameSettings.exposureTime;
                gotBias = readBias(flatFrameSettings.BiasDir, &ccd->FlatImage, LIGHT_INDEX);
                if (! gotBias) {
                    sprintf(Message, "*** Warning - Couldn't find compatible bias frame\n"
                        " in directory: %s, aborting\n", flatFrameSettings.BiasDir);
                    mainWindow->StatusPrint(Message);
                    FlatFrameHead = nullptr;
                    SeriesStarted = false;
                    return;
                 } else {
                    ccd->Image.DoFrame[BIAS_INDEX] = false;
                }
            }

            /* Check if dark frame needed */

            if (flatFrameSettings.darkOption == CAL_OPTION_AUTOMATIC) {
                dark_temp = ccd->FlatImage.dark_frame.CCDTemp;
                darkNeeded = ((fabs(dark_temp - ccd_temp) > MAXTEMPDIFF) ||
                    (!ccd->FlatImage.dark_frame.active) ||
                    (abs(ccd->FlatImage.dark_frame.exposure-eTime) < 0.01) ||
                    (flatFrameSettings.binning != ccd->FlatImage.dark_frame.binning) ||
                    (flatFrameSettings.whichCCD != ccd->FlatImage.dark_frame.whichCCD) ||
                    (flatFrameSettings.x != ccd->FlatImage.dark_frame.x) ||
                    (flatFrameSettings.y != ccd->FlatImage.dark_frame.y) ||
                    (flatFrameSettings.w != ccd->FlatImage.dark_frame.w) ||
                    (flatFrameSettings.h != ccd->FlatImage.dark_frame.h));
                if (darkNeeded) {
                    ccd->FlatImage.DoFrame[DARK_INDEX] = true;
                } else {
                    ccd->FlatImage.DoFrame[DARK_INDEX] = false;
                }
                gotDark = true;
            } else if (flatFrameSettings.darkOption == CAL_OPTION_FROMFILE) {
                ccd->FlatImage.light_frame.exposure = eTime;
                gotDark = readDark(flatFrameSettings.DarkDir, &ccd->FlatImage);
                if (!gotDark) {
                    sprintf(Message, "*** Warning - Couldn't find compatible dark frame\n"
                        " in directory: %s, aborting\n", flatFrameSettings.DarkDir);
                    mainWindow->StatusPrint(Message);
                    FlatFrameHead = nullptr;
                    SeriesStarted = false;
                    return;
                } else {
                    ccd->Image.DoFrame[DARK_INDEX] = false;
                }
            }

            /* Expose flat */

            expose.exposureTime = ushort(100.0 * eTime);
            CancelCurrentAcquire = false;
            snapImaging(ccd, &expose, &readout, &ccd->FlatImage);
            if (progressDialog->CancelRequested || StopSeries) {
                ffptr = FlatFrameHead;    /* Free flat frame memory */
                while (ffptr != nullptr) {
                    next = ffptr->next;
                    if (ffptr->Image.light_frame.frame != nullptr) {
                        free(ffptr->Image.light_frame.frame);
                    }
                    if (ffptr->Image.dark_frame.frame != nullptr) {
                        free(ffptr->Image.dark_frame.frame);
                    }
                    free(ffptr);
                    ffptr = next;
                }
                FlatFrameHead = nullptr;
                SeriesStarted = false;
                return;
            }

            /* subtract out the bias, and adjust the image if required */

            if (gotBias) {
                for (long i = readout.width*readout.height; --i >= 0; ) {
                    pixval = ccd->FlatImage.light_frame.frame[i] - ccd->FlatImage.bias_frame.frame[i];
                    if (pixval < 0)
                        pixval = 0;
                    else if (pixval > 65535)
                        pixval = 65535;
                    ccd->FlatImage.light_frame.frame[i] = ushort(pixval);
                }
            }

            /* subtract out the dark, and adjust the image if required */

            if (gotDark) {
                for (long i = readout.width*readout.height; --i >= 0; ) {
                    pixval = ccd->FlatImage.light_frame.frame[i] - ccd->FlatImage.dark_frame.frame[i];
                    if (pixval < 0)
                        pixval = 0;
                    else if (pixval > 65535)
                        pixval = 65535;
                    ccd->FlatImage.light_frame.frame[i] = ushort(pixval);
                }
            }

            /* Save current flat in memory */

            if (FlatFrameHead == nullptr) {
                FlatFrameHead = (FLATNODE *) malloc(sizeof(FLATNODE));
                ffptr = FlatFrameHead;
                ffptr->next = nullptr;
            } else {
                ffptr = FlatFrameHead;
                while (ffptr->next != nullptr)
                    ffptr = ffptr->next;
                ffptr->next = (FLATNODE *) malloc(sizeof(FLATNODE));
                ffptr = ffptr->next;
                ffptr->next = nullptr;
            }
            memcpy(&ffptr->Image, &ccd->FlatImage, sizeof(IMAGE));
            ffptr->Image.light_frame.frame = (ushort *) malloc(nbytes);
            memcpy(ffptr->Image.light_frame.frame, ccd->FlatImage.light_frame.frame, nbytes);
            ffptr->Image.dark_frame.frame = (ushort *) malloc(nbytes);
            memcpy(ffptr->Image.dark_frame.frame, ccd->FlatImage.dark_frame.frame, nbytes);
            ffptr->Image.saved = false;
            ffptr->Image.Filter[0] = filterSet[ifilter];
            ffptr->Image.Filter[1] = '\000';

            /* Normalize flat using mean */

            sumpixval = 0.0;
            for (long i = readout.width*readout.height; --i >= 0; ) {
                sumpixval += ffptr->Image.light_frame.frame[i];
            }
            meanpixval = double(sumpixval) / (readout.width*readout.height);

            int numDeviants = 0;
            for (long i = readout.width*readout.height; --i >= 0; ) {
                normpixval = double(ffptr->Image.light_frame.frame[i]) / meanpixval;
                if (normpixval > 6.0) {
                    numDeviants++;
                    if (numDeviants < 5)
                        mainWindow->StatusPrint("*** WARNING - Got > 6.0 while normalizing flat\n");
                    normpixval = 6.0;
                }
                ffptr->Image.light_frame.frame[i] = ushort(normpixval * 10000.0);
            }

            /* Display flat */

            loadImageImaging(ffptr->Image.light_frame.frame, ffptr->Image.light_frame.w,
                             ffptr->Image.light_frame.h);

            /* Save flat frame if required */

            if (flatFrameSettings.saveEachFrame) {
                sprintf(FileName, "%s/Flat%s%03d%c.fits", flatFrameSettings.imageDir,
                        binningString[ffptr->Image.light_frame.binning],
                        iframe, filterSet[ifilter]);
                ffptr->Image.light_frame.UT[0] = '\0';
                ffptr->Image.light_frame.UTDATE[0] = '\0';
                writeFITS(&ffptr->Image, LIGHT_INDEX, FileName, ffptr->Image.ObjectName);
            }

            /* Save dark frame if required */

            if ((flatFrameSettings.saveEachDark) && (flatFrameSettings.darkOption != 4)) {
                sprintf(FileName, "%s/Dark%s%03d%c.fits", flatFrameSettings.imageDir,
                        binningString[ffptr->Image.dark_frame.binning],
                        iframe, filterSet[ifilter]);
                ffptr->Image.dark_frame.UT[0] = '\0';
                ffptr->Image.dark_frame.UTDATE[0] = '\0';
                writeFITS(&ffptr->Image, DARK_INDEX, FileName, DARK_FRAME_OBJECT_NAME);
            }
        }

        /* Combine flat frames */

        for (long i=long(npixels); --i>=0; ) {
            sumd = 0;
            ffptr = FlatFrameHead;
            iframe = 0;
            while (ffptr != nullptr) {
                d[iframe] = ffptr->Image.light_frame.frame[i];
                sumd += d[iframe++];
                ffptr = ffptr->next;
            }
            m = 0;
            if (flatFrameSettings.combineMethod == 1) {
                m = imedian(d, numFrames);
            } else if (flatFrameSettings.combineMethod == 2) {
                m = int(double(sumd)/numFrames);
            } else if (flatFrameSettings.combineMethod == 3) {
                m = int(sumd);
            }
            ccd->FlatImage.light_frame.frame[i] = ushort(m);
        }

        /* Update current flat frame in memory */

        ccd->FlatImage.light_frame.whichCCD = flatFrameSettings.whichCCD;
        ccd->FlatImage.light_frame.binning = flatFrameSettings.binning;
        ccd->FlatImage.light_frame.x = flatFrameSettings.x;
        ccd->FlatImage.light_frame.y = flatFrameSettings.y;
        ccd->FlatImage.light_frame.w = flatFrameSettings.w;
        ccd->FlatImage.light_frame.h = flatFrameSettings.h;
        ccd->FlatImage.light_frame.active = true;
        ccd->FlatImage.Filter[0] = filterSet[ifilter];
        ccd->FlatImage.Filter[1] = 0;

        /* Write out combined flat frame */

        sprintf(FileName, "%s/Flat%s%c.fits", flatFrameSettings.imageDir,
                binningString[flatFrameSettings.binning], filterSet[ifilter]);
        ccd->FlatImage.light_frame.UT[0] = '\0';
        ccd->FlatImage.light_frame.UTDATE[0] = '\0';
        writeFITS(&ccd->FlatImage, LIGHT_INDEX, FileName, ccd->FlatImage.ObjectName);

        /* Free flat frame memory */

        ffptr = FlatFrameHead;
        while (ffptr != nullptr) {
            next = ffptr->next;
            if (ffptr->Image.light_frame.frame != nullptr) {
                free(ffptr->Image.light_frame.frame);
            }
            if (ffptr->Image.dark_frame.frame != nullptr) {
                free(ffptr->Image.dark_frame.frame);
            }
            free(ffptr);
            ffptr = next;
        }
        FlatFrameHead = nullptr;
    }

    /* Save last dark frame, it might be useful */

    if (ccd->FlatImage.dark_frame.active) {
//		ccd->Image.dark_frame.frame = (unsigned short *) realloc(ccd->Image.dark_frame.frame, nbytes);
        saveptr = ccd->Image.dark_frame.frame;
        memcpy(&ccd->Image.dark_frame,&ccd->FlatImage.dark_frame, sizeof(FRAME));
        ccd->Image.dark_frame.frame = saveptr;
        memcpy(ccd->Image.dark_frame.frame,ccd->FlatImage.dark_frame.frame, nbytes);
    }

    /* Display combined flat */

    loadImageImaging(ccd->Image.light_frame.frame, ccd->FlatImage.light_frame.w, ccd->Image.light_frame.h);
    SeriesStarted = false;

    return;
}


/*=======================================================================}
{*  Procedure julian_day                                                *}
{*  Calling Parameters: None                                            *}
{*  Return Parameters: jd                                               *}
{*  Reference: "Astronomical Algorithms"  Page 59                       *}
{*  Description: JULIAN_DAY returns the julian day for the current      *}
{*    system calendar date and time.                                    *}
{*======================================================================*/

void JulianDay(int year, int month, int day, int hour, int minute,
           int second, int sec100, double *jd) {

    int A, B, m, y;
    double d;

    DecimalDay(day,hour,minute,second,sec100,&d);
    month++;  // correct for 0-11 instead of 1-12
    if (month > 2) {
        y = year;
        m = month;
    } else {
        y = year-1;  // was y = year - 1
        m = month+12;  // was m = month + 12;
    }

    A = y / 100;

    if ((year <= 1582) ||
            ((year == 1582) &&
             ((month <= 10) ||
              ((month == 10) && (day <= 4)))))
        B = 0;
    else
        B = 2 - A + A / 4;

    *jd = floor(365.25 * (y + 4716)) +
            floor(30.6001 * (m + 1)) + d + B - 1524.5;
}


/*=======================================================================}
{*  Procedure decimal_day                                               *}
{*  Calling Parameters: none                                            *}
{*  Return Parameters: dec_day                                          *}
{*  Reference: David Genet                                              *}
{*  Description: DECIMAL_DAY returns the day and the fractional part    *}
{*     of a day for the current system date and time.                   *}
{*======================================================================*/

void DecimalDay(int day, int hour, int minute, int second, int sec100,
        double *DecDay) {

    double FracDay;
    long int TempHour;

    TempHour = long(hour);    //for the muliplication by 3600 to prevent overflow
    FracDay  = (TempHour*3600.0+minute*60.0+second+sec100/100.0)/86400.0;
    *DecDay = day+FracDay;
}


/*=======================================================================}
{*  Procedure LMST                                                      *}
{*  Calling Parameters: None                                            *}
{*  Return Parameters: lst                                              *}
{*  Reference: "Astronomical Algorithms"  Page 83 Formulas 11.1 & 11.4  *}
{*  Description: LMST returns the current mean sidereal time for the    *}
{*    location specified by the global variable site_longitude and the  *}
{*    passed julian date.                                               *}
{*======================================================================*/

void lmst(double julian_date, double *lst) {

#define num1 280.46061837

    double t; // number of Julian centuries since j2000
    double Theta, Theta1; // IAU convention for mean sidereal time at Greenwhich at 0h UT
    double num2, num3, num4, gmst;
    long x;

    t = (julian_date-2451545.0)/36525.0;
    num2 = 360.98564736629*(julian_date-2451545.0);
    num3 = t*t*0.000387933;
    num4 = -(t*t*t)/38710000.0;
    Theta1 = num1+num2+num3+num4;

    Theta = 0;
    if (Theta1 < 0) {
        x = long(-floor(Theta1/360.0) - 1);
        Theta = ((x+1)*360)+Theta1;
    }

    if (Theta1 >= 360.0) {
        x = long(floor(Theta1/360.0));
        Theta = Theta1 - (x*360);
    }

    gmst = Theta/15.0;
    *lst  = gmst-(ObsSettings.longitude/15.0);

    // convert from Greenwich mean sidereal time to local mean sidereal
    // time and also convert from degrees to hours

    if (*lst<0) *lst = *lst+24.0;
    if (*lst>=24.0) *lst = *lst-24.0;
}


void ShowAstrometryWindow(void) {

	char Message[160], buffer[80];
	int hours, mins, degs;
    double secs;

    mainWindow->StatusPrint("*** Info - Loading image into astrometry window.\n");
	usleep(500000);
	loadImageAstrometry(ccd->Image.light_frame.frame, ccd->Image.light_frame.x,
	     ccd->Image.light_frame.y, ccd->Image.light_frame.w,
	     ccd->Image.light_frame.h, ccd->Image.light_frame.binning);
    astrometryWindow->ClearImageFlippedCheckBoxes();

    if (plateSolution.status == 0) {
        astrometryWindow->SetSolutionStatusLabel("Okay");
        sprintf(buffer, "%f", plateSolution.coeffs[0]);
        astrometryWindow->SetALabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[1]);
        astrometryWindow->SetBLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[2]);
        astrometryWindow->SetCLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[3]);
        astrometryWindow->SetDLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[4]);
        astrometryWindow->SetELabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[5]);
        astrometryWindow->SetFLabel(buffer);
        plateSolution.PixelScale = (plateSolution.coeffs[1]*15.0*3600.0*cos(plateSolution.coeffs[3]*DEG2RAD)
			- plateSolution.coeffs[5]*3600.0)/2.0;
        sprintf(buffer, "%f \"/pixel", plateSolution.PixelScale);
        astrometryWindow->SetScaleLabel(buffer);
		Pixel2Equatorial(ccd->Image.light_frame.w/2.0, ccd->Image.light_frame.h/2.0,
			&plateSolution.FieldCenterRA, &plateSolution.FieldCenterDEC);
		ConvertRAtoHMS(plateSolution.FieldCenterRA, &hours, &mins, &secs);
        sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
        astrometryWindow->SetImageCurrentPositionRALabel(buffer);
		ConvertDECtoDMS(plateSolution.FieldCenterDEC, &degs, &mins, &secs);
        sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
        astrometryWindow->SetImageCurrentPositionDECLabel(buffer);
    } else {
        plateStars.numStars = 0;
        refStars.numStars = 0;
    }
    mainWindow->StatusPrint("*** Info - Searching stellar database for stars in image field.\n");
    usleep(500000);
    loadRefChartAstrometry(&ccd->Image);
    sprintf(Message, "*** Info - Found %d reference stars\n", refStars.numStars);
    mainWindow->StatusPrint(Message);
    astrometryWindow->SetStarChartImage(astrometryWindow->StarChartImage);

    astrometryWindow->ShowThisWindow();
}


void ShowInitializeAstrometryDialog(void) {

    char buffer[80], Message[300];
    int degs, arcmins, hours, mins;
    double arcsecs, secs, RA, DEC, pixScale;

    if (initializeAstrometryDialog == nullptr) {
        initializeAstrometryDialog = new InitializeAstrometryDialog();
	}

    if (ccd->Image.plateSolution.status == 0) {
        ConvertDECtoDMS(ccd->Image.plateSolution.FieldCenterDEC, &degs, &arcmins, &arcsecs);
        ConvertRAtoHMS(ccd->Image.plateSolution.FieldCenterRA, &hours, &mins, &secs);
    } else {
        ConvertDECtoDMS(ccd->Image.plateSolution.InitFieldCenterDEC, &degs, &arcmins, &arcsecs);
        ConvertRAtoHMS(ccd->Image.plateSolution.InitFieldCenterRA, &hours, &mins, &secs);
    }
    sprintf(buffer, "%+02d:%02d:%02d", degs, arcmins, int(arcsecs));
    initializeAstrometryDialog->SetDECTextEdit(buffer);
    sprintf(buffer, "%+02d:%02d:%04.2lf", degs, arcmins, secs);
    initializeAstrometryDialog->SetRATextEdit(buffer);
    sprintf(buffer, "%6.3f", ccd->Image.plateSolution.PixelScale);
    initializeAstrometryDialog->SetScaleTextEdit(buffer);

    if (initializeAstrometryDialog->ShowTheDialog()) {
        initializeAstrometryDialog->GetRATextEdit(buffer, sizeof(buffer));
        sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &RA);
        if ((RA < 0.0) || (RA >= 24.0)) {
            sprintf(Message, "*** Warning - Bad RA for initial RA center: %s"
                             " (ShowInitializeAstrometryDialog).", buffer);
            mainWindow->StatusPrint(Message);
            return;
        } else {
            ccd->Image.plateSolution.InitFieldCenterRA = RA;
        }
        initializeAstrometryDialog->GetDECTextEdit(buffer, sizeof(buffer));
        sscanf(buffer, "%d:%d:%lf", &degs, &arcmins, &arcsecs);
        ConvertHMStoRA(degs, arcmins, arcsecs, &DEC);
        if ((DEC < -90.0) || (DEC > 90.0)) {
            sprintf(Message, "*** Warning - Bad DEC for initial DEC center: %s"
                             " (ShowInitializeAstrometryDialog).", buffer);
            mainWindow->StatusPrint(Message);
            return;
        } else {
            ccd->Image.plateSolution.InitFieldCenterDEC = DEC;
        }
        initializeAstrometryDialog->GetScaleTextEdit(buffer, sizeof(buffer));
        sscanf(buffer, "%lf", &pixScale);
        if ((pixScale < 0.1) || (pixScale > 120.0)) {
            sprintf(Message, "*** Warning - Bad pixel scale value: %lf (ShowInitializeAstrometryDialog).", pixScale);
            mainWindow->StatusPrint(Message);
            return;
        } else {
            ccd->Image.plateSolution.PixelScale = pixScale;
        }
    }
}

bool loadRefChartAstrometry(IMAGE *image) {

    char objectName[80], Message[400];
    int degs, arcmins, hours, mins;
    double arcsecs, secs;
    OBJECT objectInfo;
	double CenterRA, CenterDEC, PixelScale;
	double MinRA, MaxRA, MinDEC, MaxDEC, FieldWidthHours, FieldHeightDegs, ra, dec;
	int fullw, fullh, pictboxfullw, pictboxfullh, i, imageYear, delYear;

	// Get "rough" RA & DEC of image center

    strncpy(objectName, ccd->Image.ObjectName, sizeof(objectName)-1);

    if (plateSolution.status == 0) {
        CenterRA = image->plateSolution.FieldCenterRA;
        CenterDEC = image->plateSolution.FieldCenterDEC;
        PixelScale = image->plateSolution.PixelScale;
        mainWindow->StatusPrint("*** Info - Using previous plate solution as starting point");
        sprintf(Message, "   CenterRA: %lf hours, CenterDEC: %lf degs, Pixel Scale: %lf ""/pixel",
                CenterRA, CenterDEC, PixelScale);
        mainWindow->StatusPrint(Message);
    } else if (GetObjectInfo(objectName, &objectInfo)) {
        sscanf(objectInfo.ra, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &CenterRA);
        sscanf(objectInfo.dec, "%d:%d:%lf", &degs, &arcmins, &arcsecs);
        ConvertDMStoDEC(degs, arcmins, arcsecs, &CenterDEC);
        PixelScale = image->plateSolution.PixelScale*(image->light_frame.binning+1);
        mainWindow->StatusPrint("*** Info - Using object position as starting point");
        sprintf(Message, "   CenterRA: %lf hours, CenterDEC: %lf degs, Pixel Scale: %lf ""/pixel",
                CenterRA, CenterDEC, PixelScale);
        mainWindow->StatusPrint(Message);
    } else {
		CenterRA = image->plateSolution.InitFieldCenterRA;
		CenterDEC = image->plateSolution.InitFieldCenterDEC;
        PixelScale = image->plateSolution.PixelScale*(image->light_frame.binning+1);
        mainWindow->StatusPrint("*** Info - No info given, using 'default' as starting point");
        sprintf(Message, "   CenterRA: %lf hours, CenterDEC: %lf degs, Pixel Scale: %lf ""/pixel",
                CenterRA, CenterDEC, PixelScale);
        mainWindow->StatusPrint(Message);
    }
	fullw = image->light_frame.w;
	fullh = image->light_frame.h;
    FieldWidthHours = PixelScale*fullw/(3600.0*15.0*cos(CenterDEC*DEG2RAD));
	FieldHeightDegs = PixelScale*fullh/3600.0;
	MinRA = CenterRA - FieldWidthHours/2.0;
	if (MinRA < 0.0) MinRA += 24.0;
	if (MinRA > 24.0) MinRA -= 24.0;
	MaxRA = MinRA + FieldWidthHours;
	if (MaxRA > 24.0) MaxRA -= 24.0;
	MinDEC = CenterDEC - FieldHeightDegs/2.0;
	if (MinDEC < -90.0) MinDEC = -90.0;
	if (MinDEC > 90.0) MinDEC = 90.0;
	MaxDEC = MinDEC + FieldHeightDegs;
	if (MaxDEC > 90.0) MaxDEC = 90.0;
	if (MinDEC >= MaxDEC) MinDEC = MaxDEC - FieldHeightDegs;

	// Go get list of Ref. stars in this field

        // If RA range spans RA boundary (at 23.99999 -> 0.00001) must break
        // into to ranges, MinRA -> 23.9999999 and 0.0 -> MaxRA

    if (MinRA > MaxRA) {
        REFSTARS refStarList[2];
        GetRefStarsFromUSNOB1(MinRA, 23.9999999, MinDEC, MaxDEC, MAX_MAG_REF_STARS, &refStarList[0]);
        GetRefStarsFromUSNOB1(0.0, MaxRA, MinDEC, MaxDEC, MAX_MAG_REF_STARS, &refStarList[1]);
        int numRefStars = 0;
        for (int i=0; i<2; i++) {
            for (int j=0; j<refStarList[i].numStars; j++) {
                refStars.RA[numRefStars] = refStarList[i].RA[j];
                refStars.DEC[numRefStars] = refStarList[i].DEC[j];
                refStars.Mag[numRefStars] = refStarList[i].Mag[j];
                refStars.ProperMotionRA[numRefStars] = refStarList[i].ProperMotionRA[j];
                refStars.ProperMotionDEC[numRefStars] = refStarList[i].ProperMotionDEC[j];
                numRefStars++;
                if (numRefStars > MAXNUMREFSTARS) break;
            }
        }
        refStars.numStars = numRefStars;
    } else {
        GetRefStarsFromUSNOB1(MinRA, MaxRA, MinDEC, MaxDEC, MAX_MAG_REF_STARS, &refStars);
    }

    pictboxfullw = astrometryWindow->GetChartWidth();
    pictboxfullh = astrometryWindow->GetChartHeight();
	refStars.ChartXScale = FieldWidthHours/pictboxfullw;
	refStars.ChartYScale = FieldHeightDegs/pictboxfullh;
	refStars.ChartMinRA = MinRA;
	refStars.ChartMinDEC = MinDEC;
    sscanf(image->light_frame.UTDATE, "%4d", &imageYear);
	delYear = imageYear - 2000;
	for (i = 0; i < refStars.numStars; i++) {
		refStars.Marked[i] = false;
		ra = refStars.RA[i] + (refStars.ProperMotionRA[i]*delYear) / 3600.0 * 24.0/360.0;
		dec = refStars.DEC[i] + (refStars.ProperMotionDEC[i]*delYear)/3600.0;
        refStars.x[i] = pictboxfullw - int((ra - refStars.ChartMinRA) / refStars.ChartXScale);
        refStars.y[i] = pictboxfullh - int((dec - refStars.ChartMinDEC) / refStars.ChartYScale);
	}

	return true;

}


bool GetRefStarsFromUSNOB1(double MinRA, double MaxRA, double MinDEC, double MaxDEC, double MaxMag, REFSTARS *refStars) {

	// Local defines

#define RAIndex 0
#define SPDIndex 4
#define PMIndex 8
#define BMagIndex 20
#define RMagIndex 24

	// Local variables

//	int SPDMin, SPDMax;					// South Pole Distance (degrees)
	int SPDMinInTenths, SPDMaxInTenths;
	int SPD, Tenths;
	int nRecordsRead, value;
//	int StellarProb;
	char FileName[160];					// USNOB file name covering region minimum dec
    char message[320];
	unsigned char record[80];			// read buffer for each star record
	double RA_arcsecs, RA_hours;
	double DEC_deg;
	double RMag;
	FILE *fptr;

	// Convert DEC into south pole distance in degrees & tenths

//    SPDMin = int(MinDEC + 90.0);
    SPDMinInTenths = int(10.0*(MinDEC+90.0));
//    SPDMax = int(MaxDEC + 90.0);
    SPDMaxInTenths = int(10.0*(MaxDEC+90.0));

	// Loop through all USNOB files covering this region

	refStars->numStars = 0;
	for (Tenths = SPDMinInTenths; Tenths <= SPDMaxInTenths; Tenths++) {
		SPD = (Tenths / 10);
		if (refStars->numStars >= MAXNUMREFSTARS)
			break;
        sprintf(FileName, "%s%03i/b%04i.cat", USNOB_CATALOG_PATH, SPD, Tenths);
        fptr = fopen(FileName, "rb");
        if (fptr == nullptr) {
            sprintf(message, "*** Warning - Can't open USNOB file: %s (GetRefStarsFromUSNOB)\n",
				FileName);
            mainWindow->StatusPrint(message);
			return false;
		}
		while (true) {
            nRecordsRead = int(fread(record, sizeof(record), 1, fptr));
			if (nRecordsRead != 1) {
				fclose(fptr);
				break;
			}
            memcpy(&value, &record[RAIndex], sizeof(value));
            RA_arcsecs = double(value / 100.0);
            RA_hours = double(RA_arcsecs*0.0000185185);		//  0.0000185185 = 24.0/360.0 / 3600.0
			if ((RA_hours < MinRA) || (RA_hours > MaxRA))
				continue;
            memcpy(&value, &record[SPDIndex], sizeof(value));
            DEC_deg = double(value * 0.00000277778 - 90.0); // 0.00000277778 = 1.0/100 / 3600.0
			if ((DEC_deg < MinDEC) || (DEC_deg > MaxDEC))
				continue;
            memcpy(&value, &record[RMagIndex], sizeof(value));
			RMag = (value % 10000) / 100.0;
//            StellarProb = int(value / 1.0e8);
			if ((RMag > MaxMag) || (RMag <= 0.0))
				continue;
//			if (StellarProb < 3)
//				continue;
            memcpy(&value, &record[PMIndex], sizeof(value));
			refStars->ProperMotionRA[refStars->numStars]= (value % 10000) * 0.002 * cos(DEC_deg*3.14159/180.0); // pm in "/yr
            refStars->ProperMotionDEC[refStars->numStars] = int(value / 10000) / 10000 * 0.002;           // pm in "/yr
			refStars->RA[refStars->numStars] = RA_hours;
			refStars->DEC[refStars->numStars] = DEC_deg;
			refStars->Mag[refStars->numStars++] = RMag;
            if (refStars->numStars >= MAXNUMREFSTARS) {
                sprintf(message, "*** Warning - Too many reference stars (%d), truncated to %d\n",
					refStars->numStars, MAXNUMREFSTARS);
				MessageBox(message, OKAY, true);
				break;
			}
		}
	}

	return true;
}


bool Pixel2Equatorial(double x, double y, double *ra, double *dec) {

    if (! mainWindow->UsingAstrometryNet) {
        double *coeffs;

        if (ccd->Image.plateSolution.status != 0)
            return false;

        coeffs = ccd->Image.plateSolution.coeffs;

        if ((ccd->Image.NorthDir == ORIENTATION_UP) || (ccd->Image.NorthDir == ORIENTATION_DOWN)) {
            *ra = coeffs[0] + coeffs[1]*x + coeffs[2]*y;
            *dec = coeffs[3] + coeffs[4]*x + coeffs[5]*y;
        } else {
            *ra = coeffs[0] + coeffs[1]*y + coeffs[2]*x;
            *dec = coeffs[3] + coeffs[4]*y + coeffs[5]*x;
        }
    } else {
        int status;
        double pix_coords[2], img_coords[2], world_coords[2], phi, theta;
        pix_coords[0] = x;
        pix_coords[1] = y;
        wcsp2s(&ccd->Image.wcs, 1, 2, pix_coords, img_coords, &phi, &theta, world_coords, &status);
        if (status != 0) {
            // Handle error
            *ra = -999;
            *dec = -999;
            return false;
        }
        *ra = world_coords[0] * 24.0/360.0;
        *dec = world_coords[1];
    }

//    *ra = *dec = 0.0;
    if (*ra >= 24.0) *ra -= 24.0;
    if (*ra < 0.0) *ra += 24.0;

	return true;
}


bool Equatorial2Pixel(double ra, double dec, double *x, double *y) {

    if (!mainWindow->UsingAstrometryNet) {
        double a, b, c, *coeffs, denom1;
        double c0, c1, c2, c3, c4, c5;

        if (ccd->Image.plateSolution.status != 0)
            return false;

        coeffs = ccd->Image.plateSolution.coeffs;
        c0 = coeffs[0]; c1 = coeffs[1]; c2 = coeffs[2];
        c3 = coeffs[3]; c4 = coeffs[4]; c5 = coeffs[5];

        denom1 = c5*c1 - c2*c4;
        a = (c2*c3-c5*c0)/denom1;
        b = c5/denom1;
        c = - c2/denom1;
        if ((ccd->Image.NorthDir == ORIENTATION_UP) || (ccd->Image.NorthDir == ORIENTATION_DOWN)) {
            *x = a + b*ra + c*dec;
            *y = (dec - c4*(*x)-c3)/c5;
        } else {
            *y = a + b*ra + c*dec;
            *x = (dec - c4*(*x)-c3)/c5;
        }
    } else {
        int status;
        double pix_coords[2], img_coords[2], world_coords[2], phi, theta;
        world_coords[0] = ra * 360.0/24.0;
        world_coords[1] = dec;
        wcss2p(&ccd->Image.wcs, 1, 2, world_coords, &phi, &theta, img_coords, pix_coords, &status);
        if (status != 0) {
            // Handle error
            *x = -999;
            *y = -999;
            return false;
        }
        *x = pix_coords[0];
        *y = pix_coords[1];
    }
    return true;
}

double convertRAString(char *string) {

    double secs;
    int hours, mins;

    sscanf(string, "%d:%d:%lf", &hours, &mins, &secs);
    return double(hours + mins/60.0 + secs/3600.0);
}

double convertDECString(char *string) {

    double secs;
    int degs, mins;

    sscanf(string, "%d:%d:%lf", &degs, &mins, &secs);
    return double(degs + mins/60.0 + secs/3600.0);
}


void ConvertRAtoHMS(double ra, int *hours, int *mins, double *secs) {

    *hours = int(ra);
    *mins = int((ra - *hours)*60.0);
    *secs = double((ra - *hours - *mins/60.0)*3600.0);
	return;
}


void ConvertDECtoDMS(double dec, int *degs, int *mins, double *secs){
	
    *degs = int(dec);
    *mins = int(fabs(dec-*degs)*60.0);
    *secs = double((fabs(dec-*degs) - *mins/60.0)*3600.0);
	return;
}


void ConvertDMStoDEC(int degs, int mins, double secs, double *dec) {

    *dec = double(abs(degs) + mins/60.0 + secs/3600.0);
	if (degs < 0) *dec = - *dec;
}


void ConvertHMStoRA(int hours, int mins, double secs, double *ra) {

    *ra = double(hours + mins/60.0 + secs/3600.0);
	return;
}


void ConvertHMStoUT(int hours, int mins, double secs, double *ut) {

    *ut = double(hours + mins/60.0 + secs/3600.0);
    return;
}


bool UpdatePlateSolution(CCD *ccd, double *meanErr) {

	STAR *sptr;
    int i, nPts;
//	bool found;
    double delx, dely, sumdelx, sumdely, dist, ra, dec;
    double deltas[200];
    char Message[200];

	// Check if we have plates stars  (was plate solution done during this session?)

	if (plateStars.numStars <= 0) {
        mainWindow->StatusPrint("*** Warning - Can't update plate solution for new image, no plate stars");
        return false;
	}

    // Loop over stars to find shift in x & y

    sptr = CurrentStarList;
    nPts = 0;
    sumdelx = sumdely = 0.0;
    ra = dec = 0.0;
    for (i=0; i<plateStars.numStars; i++) {
        Pixel2Equatorial(double(sptr->x), double(sptr->y), &ra, &dec);
        sumdelx += (ra - plateStars.RA[i]);
        sumdely += (dec - plateStars.DEC[i]);
        nPts++;
        sptr = sptr->next;
        if (sptr == nullptr) break;
    }

    // Update image center coords

    if (nPts > 0) {
        delx = sumdelx/nPts;
        dely = sumdely/nPts;
        ccd->Image.plateSolution.coeffs[0] -= delx;
        ccd->Image.plateSolution.coeffs[3] -= dely;
    }

    // Check how well the currents stars fit

    sptr = CurrentStarList;
    for (i=0; i<plateStars.numStars; i++) {
        Pixel2Equatorial(double(sptr->x), double(sptr->y), &ra, &dec);
        delx = (ra - plateStars.RA[i])*cos(dec*DEG2RAD)*15.0;
        dely = dec - plateStars.DEC[i];
        dist = delx*delx + dely*dely;
        if (dist > 0.0) dist = sqrt(dist);
        deltas[i] = dist*3600.0;
        sptr = sptr->next;
        if (sptr == nullptr) break;
    }
    double distMean = gsl_stats_mean(deltas, 1, i+1);
    sprintf(Message, "*** Info - mean position error over %d stars is %lf arcsec (UpdatePlateSolution)", i+1, distMean);
    mainWindow->StatusPrint(Message);
    *meanErr = distMean;

    // Update plate stars with new pixel positions

    for (i=0; i<plateStars.numStars; i++) {
        Equatorial2Pixel(plateStars.RA[i], plateStars.DEC[i], &plateStars.pixelX[i], &plateStars.pixelY[i]);
    }

    return true;
}


bool DoCalibrations(char *BiasDir, int BiasOption, char *DarkDir, int DarkOption,
                    char *FlatDir, int FlatOption, CCD *ccd) {


    char Message[300];
    int i, d;
    bool gotBias, gotFlat, gotDark, Success;

    // Bias frame

    gotBias = false;
    Success = true;
    switch (BiasOption) {
        case CAL_OPTION_AUTOMATIC:
            gotBias = true;
            break;
        case CAL_OPTION_FORCE:
            gotBias = true;
            ccd->Image.DoFrame[BIAS_INDEX] = true;
            break;
        case CAL_OPTION_FROMFILE:
            gotBias = readBias(BiasDir, &ccd->Image, LIGHT_INDEX);
            if (!gotBias) {
                sprintf(Message, "*** Warning - Couldn't find compatible bias frame"
                                 "in directory: %s aborting\n", singleSettings.BiasDir);
                mainWindow->StatusPrint(Message);
                Success = false;
                break;
            }
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        gotBias = false;
        break;
    }
    if (! Success) return false;

    if (gotBias) {
        for (i = ccd->Image.light_frame.h*ccd->Image.light_frame.w; --i >= 0; ) {
            d = ccd->Image.light_frame.frame[i] - ccd->Image.bias_frame.frame[i];
            if (d < 0)
                d = 0;
            else if (d > 65535)
                d = 65535;
            ccd->Image.light_frame.frame[i] = ushort(d);
        }
        ccd->Image.saved = false;
    }

    // Dark frame

    gotDark = false;
    Success = true;
    switch (DarkOption) {
        case 0:  // auto dark
            MessageBox("*** Info - Can't do automatic darks on existing images", OKAY, true);
            break;
        case 1:  // force dark
            MessageBox("*** Info - Can't do force dark on existing images", OKAY, true);
            break;
        case 2:  // dark frame from file
            gotDark = readDark(DarkDir, &ccd->Image);
            if (! gotDark) {
                sprintf(Message, "*** Warning - Couldn't find compatible dark frame"
                    "in directory: %s aborting\n", DarkDir);
                mainWindow->StatusPrint(Message);
                Success = false;
            }
            break;
        case 3:  // no dark
            break;
    }
    if (! Success) return false;

    if (gotDark) {
        for (i = ccd->Image.light_frame.h*ccd->Image.light_frame.w; --i >= 0; ) {
            d = ccd->Image.light_frame.frame[i] - ccd->Image.dark_frame.frame[i];
            if (d < 0)
                d = 0;
            else if (d > 65535)
                d = 65535;
            ccd->Image.light_frame.frame[i] = ushort(d);
        }
        ccd->Image.saved = false;
    }

    // Flat frame

    gotFlat = false;
    Success = true;
    switch (FlatOption) {
        case 0:  // don't do flat
            break;
        case 1:  // reuse flat
            MessageBox("*** Info - Can't reuse flat frame with existing image", OKAY, true);
            break;
        case 2:  // use flat from file
            gotFlat = readFlat(FlatDir, ccd);
            if (! gotFlat) {
                sprintf(Message, "*** Warning - couldn't find compatible flat"
                    " frame in directory: %s, aborting\n", FlatDir);
                mainWindow->StatusPrint(Message);
                Success = false;
            }
            break;
    }
    if (! Success) return false;

    if (gotFlat) {
        flattenFrame(&ccd->Image.light_frame, &ccd->FlatImage.light_frame);
        ccd->Image.saved = false;
    }

    return Success;
}


bool ComputePlateSolution() {

	double  XYE[2][100], XYM[2][100], ra, dec, delra, deldec, sumdev;
	int i, hours, degs, mins;
    double secs;
	char buffer[80];
	bool success;
	
	// Check to see if we have enough matched ref. stars & objects
	
	if (plateStars.numStars < 3) {
		MessageBox("*** Info - Haven't matched enough stars, need at least 3", OKAY, true);
		return false;
	}
	
    // Put data into arrays for fitxy
	
	for (i=0; i<plateStars.numStars; i++) {
        if ((ccd->Image.NorthDir == ORIENTATION_UP) || (ccd->Image.NorthDir == ORIENTATION_DOWN)) {
            XYM[0][i] = plateStars.pixelX[i];
            XYM[1][i] = plateStars.pixelY[i];
        } else {
            XYM[0][i] = plateStars.pixelY[i];
            XYM[1][i] = plateStars.pixelX[i];
        }
		XYE[0][i] = plateStars.RA[i];
		XYE[1][i] = plateStars.DEC[i];
	}
	sla_FITXY(6, plateStars.numStars, XYE, XYM, plateSolution.coeffs, &plateSolution.status);
    sprintf(buffer, "%d", plateSolution.status);
    astrometryWindow->SetSolutionStatusLabel(buffer);
	if (plateSolution.status == 0) {
        astrometryWindow->SetSolutionStatusLabel("Okay");
        sprintf(buffer, "%f", plateSolution.coeffs[0]);
        astrometryWindow->SetALabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[1]);
        astrometryWindow->SetBLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[2]);
        astrometryWindow->SetCLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[3]);
        astrometryWindow->SetDLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[4]);
        astrometryWindow->SetELabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[5]);
        astrometryWindow->SetFLabel(buffer);
        plateSolution.PixelScale = (abs(plateSolution.coeffs[1])*15.0*3600.0*
            cos(abs(plateSolution.coeffs[3])*DEG2RAD)
            + abs(plateSolution.coeffs[5])*3600.0)/2.0;
        sprintf(buffer, "%f \"/pixel", plateSolution.PixelScale);
        astrometryWindow->SetScaleLabel(buffer);
        memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(ccd->Image.plateSolution));
		Pixel2Equatorial(ccd->Image.light_frame.w/2.0, ccd->Image.light_frame.h/2.0,
			&plateSolution.FieldCenterRA, &plateSolution.FieldCenterDEC);
		ConvertRAtoHMS(plateSolution.FieldCenterRA, &hours, &mins, &secs);
        sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
        astrometryWindow->SetImageCurrentPositionRALabel(buffer);
		ConvertDECtoDMS(plateSolution.FieldCenterDEC, &degs, &mins, &secs);
        sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
        astrometryWindow->SetImageCurrentPositionDECLabel(buffer);
		sumdev = 0.0;
		for (i=0; i<plateStars.numStars; i++) {
			Pixel2Equatorial(plateStars.pixelX[i], plateStars.pixelY[i], &ra, &dec);
            delra = (ra - plateStars.RA[i])*cos(plateStars.DEC[i]*DEG2RAD)*15.0;
			deldec = dec - plateStars.DEC[i];
            sumdev += delra*delra + deldec*deldec;
		}
		sumdev /= plateStars.numStars;
        sumdev = sqrt(sumdev)*3600.0;
        sprintf(buffer, "%lf \"", sumdev);
        astrometryWindow->SetCurrentSolutionErrEstLabel(buffer);
		plateSolution.ErrorEst = sumdev;
        memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(ccd->Image.plateSolution));
        mainWindow->StatusPrint("*** Info - Searching for reference stars...\n");
		usleep(200000);
		loadRefChartAstrometry(&ccd->Image);
		success = true;
	} else if (plateSolution.status == -1) {
		MessageBox("*** Warning - Internal error - Illegal ITYPE in sla_FITXY, no solution computed", OKAY, true);
		success = false;
	} else if (plateSolution.status == -2) {
		MessageBox("*** Warning - Internal error - Insufficent data in sla_FITXY, no solution computed", OKAY, true);
		success = false;
	} else if (plateSolution.status == -3) {
		MessageBox("*** Warning - Singular solution in sla_FITXY, no solution computed", OKAY, true);
		success = false;
    } else {
        MessageBox("*** Warning - Unknown error in Plate Solution.", OKAY, true);
        success = false;
    }

	return success;
}

bool AcquireGuideFrame(CCD *ccd, SINGLESETTINGS *Settings) {
	
	static bool Busy=false;
//	int i, d, nbytes, darkNeeded, gotDark, success;
//	char Message[80];
//	double ccd_temp, dark_temp;
    StartExposureParams2 expose;
//	StartReadoutParams readout;
	IMAGE *Image;
	
	if (! ccd->Linked) {
        mainWindow->StatusPrint("*** WARNING - Can't start exposure, link to tracking camera first.\n");
		return false;
	}
	
	if (Busy) {
        mainWindow->StatusPrint("*** Warning - Guide ccd busy, try again later...\n");
		return false;
	}

	Busy = true;
	Image = &ccd->Image;
    expose.ccd = ushort(Settings->whichCCD);
    if (expose.ccd == 0) return false;
    if (Image->saved == 0) return false;
/*	expose.exposureTime = int(100.0*Settings->exposureTime);
	readout.ccd = expose.ccd;
	readout.readoutMode = Settings->binning;
	readout.left = Settings->x;
	readout.top = Settings->y;
	readout.width = Settings->w;
	readout.height = Settings->h;
	
	success = GetCCDTemperature(ccd, &ccd_temp);
	if (! success) {
        mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure...\n");
		Busy = false;
		return false;
	}
	Image->darkOnly = false;
	Image->lightOnly = false;
	Image->light_frame.binning = Settings->binning;
	Image->light_frame.whichCCD = Settings->whichCCD;
	Image->light_frame.x = Settings->x;
	Image->light_frame.y = Settings->y;
	Image->light_frame.w = Settings->w;
	Image->light_frame.h = Settings->h;
    Image->light_frame.temp = (double) ccd_temp;
	Image->light_frame.exposure = Settings->exposureTime;
	Image->Filter[0] = 'C';
	Image->Filter[1] = '\000';
	dark_temp = Image->dark_frame.temp;
    strncpy(Image->light_frame.UT, sizeof(Image->light_frame.UT), "");
    strncpy(Image->light_frame.UTDATE, sizeof(Image->light_frame.UTDATE), "");
    strncpy(Image->dark_frame.UT, sizeof(Image->dark_frame.UT), "");
    strncpy(Image->dark_frame.UTDATE, sizeof(Image->dark_frame.UTDATE), "");
	
	gotDark = false;
	switch (Settings->darkOption) {
		case 1:
			gotDark = true;
			break;
		case 2:
			gotDark = false;
			Image->lightOnly = false;
			break;
		case 3:
			gotDark = readDark(Settings->DarkDir, Image);
			if (! gotDark) {
                sprintf(Message, "*** Warning - Couldn't find compatible dark frame in directory: %s aborting\n",
					Settings->DarkDir);
                mainWindow->StatusPrint(Message);
				return false;
			}
			dark_temp = Image->dark_frame.temp;
			Image->lightOnly = true;
			break;
		case 4:
			gotDark = false;
			Image->lightOnly = true;
			break;
	}
	
    // allocate buffers
	
	nbytes = readout.width*readout.height*sizeof(short);
	//Image->light_frame.frame = (unsigned short *) realloc(Image->light_frame.frame, nbytes);
	//Image->dark_frame.frame = (unsigned short *) realloc(Image->dark_frame.frame, nbytes);
	
    // Check if dark frame needed
	
	if ((Settings->darkOption == 1) ||(Settings->darkOption == 3)) {
		darkNeeded = ((fabs(dark_temp-ccd_temp) > MAXTEMPDIFF) || (! Image->dark_frame.active) ||
			(Image->dark_frame.exposure != Settings->exposureTime) ||
			(Settings->binning != Image->dark_frame.binning) ||
			(Settings->whichCCD != Image->dark_frame.whichCCD) ||
			(Settings->x != Image->dark_frame.x) ||
			(Settings->y != Image->dark_frame.y) ||
			(Settings->w != Image->dark_frame.w) ||
			(Settings->h != Image->dark_frame.h));
        darkNeeded = (darkNeeded || (! gotDark)); // gotdark set by option 3
		if (darkNeeded) {
			gotDark = true;
			Image->lightOnly = false;
		} else 
			Image->lightOnly = true;
	}
	
    // Do exposure
	
	CancelCurrentGuidingAcquire = false;
	success = snapTracking(ccd, &expose, &readout, Image);
	if (CancelCurrentGuidingAcquire || (! success)) {
		Busy = false;
		return false;
	}
	
    // subtract out the dark, and adjust the image if required
	
	if (gotDark) {
		for (i = readout.width*readout.height; --i >= 0; ) {
			d = Image->light_frame.frame[i] - Image->dark_frame.frame[i];
			if (d < 0)
				d = 0;
			else if (d > 65535)
				d = 65535;
			Image->light_frame.frame[i] = d;
		}
	}
	
    // Display Image

	loadImageTracking(Image->light_frame.frame, Image->light_frame.x, Image->light_frame.y, Image->light_frame.w,
		Image->light_frame.h, Image->light_frame.binning);
	
	Image->saved = false;
	Image->Filter[0] = 'C';
	Image->Filter[1] = '\000';
    strncpy(Image->FileName, sizeof(Image->FileName), "");
    strncpy(Image->ObjectName, sizeof(Image->ObjectName), "");
*/
    Busy = false;
	return true;
}

bool autoGuider(void) { 
/*
	static int Busy=false;
	char buffer[80];
	int max, xmin, xmax, ymin, ymax;
    double diffMax, StarX, StarY;
	double deltaX, deltaY, DeltaRA, DeltaDEC;
	bool gotFrame, Found;
	
	//  FRAME *frame;
	
	if (Busy)
		return false;
	
	Busy = true;
	if (GuidingSlitSettings.Running == false) {  // Turn off guiding
		Busy = false;
		return false;
	}
	
	// Acquire guiding frame
	
    mainWindow->StatusPrint("*** INFO - Acquiring autoguiding frame\n");
	
	DontShowGuidingProgress = true;
	gotFrame = AcquireGuideFrame(&TrackingCCD, &guideImageSettings);
	DontShowGuidingProgress = false;
	if (! gotFrame) {
		Busy = false;
		return false;   // skip this one, but keep trying
	}
	
	// Find star in new image and target-star difference
	
	max = 0;
	xmin = (int) Math::Round(GuidingSlitSettings.TargetX - 10);
	xmax = xmin + 20;
	ymin = (int) Math::Round(GuidingSlitSettings.TargetY - 10);
	ymax = ymin + 20;
	Found = FindStar(&TrackingCCD.Image.light_frame, xmin, ymin, xmax, ymax, &StarX, &StarY, &max);
	
	// Debuging simulation section
	
	if (! Found) {
		if (GlobalDebug)
            mainWindow->StatusPrint("*** Debug - Guide star not found...\n");
		Busy = false;
		return false;  // skip this bad image, but try again
	}

	diffMax = GuidingSlitSettings.TargetMax - max;
    diffMax = ((double) fabs(diffMax)/GuidingSlitSettings.TargetMax);
	
	// Compute target - star difference in pixels
	
	deltaX = (GuidingSlitSettings.TargetX - StarX);
	deltaY = - (GuidingSlitSettings.TargetY - StarY);
	DeltaRA = - (deltaX * GuidingSlitSettings.XScale);
	DeltaDEC = - (deltaY * GuidingSlitSettings.YScale);

    sprintf(buffer, sizeof(buffer), "%4.1f", DeltaRA);
	GuideFrameWindow::FormPtr->SetXOffsetTextBox(buffer);
    sprintf(buffer, sizeof(buffer), "%4.1f", DeltaDEC);
	GuideFrameWindow::FormPtr->SetYOffsetTextBox(buffer);
	
	if (GlobalDebug) {
        sprintf(buffer, sizeof(buffer), "*** DEBUG - DelRA: %f, DelDEC: %f\n", DeltaRA, DeltaDEC);
        mainWindow->StatusPrint(buffer);
	}
	
	if ((fabs(DeltaRA) > 0.5) || (fabs(DeltaDEC) > 0.5)) {
		if (GlobalDebug) 
            mainWindow->StatusPrint("*** DEBUG - Telling scope to move...\n");
		BumpScope(DeltaRA/3600.0, DeltaDEC/3600.0);  // converting to degrees
	}
	
	Busy = false;
*/	return true;
}

/*
bool CalibrateSlitEnd(int *x, int *y) {

	char buffer[80];
	
	GuideFrameWindow::FormPtr->GetStarXTextBox(buffer);
	sscanf_s(buffer, "%d", x);
	GuideFrameWindow::FormPtr->GetStarYTextBox(buffer);
	sscanf_s(buffer, "%d", y);

	return true;
}


void SetScopePositionPolling(bool On)
{
	if (On) {
		Form1::CCDAutoForm->DontGetScopePosition = false;
	} else {
		Form1::CCDAutoForm->DontGetScopePosition = true;
	}
}


void ShowUpdateMX916Keywords(void) {

	char buffer[80];
	struct tm broken_time;
	__time64_t CurTime;

	if (! UpdateMX916KeywordsExists) {
		gcnew UpdateMX916Keywords();
	}

	time(&CurTime);
    _gmtime64_s(&broken_time, &CurTime);
	if (strlen(ccd->Image.light_frame.UT) <= 0) {
		strftime(buffer,sizeof(buffer),"%H:%M:%S",&broken_time);
	} else {
        strncpy(buffer, sizeof(buffer), ccd->Image.light_frame.UT);
	}
	UpdateMX916Keywords::FormPtr->SetOBSUTTextBox(buffer);
	if (strlen(ccd->Image.light_frame.UTDATE) <= 0) {
		strftime(buffer,sizeof(buffer),"%Y-%m-%d", &broken_time);
	} else {
        strncpy(buffer, sizeof(buffer), ccd->Image.light_frame.UTDATE);
	}
	UpdateMX916Keywords::FormPtr->SetOBSDateTextBox(buffer);

	if (strcmp(ccd->Image.ObjectName,"none") == 0) {
		UpdateMX916Keywords::FormPtr->SetObjectNameTextBox(singleSettings.ObjectName);
	} else {
		UpdateMX916Keywords::FormPtr->SetObjectNameTextBox(ccd->Image.ObjectName);
	}
    sprintf(buffer, sizeof(buffer), "%5.2f", ccd->gain);
	UpdateMX916Keywords::FormPtr->SetCCDGainTextBox(buffer);
    sprintf(buffer, sizeof(buffer), "%5.2f", ccd->readNoise);
	UpdateMX916Keywords::FormPtr->SetCCDReadNoiseTextBox(buffer);
    sprintf(buffer, sizeof(buffer), "%8.3f", ccd->Image.light_frame.exposure);
	UpdateMX916Keywords::FormPtr->SetExposureTimeTextBox(buffer);
	UpdateMX916Keywords::FormPtr->SetObservatoryTextBox(ObsSettings.name);
	UpdateMX916Keywords::FormPtr->SetObserverTextBox(ObsSettings.Observer);
	UpdateMX916Keywords::FormPtr->SetProjectTextBox(ObsSettings.Project);

	UpdateMX916Keywords::FormPtr->ShowTheDialog();

}
*/

/* bool doAutoFocusing(AUTOFOCUSSETTINGS *settings) {

    char Message[240];
	int i, w, h, parms[2], focuserPosition;
	int pass, focuserStep, answer;
    double halfFluxDiameters[AF_MAX_FRAMES_PER_POINT];
    double stdDevs[AF_MAX_POINTS], AveHFDs[AF_MAX_POINTS], Slope, curTemp;
	double starX, starY, starPeak;

	// Let user know what we are doing

    mainWindow->StatusPrint("*** Info - Starting auto focusing\n");

	// Check if we have calibrations

	if (!settings->GotVCurveParams) {
        mainWindow->StatusPrint("*** Warning - Can't auto focus, don't have calibrations yet... (doAutoFocusing)\n");
		return false;
	}

	// Get current focuser position from OSUrob by "bumping" focus by 0 steps

    mainWindow->zwoEAFFocuser->GetPosition(&focuserPosition);
    mainWindow->zwoEAFFocuser->GetTemperature(&curTemp);

    sprintf(Message, "*** Info - Current focuser position: %d (doAutoFocusing)\n", focuserPosition);
    mainWindow->StatusPrint(Message);

	if (settings->StartingVCurveSide < 0)
		Slope = settings->LeftVCurveSlope;
	else if (settings->StartingVCurveSide > 0)
		Slope = settings->RightVCurveSlope;
	else {
        mainWindow->StatusPrint("*** Warning - Don't know which side of V Curve on, so can't auto focus... (doAutoFocusing)\n");
		return false;
	}

	pass = 0;
	do {

		// Take set of frames at current focus position & compute average HFD

		for (i = 0; i < settings->NumFramesPerPoint; i++) {
            if (! ExposeSingleFrame()) {
                sprintf(Message, "Warning - Failed getting focus image number %d & pass %d. Aborted.", i, pass);
                mainWindow->StatusPrint(Message);
				return false;
			}
			if (! MeasureFocusingHFD(&ccd->Image.light_frame, &halfFluxDiameters[i], &starX, &starY, &starPeak, 1)) {
                sprintf(Message, "*** Warning - Invalid HFD of %lf. Aborting auto focus (doAutoFocus)\n", halfFluxDiameters[i]);
				MessageBox(message, OKAY, true);
				return false;
			}
            sprintf(message, "%8.1lf", starX);
			AutoFocusDialog::FormPtr->SetStarXTextBox(message);
            sprintf(message, "%8.1lf", starY);
			AutoFocusDialog::FormPtr->SetStarYTextBox(message);
            sprintf(message, "%8.1lf", starPeak);
			AutoFocusDialog::FormPtr->SetStarMaxTextBox(message);
            sprintf(message, "%8.1lf", halfFluxDiameters[i]);
			AutoFocusDialog::FormPtr->SetStarHFDTextBox(message);
			while (AutoFocusDialog::FormPtr->PauseRequested) {
				usleep(100000);
			}
			if (AutoFocusDialog::FormPtr->AbortRequested) {
                mainWindow->StatusPrint("*** Abort - Aborting auto focus due to user request...\n");
				return false;
			}
		}
		CalcAveStdDev(halfFluxDiameters, i, &AveHFDs[pass], &stdDevs[pass]);

		// Check if user satisfied

        sprintf(message, "*** Info - Current focus HFD & focuser position are %6.2lf & %d.  Good enough?", AveHFDs[pass], focuserPosition);
		answer = MessageBox(message, YESNO, true);
		if (answer == YES) {
			return true;
		}

		// Computer new focuser position

		if (pass == 0) {
			focuserStep = 50;
		} else {
			focuserStep = (int) (focuserPosition + (AveHFDs[pass] - AveHFDs[pass - 1])*Slope);
		}

		// Move focuser to new position via OSUrob

		parms[0] = parms[1] = focuserStep;
        if (!SendOSUrobMessage('f', parms, nullptr)) {
            mainWindow->StatusPrint("*** Warning - Can't get initial focuser position from OSUrob (doAutoFocusing)\n");
			return false;
		}
		focuserPosition = parms[0];

		pass++;
	} while (1);

	// Compute target focus position


	return false;
} */


bool CalcAveStdDev(double *data, int numPts, double *ave, double *stddev) {

	int i;
	double sum;
	
	*ave = 0.0;
	*stddev = 0.0;

	if (numPts <= 0) return false;

	// Compute average first

	sum = 0.0;
	for (i = 0; i < numPts; i++) {
		sum += data[i];
	}
	*ave = sum / numPts;

	// Now can compute standard deviation

	sum = 0.0;
	for (i = 0; i < numPts; i++) {
		sum += (data[i] - *ave)*(data[i] - *ave);
	}
	*stddev = sqrt(sum / numPts);

	return true;
}


bool MeasureFocusingHFD(FRAME *light, double *hfd, double *starX, double *starY, double *peak, int whichProcess) {

	int h, w, x, y, ipix, pixval, rawval, numPixels;
//	int imageMinX, imageMaxX, imageMinY, imageMaxY;
    int imageMaxX, imageMaxY;
    double sumx, sumy, sumpix, aveX, aveY, r, skyMedian, flux, fullFlux;
	double halfFluxDiameter;
	PIXCELL *pixList, *pptr, *pixListByR;

    Q_UNUSED(whichProcess);

	// Set "fail" values

	*hfd = -999.0;
	*starX = *starY = *peak = -999.0;

    // Get needed image parameters

	h = light->h;
	w = light->w;
//	imageMinX = light->x;
	imageMaxX = light->x + w;
//	imageMinY = light->y;
	imageMaxY = light->y + h;

	// Find the intial estimate of pixel value weighted average position

	sumx = sumy = sumpix = 0.0;
	for (x = 0; x < imageMaxX; x++) {
		for (y = 0; y < imageMaxY; y++) {
			ipix = XYtoPixel(light, x, y);
			pixval = light->frame[ipix];
			sumx += pixval*x;
			sumy += pixval*y;
			sumpix += pixval;
		}
	}
	if (sumpix > 0.0) {
		aveX = sumx / sumpix;
		aveY = sumy / sumpix;
	} else {
		return false;
	}

	// Create list of pixels, sorted by pixel value to find median background
	// & compute "r" from flux center

	numPixels = 0;
	*peak = 0.0;
    pixList = nullptr;
	for (x = 0; x < imageMaxX; x++) {
		for (y = 0; y < imageMaxY; y++) {
			ipix = XYtoPixel(light, x, y);
			pixval = light->frame[ipix];
			if (pixval > *peak) *peak = pixval;
			rawval = 0;
			r = (aveX - x)*(aveX - x) + (aveY - y)*(aveY - y);
			if (r > 0.0) r = sqrt(r);
            putpixval(double(pixval), double(rawval), double(x), double(y), double(r), &pixList);
			numPixels++;
		}
	}
	if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in focus frame...\n");
		return false;
    } else {
		pptr = pixList;
        if (pixList != nullptr) {
            for (ipix = 0; ipix<(numPixels / 2); ipix++) {
                pptr = pptr->next;
            }
            skyMedian = pptr->val;
        }
	}

	// Now compute total "star" flux

	fullFlux = 0.0;
	pptr = pixList;
    while (pptr != nullptr) {
        pixval = int(pptr->val - skyMedian);
		if (pixval > 0.0) fullFlux += pixval;
		pptr = pptr->next;
	}

	// Make new list of pixels sorted by "r"

    pixListByR = nullptr;
	pptr = pixList;
    while (pptr != nullptr) {
		putpixval(pptr->r, pptr->rawval, pptr->x, pptr->y, pptr->val, &pixListByR);
		pptr = pptr->next;
	}

	// Plot current "cross section" of star image
/*
	switch (whichProcess) {
		case 1: // auto focusing
			AutoFocusDialog::FormPtr->PlotStarPSF(pixList);
			break;
		case 2: // calibration run
			AutoFocusDialog::FormPtr->PlotCalStarPSF(pixList);
			break;
	}
*/
	// Sum up pixvals until get half the flux
	
	pptr = pixListByR;
	flux = 0.0;
    while (pptr != nullptr) {
        pixval = int(pptr->r - skyMedian);  // remember, swapped pixval & r
		if (pixval > 0.0) flux += pixval;
		if (flux >= (fullFlux/2.0)) break;
		pptr = pptr->next;
	}

    if (pptr != nullptr) {
		halfFluxDiameter = pptr->val*2.0;   // remember val is r & r is val
	} else {
		halfFluxDiameter = -999.0;
	}

	freepix(pixList);
	freepix(pixListByR);

	*hfd = halfFluxDiameter;
	*starX = aveX;
	*starY = aveY;

	return true;
}

/*
bool doAutoFocusing(AUTOFOCUSSETTINGS *settings) {

    char Message[160];
    int answer, focuserPosition, i;
    int numPts, numStarsMeasured;
    double halfFluxDiameters[AFCAL_MAX_FRAMES_PER_POINT];
    double aveHFDs[AFCAL_MAX_POINTS], focuserPositions[AFCAL_MAX_POINTS], stdDevs[AFCAL_MAX_POINTS];
    double starX, starY, starPeak, curTemp, starHFDForFrame[AFCAL_MAX_STARS_PER_FRAME];
    STAR *sptr;

    // Let user know what we are doing

    mainWindow->StatusPrint("*** Info - Starting calibration run for autofocusing\n");

    // Check to see if we already have calibrations & if user wants to replace them

    //	if (settings->GotVCurveParams) {
    //		answer = MessageBox("Already have auto focus calibrations.  Want to replace them?", YESNO, true);
    //        if (answer != YES)
    //			return false;
    //	}

    // Ask user if star list already defined?

    answer = MessageBox("Is star list already defined?", YESNO, true);
    if (answer != YES) {
        mainWindow->StatusPrint("*** Info - Please define star list and start again");
        return false;
    }

    // Get current focuser position and temperature

    if (! mainWindow->zwoEAFFocuser->GetPosition(&focuserPosition)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position. Aborted.");
        return false;
    }
    if (! mainWindow->zwoEAFFocuser->GetTemperature(&curTemp)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser temperature. Aborted.");
        return false;
    }

    // Move focuser to starting position

    if (focuserPosition != settings->CalStartFocusPosition) {
        if (! mainWindow->zwoEAFFocuser->MoveAbs(settings->CalStartFocusPosition)) {
            mainWindow->StatusPrint("*** Warning - Can't move focuser starting cal position. Aborted.");
            return false;
        }
        focuserPosition = settings->CalStartFocusPosition;
        sprintf(Message, "*** Info - Current focuser position: %d.\n", focuserPosition);
        mainWindow->StatusPrint(Message);
    }

    // Main loop to acquire half flux diameters versus focus position

    numPts = 0;
    do {

        // Take set of frames at current focus position & compute average HFD for each star

        for (i = 0; i < settings->CalNumFramesPerPoint; i++) {
            if (! ExposeSingleFrame()) {
                sprintf(Message, "Warning - Failed getting focus image number %d for point %d. Aborted.\n", i, numPts);
                mainWindow->StatusPrint(Message);
                return false;
            }

            // Measure list of stars, finding HFDs

            sptr = CurrentStarList;
            numStarsMeasured = 0;
            while (sptr != nullptr) {
                if (! MeasureFocusingHFD(&ccd->Image.light_frame, &starHFDForFrame[numStarsMeasured], &starX, &starY, &starPeak, 2)) {
                    sprintf(Message, "*** Warning - Invalid HFD of %lf (Star#%d, x: %lf, y: %lf). Abort.\n",
                            starHFDForFrame[numStarsMeasured], numStarsMeasured, starX, starY);
                } else {
                    sprintf(Message, "Star: #%d, x: %lf, y: %lf, Peak:%lf, HFD: %lf\n", numStarsMeasured, starX, starY,
                            starPeak, starHFDForFrame[numStarsMeasured]);
                    numStarsMeasured++;
                }
                mainWindow->StatusPrint(Message);
                sptr = sptr->next;
            }
            CalcAveStdDev(starHFDForFrame, numStarsMeasured, &halfFluxDiameters[i], &stdDevs[i]);

        }

        CalcAveStdDev(halfFluxDiameters, i, &aveHFDs[numPts], &stdDevs[numPts]);
        focuserPositions[numPts] = focuserPosition;
        //		AutoFocusDialog::FormPtr->AddPointVCurve((double)focuserPosition, aveHFDs[numPts]);

        // Check to see if we are done

        if (focuserPosition + settings->CalFocusStepSize > settings->CalEndFocusPosition) break;

        // Move focuser to next position

        focuserPosition += settings->CalFocusStepSize;
        if (! mainWindow->zwoEAFFocuser->MoveAbs(focuserPosition)) {
            mainWindow->StatusPrint("*** Warning - Can't move focuser to next cal position. Aborted.");
            return false;
        }
        sprintf(Message, "*** Info - Current focuser position: %d.\n", focuserPosition);
        mainWindow->StatusPrint(Message);
        numPts++;

    } while (1);

    return true;
} */


bool AutoDefineStarList(IMAGE *image, STAR *starList, PHOTOMETRYSETTINGS *settings) {

    char buffer[80];
    FRAME *frame;
    int x0, y0, x, y, Found, numStars, findRad;
    double rad;
//    QBitArray *DontUse;
    STAR star;

    /* Start with empty star list */

    clearListStars(&CurrentStarList);

    frame = &image->light_frame;
//    npixels = frame->h * frame->w;
//    DontUse = new QBitArray(npixels, true);
//    if (DontUse->at(0) == 0) x0 = 0;
    x0 = frame->x;
    y0 = frame->y;

    numStars = 0;
    defineListDialog->currentStarNum = 0;
    rad = settings->aperatureRadius;
    findRad = int(settings->findRadius);
    for (y=y0+findRad; y<y0+frame->h-findRad; y+=2*findRad) {
        for (x=x0+findRad; x<x0+frame->w-findRad; x+=2*findRad) {
            if (x > 0) {
                Found = FindStar(frame, x-findRad, y-findRad, x+findRad, y+findRad, &star);
                if (Found) {
                    if (doHalfFluxDiameter(&ccd->Image, &star)) {
                        sprintf(buffer, "%d", star.max);
                        currentImageWindow->SetStellarPSFMax(buffer);
                        if (doPhotometry(&ccd->Image, CURRENTIMAGEWINDOW, false, &star)) {
                            if ((star.fwhm > settings->minFWHM) &&
                                (star.fwhm < settings->maxFWHM) && (star.x-rad > 0.0) &&
                                (star.x+rad < x0+frame->w) && (star.y-rad > 0.0) &&
                                (star.y+rad < y0+frame->h)) {
                                if (strlen(ccd->Image.ObjectName) > 0) {
                                    sprintf(star.starID, "%15s-%03i", ccd->Image.ObjectName, defineListDialog->currentStarNum);
                                } else {
                                    sprintf(star.starID, "unknown-%03i", defineListDialog->currentStarNum);
                                }
                                if (! AddStar(&starList, &star))
                                    continue;
                                defineListDialog->currentStarNum++;
                                numStars++;
                            }
                        }
                   }
                }
            }
        }
    }
    return (numStars > 0);
}


bool readBias(char *Dir, IMAGE *Image, int forFrame) {

  char Comment[160], Message[160];
  char fileName[160], frameName[20];
  int anynull, status, nfound;
  float nullval;
  long naxes[2], fpixel, npixels;
  fitsfile *fptr;
  FRAME *frame, *biasFrame;

  switch (forFrame) {
    case DARK_INDEX:
      frame = &Image->dark_frame;
      strncpy(frameName, "Dark", sizeof(frameName)-1);
      break;
    case LIGHT_INDEX:
      frame = &Image->light_frame;
      strncpy(frameName, "Light", sizeof(frameName)-1);
      break;
    default:
      mainWindow->StatusPrint("*** Warning - Invalid 'forFrame' in readBias\n");
      return false;
  }
  biasFrame = &Image->bias_frame;
  biasFrame->active = false;

  /* Form compatible file name and open it */

  sprintf(fileName, "%s/Bias%s.fits",
          Dir, binningString[frame->binning]);
//  if (Image->bias_frame.exposure >= 10.0) {
//      sprintf(fileName, "%s/Bias%s_%d.fits",
//          Dir, binningString[frame->binning],
//          int(Image->bias_frame.exposure));
//  } else {
//      sprintf(fileName, "%s/Bias%s_%dms.fits", Dir, binningString[frame->binning],
//          int(Image->bias_frame.exposure*1000));
//  }

  /* Open fits file for reading */

  status = 0;
  if (ffopen(&fptr, fileName, READONLY, &status)) {
      ShowFitsError();
      return false;
  }

  /* get image keywords */

  if (fits_read_keys_lng(fptr, "NAXIS", 1, 2, naxes, &nfound, &status)) {
      ShowFitsError();
      return false;
  }
  npixels = naxes[0]*naxes[1];
  biasFrame->w = int(naxes[0]);
  biasFrame->h = int(naxes[1]);

  if ((biasFrame->w != frame->w) ||
      (biasFrame->h != frame->h)) {
    sprintf(Message, "*** Warning - %s (%d,%d) & Bias (%d,%d) sizes"
        " not compatible, aborting...\n", frameName,
        frame->w, frame->h, biasFrame->w, biasFrame->h);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TDOUBLE, "EXPOSURE", &biasFrame->exposure, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (fits_read_key(fptr, TDOUBLE, "CCDTEMP", &biasFrame->CCDTemp, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (fabs(biasFrame->CCDTemp-frame->CCDTemp) > MAXTEMPDIFF) {
    sprintf(Message, "*** Warning - Temp diff between light and bias frames"
        " too big: %f %f\n", frame->CCDTemp, biasFrame->CCDTemp);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TDOUBLE, "AIRTEMP", &biasFrame->AirTemp, Comment, &status)) {
      ShowFitsError();
      biasFrame->AirTemp = -999.0;
      mainWindow->StatusPrint("*** Warning bias fits has no AIRTEMP keyword.");
  }

  status = 0;
  if (fits_read_key(fptr, TINT, "STARTX", &biasFrame->x, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }
  if (fits_read_key(fptr, TINT, "STARTY", &biasFrame->y, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if ((biasFrame->x != frame->x) ||
      (biasFrame->y != frame->y)) {
    sprintf(Message, "*** Warning - Light (%d,%d) & Bias (%d,%d) start"
        " positions not compatible, aborting...\n",
        frame->x, frame->y, biasFrame->x, biasFrame->y);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TINT, "BINNING", &biasFrame->binning, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (biasFrame->binning != frame->binning) {
    sprintf(Message, "*** Warning - Light (%d) & Bias (%d) binning"
        " not the same, aborting...\n",
        frame->binning, biasFrame->binning);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TINT, "WHICHCCD", &biasFrame->whichCCD, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (biasFrame->whichCCD != frame->whichCCD) {
    sprintf(Message, "*** Warning - Light (%d) & Bias (%d) whichCCD"
        " not the same, aborting...\n",
        frame->whichCCD, biasFrame->whichCCD);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  // Allocate memory for image

  if (biasFrame->frame == nullptr)
      biasFrame->frame = (ushort *) malloc(size_t(npixels)*sizeof(ushort));

  /* read in image */

  fpixel = 1;
  nullval = 0;
  if (fits_read_img(fptr, TUSHORT, fpixel, npixels, &nullval,
            biasFrame->frame, &anynull, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  fits_close_file(fptr, &status);
  biasFrame->active = true;

  return true;
}


void EndCCDExposure(CCD *ccd, StartExposureParams2 *expose) {

    EndExposureParams  end_exposure_params;

    switch (ccd->make) {
        case SBIG_MAKE:
            end_exposure_params.ccd = expose->ccd;
            pCam_EndExposure(&end_exposure_params);
            break;
        case APOGEE47P_MAKE:
            break;
        case APOGEEU8300_MAKE:
            break;
        case SXPRESS_MAKE:
            break;
        case MEADE_MAKE:
            break;
        case SSPRO_MAKE:
            break;
        case SSAG_MAKE:
            break;
    }

    return;
}


void pCam_GetStatusString(char *text)
{
//  return pCam->GetErrorString();
    strcpy(text, "Error Not Available");
    return;
}


bool StartExposure(CCD *ccd, StartExposureParams2 *expose, StartReadoutParams *readout) {

    int ret;
    bool success=false;

    if (readout == nullptr) ret = 0; // Just to get rid of compiler warning

    ret = success = false;
    switch (ccd->make) {
        case SBIG_MAKE:
            ret = pCam_StartExposure(expose);
            success = (ret == CE_NO_ERROR);
            break;
        case SXPRESS_MAKE:
            if (! mainWindow->sxpress->StartExposure(expose, readout)) {
                mainWindow->StatusPrint("*** WARNING - Can't start exposure (StartExposure)\n");
                success = false;
            } else
                success = true;
            break;
        case SSPRO_MAKE:
//			success = ssCam_StartExposure(expose, readout);
            break;
    }

    return success;
}


double doPolyFit(double *xData, double *yData, double *yErr, int numPts, double *parms, int order) {

    gsl_matrix *X, *cov;
    gsl_vector *y, *w, *c;
    double chiSq;

    X = gsl_matrix_alloc (numPts, order+1);
    y = gsl_vector_alloc (numPts);
    w = gsl_vector_alloc (numPts);

    c = gsl_vector_alloc (order+1);
    cov = gsl_matrix_alloc (order+1, order+1);

    for (int i=0; i<numPts; i++) {

        double xi = xData[i];
        double yi = yData[i];
        double ei = yErr[i];
        for (int j=0; j<=order; j++) {
            gsl_matrix_set (X, i, j, pow(xi,j));
//        gsl_matrix_set (X, i, 1, xi);
//        gsl_matrix_set (X, i, 2, xi*xi);
        }

        gsl_vector_set (y, i, yi);
        gsl_vector_set (w, i, 1.0/(ei*ei));
    }

    gsl_multifit_linear_workspace * work = gsl_multifit_linear_alloc (numPts, order+1);
    int status = gsl_multifit_wlinear (X, w, y, c, cov, &chiSq, work);
    if (status == 0) {
    }
    gsl_multifit_linear_free (work);

#define C(i) (gsl_vector_get(c,(i)))
#define COV(i,j) (gsl_matrix_get(cov,(i),(j)))

        for (int i=0; i<=order; i++) {
            parms[i] = C(i);
        }

//        char Message[200];
//        sprintf (Message, "# best fit: Y = %g + %g X + %g X^2\n",
//                C(0), C(1), C(2));
//        mainWindow->StatusPrint(Message);

//        printf ("# covariance matrix:\n");
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "[ %+.5e, %+.5e, %+.5e  \n",
//                   COV(0,0), COV(0,1), COV(0,2));
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "  %+.5e, %+.5e, %+.5e  \n",
//                   COV(1,0), COV(1,1), COV(1,2));
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "  %+.5e, %+.5e, %+.5e ]\n",
//                   COV(2,0), COV(2,1), COV(2,2));
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "# chisq = %g\n", chiSq);
//        mainWindow->StatusPrint(Message);

        gsl_matrix_free (X);
    gsl_vector_free (y);
    gsl_vector_free (w);
    gsl_vector_free (c);
    gsl_matrix_free (cov);

    return chiSq;
}

double doSplineFit(double *xData, double *yData, double *yErr, int numPts, double *ySmooth) {

#define NCOEFFS 12
#define NBREAK   (NCOEFFS - 2)

    const size_t n = numPts;
    const size_t ncoeffs = NCOEFFS;
    const size_t nbreak = NBREAK;
    size_t i, j;
    gsl_bspline_workspace *bw;
    gsl_vector *B;
    gsl_rng *r;
    gsl_vector *c, *w;
    gsl_vector *x, *y;
    gsl_matrix *X, *cov;
    gsl_multifit_linear_workspace *mw;
    double chisq, xMin, xMax;

    gsl_rng_env_setup();
    r = gsl_rng_alloc(gsl_rng_default);

    /* allocate a cubic bspline workspace (k = 4) */

    bw = gsl_bspline_alloc(4, nbreak);
    B = gsl_vector_alloc(ncoeffs);

    x = gsl_vector_alloc(n);
    y = gsl_vector_alloc(n);
    X = gsl_matrix_alloc(n, ncoeffs);
    c = gsl_vector_alloc(ncoeffs);
    w = gsl_vector_alloc(n);
    cov = gsl_matrix_alloc(ncoeffs, ncoeffs);
    mw = gsl_multifit_linear_alloc(n, ncoeffs);

    /* this is the data to be fitted */

    xMin = 1.0e10;
    xMax = -1.0e10;
    for (i = 0; i < n; ++i) {
        if (xData[i] < xMin) xMin = xData[i];
        if (xData[i] > xMax) xMax = xData[i];
        gsl_vector_set(x, i, xData[i]);
        gsl_vector_set(y, i, yData[i]);
        gsl_vector_set(w, i, 1.0 / (yErr[i] * yErr[i]));
    }

    /* use uniform breakpoints on [xMin, xMax] */

    gsl_bspline_knots_uniform(xMin, xMax, bw);

    /* construct the fit matrix X */

    for (i = 0; i < n; ++i)
    {
        double xi = gsl_vector_get(x, i);

        /* compute B_j(xi) for all j */

        gsl_bspline_eval(xi, B, bw);

        /* fill in row i of X */

        for (j = 0; j < ncoeffs; ++j)
        {
            double Bj = gsl_vector_get(B, j);
            gsl_matrix_set(X, i, j, Bj);
        }
    }

    /* do the fit */

    gsl_multifit_wlinear(X, w, y, c, cov, &chisq, mw);

//    dof = n - ncoeffs;
//    tss = gsl_stats_wtss(w->data, 1, y->data, 1, y->size);
//    Rsq = 1.0 - chisq / tss;

//    fprintf(stderr, "chisq/dof = %e, Rsq = %f\n",
//            chisq / dof, Rsq);

//    printf("\n\n");

    /* output the smoothed curve */
    {
        double xi, yi, yerr;

        for (int i=0; i<numPts; i++) {
            xi = xData[i];
            gsl_bspline_eval(xi, B, bw);
            gsl_multifit_linear_est(B, c, cov, &yi, &yerr);
            ySmooth[i] = yi;
//            printf("%f %f\n", xi, yi);
        }
    }

    gsl_rng_free(r);
    gsl_bspline_free(bw);
    gsl_vector_free(B);
    gsl_vector_free(x);
    gsl_vector_free(y);
    gsl_matrix_free(X);
    gsl_vector_free(c);
    gsl_vector_free(w);
    gsl_matrix_free(cov);
    gsl_multifit_linear_free(mw);

    return chisq;
}



void doCenterStar() {


}


bool doCopyStarList(STAR **newList, STAR *oldList) {

    STAR *endPtr, *curPtr, *newPtr;

    *newList = endPtr = nullptr;
    curPtr = oldList;
    while (curPtr != nullptr) {
        newPtr = (STAR *) malloc(sizeof(STAR));
        if (newPtr == nullptr) {
            mainWindow->StatusPrint("*** Fatal - Can't allocate memory for new Star list (doCopyStarList)");
            return false;
        }
        memcpy(newPtr, curPtr, sizeof(STAR));
        newPtr->next = newPtr->prev = nullptr;
        if (*newList == nullptr) {
            *newList = newPtr;
            endPtr = newPtr;
        } else {
            endPtr->next = newPtr;
            newPtr->prev = endPtr;
            endPtr = newPtr;
        }
        curPtr = curPtr->next;
    }

    return true;
}


bool AdjustListStars(IMAGE *Image, STAR **starList, bool *retry, int whichWindow) {

    char buffer[300];
    int answer;
    STAR *sPtr;
    bool Continue;

    answer = yesNoDialog->ShowTheDialog("Want to adjust star list (Yes=adjust, "
        "No=skip this image, Cancel=Abort)?");

    if (answer == CANCEL)  // Abort
        Continue = false;

    else if (answer == YES) {  // Adjust list star positions: either redefine or just shift

        answer = yesNoDialog->ShowTheDialog("Want to clear/redefine list or just shift (Yes=redefine, "
                                            "No=shift, Cancel=Abort)?");
        if (answer == YES) {
            loadImageImaging(Image->light_frame.frame, Image->light_frame.w, Image->light_frame.h);
            clearListStars(starList);
            ShowDefineListDialog();
            CurrentStarListDefined = false;
            while (! CurrentStarListDefined) {
                RunMainIteration(0.1);
            }
            *retry = true;
            Continue = true;

        } else if (answer == NO) {  // Adjust list star positions based on shift of 1st star in list

            int starX=0, starY=0, offsetX, offsetY;
            answer = okayDialog->ShowTheDialog("Right click on first star on list, then click Okay");
            if (answer == CANCEL) return false;
            sPtr = *starList;
            if (whichWindow == CURRENTIMAGEWINDOW) {
                currentImageWindow->GetStellarPSFX(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starX);
                currentImageWindow->GetStellarPSFY(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starY);
            } else if (whichWindow == CURRENTFOCUSIMAGEWINDOW) {
                autoFocusCalDialog->GetStellarPSFX(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starX);
                autoFocusCalDialog->GetStellarPSFY(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starY);
            }
            offsetX = starX - sPtr->x;
            offsetY = starY - sPtr->y;
            while (sPtr != nullptr) {
                sPtr->x += offsetX;
                sPtr->y += offsetY;
                sPtr = sPtr->next;
            }
            *retry = true;
            Continue = true;

        } else {  // Cancel
            Continue = false;
        }

    } else { /* NO */
        *retry = false;
        Continue = true;
    }

    return Continue;
}


STANDARDSTAR *loadAAVSOFieldStarsByName(char *fieldName, int fieldType) {

    STANDARDFIELD *sptr, standField;
    bool found, Accepted;
    int result;
    char buffer[200], Message[500];

    strncpy(buffer, STANDARD_FIELDS_FILENAME, sizeof(buffer));
    if (! SetupStandardFields(buffer))
        return nullptr;

    // Find field in standard field list if standard field

    if (fieldType == STAR_FIELD_TYPES::STANDARD_PHOT_FIELD) {
        sptr = standardFieldHead;
        found = false;
        while (sptr != nullptr) {
            result = strcmp(sptr->name, fieldName);
            if (result == 0) {
                found = true;
                break;
            } else if (result > 0) {
                break;
            }
            sptr = sptr->next;
        }

        if (! found) {
            sprintf(Message, "*** Warning - Can't find standard field: %s in list (on_LoadStandardsButton_clicked)", fieldName);
            mainWindow->StatusPrint(Message);
            return nullptr;
        }

        // Allow user to modify parms

        if (standardFieldParmsDialog == nullptr)
            standardFieldParmsDialog = new StandardFieldParmsDialog();

        memcpy(&standField, sptr, sizeof(standField));
        Accepted = standardFieldParmsDialog->ShowTheDialog(&standField);
        if (! Accepted) return nullptr;

        // Get stars in field

        strncpy(standField.special, "std_field", sizeof(standField.special));
        return mainWindow->loadAAVSOFieldStars(standField.ra, standField.dec, standField.FOV, standField.magLimit, standField.format, standField.special);
    } else if (fieldType == STAR_FIELD_TYPES::TARGET_STAR_FIELD) {
        strncpy(standField.name, fieldName, sizeof(standField.name));
        OBJECT objInfo;
        if (! GetObjectInfo(ccd->Image.ObjectName, &objInfo)) {
            sprintf(Message, "*** Warning - Can't find object %s in Object List\n", ccd->Image.ObjectName);
            mainWindow->StatusPrint(Message);
            return nullptr;
        }
        standField.ra = convertRAString(objInfo.ra);
        standField.dec = convertDECString(objInfo.dec);
        standField.FOV = 30;
        strncpy(standField.format, "json", sizeof(standField.format));
        standField.magLimit = 16.5;
        standField.special[0] = 0;
        return mainWindow->loadAAVSOFieldStars(standField.ra, standField.dec, standField.FOV, standField.magLimit, standField.format, standField.special);
    }
    return nullptr;
}


bool SetupStandardFields(const char *fileName) {

    FILE *fptr;
    char Message[200], buffer[200], fieldName[80], format[80];
    char *cptr;
    STANDARDFIELD *sptr, *next, *newsptr;
    double ra, dec, magLimit;
    int fov, nItems;

    // Clear any previous field definitions

    sptr = standardFieldHead;
    while (sptr != nullptr) {
        next = sptr->next;
        free(sptr);
        sptr = next;
    }
    standardFieldHead = nullptr;

    // Get info on standard fields

        // Open file if there

    fptr = fopen(fileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't find Standard Fields file: %s (SetupStandardFields)", fileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

        // Skip header line

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
        sprintf(Message, "*** Warning - Got premature EOF on file: %s (SetupStandardFields)", fileName);
        mainWindow->StatusPrint(Message);
        fclose(fptr);
        return false;
    }

    // loop to get each field info

    int nFields = 0;
    do {

        // Read next line

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
             break;
        }

        // Get field name

        cptr = strstr(buffer, ",");
        if (cptr == nullptr) {
            sprintf(Message, "*** Warning - Bad format in Standard Field file: %s (SetupStandardFields)", fileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }
        strncpy(fieldName, buffer, size_t(cptr-buffer));
        fieldName[cptr-buffer] = 0;
        cptr++;

        // Get field ra, dec, fov, magnitude limit

        nItems = sscanf(cptr, "%lf , %lf , %i , %lf,%s", &ra, &dec, &fov, &magLimit, format);
        if (nItems != 5) {
            sprintf(Message, "*** Warning - Bad format in Standard Field file: %s (SetupStandardFields)", fileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        // Check Validity of values

        if ((ra < 0.0) || (ra > 24.0) || (dec < -90.0) || (dec > 90.0) || (fov < 0) || (fov > 9000.0) || (magLimit < 0.0) || (magLimit > 20.0)) {
            sprintf(Message, "*** Warning - Bad Standard Field value in file: %s (SetupStandardFields)", fileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        // Put into linked list of possible fields

        newsptr = (STANDARDFIELD *) (malloc(sizeof(STANDARDFIELD)));
        if (newsptr == nullptr) {
            mainWindow->StatusPrint("*** Warning - Can't allocate memory for standard field. (SetupStandardFields)");
            fclose(fptr);
            return false;
        }
        strncpy(newsptr->name, fieldName, 80);
        strncpy(newsptr->format, format, sizeof(newsptr->format));
        newsptr->ra = ra;
        newsptr->dec = dec;
        newsptr->FOV = fov;
        newsptr->magLimit = magLimit;
        newsptr->next = newsptr->prev = nullptr;

        if (standardFieldHead == nullptr) {
            standardFieldHead = newsptr;
        } else if (strcmp(newsptr->name, standardFieldHead->name) <= 0) {
            newsptr->next = standardFieldHead;
            standardFieldHead->prev = newsptr;
            standardFieldHead = newsptr;
        } else {
           sptr = standardFieldHead;
           while (sptr != nullptr) {
               if (strcmp(newsptr->name, sptr->name) <= 0) {
                   if (sptr->prev != nullptr) {
                       sptr->prev->next = newsptr;
                       newsptr->prev = sptr->prev;
                       newsptr->next = sptr;
                       sptr->prev = newsptr;
                   }
               }
            }
        }
        nFields++;
    } while (! feof(fptr));
    fclose(fptr);

    if (nFields <= 0) {
        sprintf(Message, "*** Warning - Read in 0 fields from file %s (SetupStandardFields)", fileName);
        mainWindow->StatusPrint(Message);
        return false;
    } else {
        sprintf(Message, "*** Info - Read in %i fields from file %s (SetupStandardFields)", nFields, fileName);
        mainWindow->StatusPrint(Message);
    }

    return true;
}

bool loadPlateSolution(char *fileName) {

    char Message[500];
    FILE *fptr;
    if (fileName == nullptr)
        return false;

    sprintf(Message, "*** Info - Loading astrometry solution from file: %s.", fileName);
    mainWindow->StatusPrint(Message);

    // Load astrometry solution from file

    fptr = fopen(fileName, "rb");
    if (fptr == nullptr) return false;

    fread(&plateSolution, sizeof(plateSolution), 1, fptr);
    fread(&refStars, sizeof(refStars), 1, fptr);
    fread(&plateStars, sizeof(plateStars), 1, fptr);
    fclose(fptr);

    // fclose(fptr);

    // Let user know what was read in

    PLATESOLU *sPtr = &plateSolution;
    sprintf(Message, "\n\nSoln status: %i\n"
                    "Coef: %lf %lf %lf %lf %lf %lf\n"
                    "PixelScale: %lf\n"
                    "ErrorEst: %lf\n"
                    "FieldCenter: %lf %lf\n"
                    "InitFieldCenter: %lf %lf\n",
            sPtr->status,
            sPtr->coeffs[0], sPtr->coeffs[1], sPtr->coeffs[2],
            sPtr->coeffs[3], sPtr->coeffs[4], sPtr->coeffs[5],
            sPtr->PixelScale, sPtr->ErrorEst,
            sPtr->FieldCenterRA, sPtr->FieldCenterDEC,
            sPtr->InitFieldCenterRA, sPtr->InitFieldCenterDEC);
    mainWindow->StatusPrint(Message);
    return true;
}

void doUpdatePlateSolution() {

    char Message[200];
    STAR star;

    if (plateSolution.status == 0) {
        if (refStars.numStars > 0) {
            if (plateStars.numStars > 0) {
                int numUpdated = 0;
                double findRad = photometrySettings.findRadius;
                for (int i=0; i<plateStars.numStars; i++) {
                    double starX = double(plateStars.pixelX[i]);
                    double starY = double(plateStars.pixelY[i]);
                    double xmin = int(round(starX - findRad));
                    double xmax = int(round(starX + findRad));
                    double ymin = int(round(starY - findRad));
                    double ymax = int(round(starY + findRad));
                    bool Found = FindStar(&ccd->Image.light_frame, xmin, ymin, xmax, ymax, &star);
                    if (! Found) {
                        sprintf(Message, "*** WARNING - Can't find star #%d at (%7.2f,%7.2f)\n",
                            i, starX, starY);
                        mainWindow->StatusPrint(Message);
                    } else if ((fabs(starX-star.x) > findRad) || (fabs(starY-star.y) > findRad)) {
                        sprintf(Message, "*** WARNING - Star #%d at (%7.2f,%7.2f) shifted by: (%5.1f,%5.1f)\n",
                            i, starX, starY, (starX-star.x), (starY-star.y));
                        mainWindow->StatusPrint(Message);
                    } else {
                        sprintf(Message, "*** INFO - Updated position for star #%d is: (%7.2f,%7.2f) was (%7.2f,%7.2f)\n", i, star.x, star.y, starX, starY);
                        mainWindow->StatusPrint(Message);
                        plateStars.pixelX[i] = star.x;
                        plateStars.pixelY[i] = star.y;
                        numUpdated++;
                    }
                }
                if (numUpdated < 1) {
                    MessageBox("*** Warning - can't find at least 1 star to compute shifts.\n"
                        "              Plate Solution taken AS IS!\n", OKAY, true);
                } else {
                    ComputePlateSolution();
                }
            }
        }
    } else {
        MessageBox("Don't have a solution to assign.", OKAY, true);
    }

}


int StandardStarsToStarList(STANDARDSTAR *standardList, STAR **starList) {

    STANDARDSTAR *sStarptr;
    STAR *sptr, *endPtr;
    int numStars;
    bool success;
    double x, y;

    clearListStars(starList);
    *starList = nullptr;

    sStarptr = standardList;
    numStars = 0;
    endPtr = nullptr;
    while (sStarptr != nullptr) {
       x = y = 0.0;
       success = Equatorial2Pixel(sStarptr->ra, sStarptr->dec, &x, &y);
       if ((x < ccd->Image.light_frame.w) && (x >= 0) &&
           (y < ccd->Image.light_frame.h) && (y >= 0) && success) {
           sptr = (STAR *) malloc(sizeof(STAR));
           if (sptr == nullptr) {
               mainWindow->StatusPrint("*** FATAL - Can't allocate memory for star list star");
               return 0;
           }
           sptr->dec = sStarptr->dec;
           sptr->ra = sStarptr->ra;
           sptr->x = x;
           sptr->y = y;
           sptr->flux = 0.0;
           sptr->fwhm = 0.0;
           sptr->found = false;
           sptr->mag = 0.0;
           sptr->magErr = 0.0;
           sptr->max = 0;
           sptr->measured = false;
           sptr->next = sptr->prev= nullptr;
           sptr->skyFlux = 0.0;
           sptr->standardStar = sStarptr;

           if (*starList == nullptr) {
               *starList = sptr;
               endPtr = sptr;
           } else {
               endPtr->next = sptr;
               sptr->prev = endPtr;
               endPtr = sptr;
           }
           numStars++;
       }
       sStarptr = sStarptr->next;
    }

    return numStars;

}


bool loadInstrumentMags(INSTRUMENTSTAR **instrumentStarHead) {

    FILE *fptr;
    char Message[1000], buffer[200], filter, *cptr1, *cptr2, ImageFileName[80], AUID[20];
    int starNum, UTHours, UTMins, UTSecs, starFlux, skyFlux, nRecords, nStars, seqNum, photVersion;
    int nItems;
    double ra, dec, hjd, ut, mag, magErr, fwhm, airmass, peak;
    INSTRUMENTSTAR *newsptr, *sptr;
    PHOTOMETRYPOINT *pptr;

    // Ask user for photometry file name & open it

    QFileDialog dialog(mainWindow, "Open photometry File");
    QString fileName = QFileDialog::getOpenFileName(mainWindow, "Open Photometry File", BASE_PATH, "All Files (*.*)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open photometry data file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Read in photometry format version

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
        sprintf(Message, "*** FATAL - Can't read from photometry file: %s", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    nItems = sscanf(buffer, "Format: %d", &photVersion);
    if ((nItems != 1) || (photVersion < OLDEST_PHOTOMETRY_FORMAT) || (photVersion > CURRENT_PHOTOMETRY_FORMAT)) {
        sprintf(Message, "*** FATAL - Bad photometry format version: %s", buffer);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Read in photometry data and assign to instrument stars

    nRecords = 0;
    nStars = 0;
    do {
        // Read in a record

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) break;

        peak = -1;
        switch (photVersion) {

            case CURRENT_PHOTOMETRY_FORMAT:
                nItems = sscanf(buffer, "%11s %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf %lf  %c",
                                    AUID, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &peak, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 15) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    return false;
                }
                break;
            case 1:
                nItems = sscanf(buffer, "%d %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf  %c",
                                    &starNum, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 14) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    return false;
                }
                break;
            default:
                sprintf(Message, "*** FATAL - Bad photometry format version: %d", photVersion);
                mainWindow->StatusPrint(Message);
                return false;
        }


        ImageFileName[0] = 0;
        seqNum = -1;
        cptr1 = strstr(buffer, ".fits");
        if (cptr1 != nullptr) {
            cptr2 = strrchr(buffer, ' ');
            if (cptr2 != nullptr) {
                strncpy(ImageFileName, cptr2, sizeof(ImageFileName));
                cptr1 -= 7;
                seqNum = atoi(cptr1);
            }
        }

        if (peak > 60000) {
            sprintf(Message, "*** Warning - Skipping photometry of star #%d at time: %d:%d:%d due to saturation, peak: %lf", starNum, UTHours, UTMins, UTSecs, peak);
            mainWindow->StatusPrint(Message);
            nRecords++;
            continue;
        }

        // Make photometry point

        pptr = (PHOTOMETRYPOINT *) malloc(sizeof(PHOTOMETRYPOINT));
        if (pptr == nullptr) {
            mainWindow->StatusPrint("*** Warning - Can't allocate memory for photometry point");
            return false;
        }
        pptr->airMass = airmass;
        pptr->mag = mag;
        pptr->magErr = magErr;
        pptr->next = nullptr;
        pptr->prev = nullptr;
        pptr->filter = filter;
        pptr->seqNum = seqNum;
        pptr->HJD = hjd;
        ConvertHMStoUT(UTHours, UTMins, UTSecs, &ut);
        pptr->UT = ut;
        pptr->skyFlux = skyFlux;
        pptr->starFlux = starFlux;
        strncpy(pptr->ImageFileName, ImageFileName, sizeof(pptr->ImageFileName));

        // Search instrument star list for star with same AUID

        sptr = *instrumentStarHead;
        while (sptr != nullptr) {
            if (strncmp(sptr->AUID, AUID, sizeof(AUID)) == 0) break;
            sptr = sptr->next;
        }

        // Check if we have a match

        if (sptr == nullptr) {  // If no match found, make a new instrument star & put in list

            newsptr = (INSTRUMENTSTAR *) malloc(sizeof(INSTRUMENTSTAR));
            if (newsptr == nullptr) {
                mainWindow->StatusPrint("*** Warning - Can't allocate memory for instrument star");
                free(pptr);
                return false;
            }

            // Put this star into list, sorted by star AUID

            strncpy(newsptr->AUID, AUID, sizeof(AUID));
            newsptr->dec = dec;
            newsptr->ra = ra;
            newsptr->head = newsptr->tail = pptr;
            newsptr->matchPtr = nullptr;
            newsptr->prev = newsptr->next = nullptr;
            newsptr->Use = true;
            sptr = *instrumentStarHead;
            INSTRUMENTSTAR *savePtr;
            while (sptr != nullptr) {
                if (strncmp(AUID, sptr->AUID, sizeof(AUID)) < 0) {  // This is where to put star
                    newsptr->next = sptr;
                    newsptr->prev = sptr->prev;
                    if (sptr->prev != nullptr) {
                        sptr->prev->next = newsptr;
                    } else {
                        *instrumentStarHead = newsptr;
                        sptr->prev = newsptr;
                    }
                    break;
                } else {
                    savePtr = sptr;
                    sptr = sptr->next;
                }
            }
            if (sptr == nullptr) { // either have null list or at the end of list
                if (*instrumentStarHead == nullptr) {
                    *instrumentStarHead = newsptr;     // null list
                } else {
                    savePtr->next = newsptr;   // put new star at end of list
                    newsptr->prev = savePtr;
                }
            }
            nStars++;

        } else { // Star found, put in photometry point

            sptr->tail->next = pptr;
            pptr->prev = sptr->tail;
            sptr->tail = pptr;
        }
        nRecords++;
    } while (! feof(fptr));
    fclose(fptr);

    sprintf(Message, "*** Info - Read %d photometry records from file %s and put into %d stars",
            nRecords, FileName, nStars);
    mainWindow->StatusPrint(Message);

    // Report to user results

    sptr = *instrumentStarHead;
    int numPhots;
    while (sptr != nullptr) {
        numPhots = 0;
        sprintf(Message, "\nStar %11s  RA: %8.5lf  DEC: %8.5lf", sptr->AUID, sptr->ra, sptr->dec);
        mainWindow->StatusPrint(Message);
        pptr = sptr->head;
        while (pptr != nullptr) {
            sprintf(buffer, "%7.3lf %c %6.3lf +/- %5.3lf  ", pptr->airMass, pptr->filter, pptr->mag, pptr->magErr);
            mainWindow->StatusPrint(buffer);
            pptr = pptr->next;
            numPhots++;
        }
        sprintf(buffer, "Star %11s had %d photometry points", sptr->AUID, numPhots);
        mainWindow->StatusPrint(buffer);
        sptr = sptr->next;
    }

    return true;
}


bool loadTransforms(TRANSCOEFF *transCoeff, AIRMASS *airMassCoeffs) {

    FILE *fptr;
    char Message[1000], buffer[200], filterName;
    int valid, nItems, iFilter;
    double K, KErr, Kp, KpErr;
    double TColor, TColorErr, ZColor, ZColorErr, ZPColor, ZPColorErr, ZP, ZPErr;

    // Ask user for name of transform coefficent file

    QFileDialog dialog(mainWindow, "Open Transform Coefficients File");
    QString fileName = QFileDialog::getOpenFileName(mainWindow, "Open Transform File", BASE_PATH, "Transform Files (*.trn)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open Transform Coefficients file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }


    // Read in transform coefficients & save them in passed structure.

        // Read in air mass coefficents header

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
            sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        if (strncmp(buffer, TRANSFORM_AIRMASS_COEFF_HEADER, sizeof(buffer)) != 0) {
            sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

            // Read in air mass coefficients for each filter

        for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }

            nItems = sscanf(buffer, "Filter: %c, Valid: %d, K: %lf +/- %lf, K':%lf +/- %lf\n",
                   &filterName, &valid, &K, &KErr, &Kp, &KpErr);
            if (nItems != 6) {
                sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }
            iFilter = MapFilterToIndex[filterName-'A'];
            airMassCoeffs->Valid[iFilter] = valid;
            airMassCoeffs->K[iFilter] = K;
            airMassCoeffs->KErr[iFilter] = KErr;
            airMassCoeffs->Kp[iFilter] = Kp;
            airMassCoeffs->KpErr[iFilter] = KpErr;
        }

            // Read in transform coefficents header

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
            sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        if (strncmp(buffer, TRANSFORM_COEFF_HEADER, sizeof(buffer)) != 0) {
            sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        // Read in transform coefficients for each filter

        for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }
            nItems = sscanf(buffer, "Filter: %c, Valid: %d, TColor: %lf +/- %lf, ZColor: %lf +/- %lf, ZPColor: %lf +/- %lf, ZP: %lf +/- %lf\n",
                            &filterName, &valid, &TColor, &TColorErr, &ZColor, &ZColorErr, &ZPColor, &ZPColorErr, &ZP, &ZPErr);

            if (nItems != 10) {
                sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }
            iFilter = MapFilterToIndex[filterName-'A'];
            transCoeff->valid[iFilter] = valid;
            transCoeff->TColor = TColor;
            transCoeff->TColorErr = TColorErr;
            transCoeff->ZColor = ZColor;
            transCoeff->ZColorErr = ZColorErr;
            transCoeff->ZPColor[iFilter] = ZPColor;
            transCoeff->ZPColorErr[iFilter] = ZPColorErr;
            transCoeff->ZP[iFilter] = ZP;
            transCoeff->ZPErr[i] = ZPErr;
        }

        return true;
}


bool TransformToStandard(INSTRUMENTSTAR *instrumentStarHead, AIRMASS *airMass, TRANSCOEFF *transCoeffs) {

    INSTRUMENTSTAR *sptr;
    int iFilter;

    // Check that we have stars

    if (instrumentStarHead == nullptr) {
        mainWindow->StatusPrint("*** Info - Instrument star list is empty, nothing to do.");
        return false;
    }

    // Compute zero airmass magnitudes

    if (! ComputeZeroAirmassMags(instrumentStarHead, airMass)) {
        mainWindow->StatusPrint("*** FATAL - Transformations to standard mags failed in computing zero airmass mags");
        return false;
    }

    // Loop over stars converting to magnitude standard

    sptr = instrumentStarHead;
    while (sptr != nullptr) {

        // Loop over filters

        for (iFilter=0; iFilter<MAXNUMPHOTFILTERS; iFilter++) {
            double color = sptr->zeroAMMag[0] - sptr->zeroAMMag[1];
            color = transCoeffs->TColor*color + transCoeffs->ZColor;
            sptr->correctedMag[iFilter] = sptr->zeroAMMag[iFilter] + (transCoeffs->ZPColor[iFilter] * color + transCoeffs->ZP[iFilter]);
            double magErr = sptr->zeroAMMagErr[iFilter];
            double ZPErr = transCoeffs->ZPErr[iFilter];
            double ZPColorErr = transCoeffs->ZPColorErr[iFilter] * color;
            sptr->correctedMagErr[iFilter] = sqrt(magErr*magErr + ZPErr*ZPErr + ZPColorErr*ZPColorErr);
        }

        sptr = sptr->next;
    }

    return false;
}

bool loadDiffInstrumentMags(DIFFPHOTSET *setPtr) {

    FILE *fptr;
    char Message[1000], buffer[200], filter, *cptr1, *cptr2, ImageFileName[80], AUID[20];
    int starNum, UTHours, UTMins, UTSecs, starFlux, skyFlux, nRecords, nStars, seqNum, photVersion;
    int nItems, nPhots, iStar;
    double ra, dec, hjd, ut, mag, magErr, fwhm, airmass, peak;
    INSTRUMENTSTAR *newsptr, *sptr;
    DIFFPHOT *dpPtr;

    // Ask user for photometry file name & open it

    QFileDialog dialog(mainWindow, "Open differential photometry File");
    QString fileName = QFileDialog::getOpenFileName(mainWindow, "Open Photometry File", BASE_PATH, "All Files (*.*)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open differential photometry data file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Read in photometry format version

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
        sprintf(Message, "*** FATAL - Can't read from photometry file: %s", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    nItems = sscanf(buffer, "Format: %d", &photVersion);
    if ((nItems != 1) || (photVersion < OLDEST_PHOTOMETRY_FORMAT) || (photVersion > CURRENT_PHOTOMETRY_FORMAT)) {
        sprintf(Message, "*** FATAL - Bad photometry format version: %s", buffer);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Read in photometry data, collecting up stars and phot data

    nRecords = 0;
    setPtr->numStars = 0;
    nPhots = 0;
    do {
        // Read in a record

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) break;

        peak = -1;
        switch (photVersion) {

            case CURRENT_PHOTOMETRY_FORMAT:
                nItems = sscanf(buffer, "%11s %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf %lf  %c",
                                    AUID, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &peak, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 15) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    return false;
                }
                break;
            case 1:
                nItems = sscanf(buffer, "%d %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf  %c",
                                    &starNum, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 14) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    return false;
                }
                break;
            default:
                sprintf(Message, "*** FATAL - Bad photometry format version: %d", photVersion);
                mainWindow->StatusPrint(Message);
                return false;
        }


        ImageFileName[0] = 0;
        seqNum = -1;
        cptr1 = strstr(buffer, ".fits");
        if (cptr1 != nullptr) {
            cptr2 = strrchr(buffer, ' ');
            if (cptr2 != nullptr) {
                strncpy(ImageFileName, cptr2, sizeof(ImageFileName));
                cptr1 -= 7;
                seqNum = atoi(cptr1);
            }
        }

        if (peak > PEAK_AT_SATURATION) {
            sprintf(Message, "*** Warning - Skipping photometry of star #%d at time: %d:%d:%d due to saturation, peak: %lf", starNum, UTHours, UTMins, UTSecs, peak);
            mainWindow->StatusPrint(Message);
            nRecords++;
            continue;
        }

        // Make photometry point

            // Find star for this record

        iStar = -1;
        for (int i=0; i<setPtr->numStars; i++) {
            if (strncmp(setPtr->stars[i].AUID, AUID, sizeof(AUID)) == 0) {
                iStar = i;
                break;
            }
        }
        DIFFSTAR *sPtr;
        if (iStar < 0) {
            iStar = setPtr->numStars++;
            sPtr = &setPtr->stars[iStar];
            strncpy(sPtr->AUID, AUID, sizeof(sPtr->AUID));
            sPtr->dec = dec;
            sPtr->ra = ra;
            for (int i=0; i<MAXNUMPHOTFILTERS; i++)
                sPtr->standardMag[i] = sPtr->standardMagErr[i] = -999.0;
            if (setPtr->numStars == 1)
                sPtr->type = DIFF_STAR_TYPES::VAR;
            else if (setPtr->numStars == 2)
                sPtr->type = DIFF_STAR_TYPES::COMP;
            else
                sPtr->type = DIFF_STAR_TYPES::CHECK;
        } else {
            sPtr = &setPtr->stars[iStar];
        }

        dpPtr = (DIFFPHOT *) malloc(sizeof(PHOTOMETRYPOINT));
        if (dpPtr == nullptr) {
            mainWindow->StatusPrint("*** Warning - Can't allocate memory for photometry point");
            return false;
        }
        dpPtr->airMass = airmass;
        dpPtr->mag[iStar] = mag;
        dpPtr->magErr[iStar] = magErr;
        dpPtr->next = nullptr;
        dpPtr->prev = nullptr;
        dpPtr->filter = filter;
        dpPtr->seqNum = seqNum;
        dpPtr->HJD = hjd;
        ConvertHMStoUT(UTHours, UTMins, UTSecs, &ut);
        dpPtr->UT = ut;
        dpPtr->skyFlux = skyFlux;
        dpPtr->starFlux = starFlux;
        strncpy(dpPtr->ImageFileName, ImageFileName, sizeof(dpPtr->ImageFileName));
        dpPtr->Colors[iStar] = -999.0;
        dpPtr->ColorErrs[iStar] = -999.0;
        dpPtr->transformedMags[iStar] = -999.0;
        dpPtr->transformedMagErrs[iStar] = -999.0;

        // Check if we have a match

        if (sptr == nullptr) {  // If no match found, make a new instrument star & put in list

            newsptr = (INSTRUMENTSTAR *) malloc(sizeof(INSTRUMENTSTAR));
            if (newsptr == nullptr) {
                mainWindow->StatusPrint("*** Warning - Can't allocate memory for instrument star");
                free(pptr);
                return false;
            }

            // Put this star into list, sorted by star AUID

            strncpy(newsptr->AUID, AUID, sizeof(AUID));
            newsptr->dec = dec;
            newsptr->ra = ra;
            newsptr->head = newsptr->tail = pptr;
            newsptr->matchPtr = nullptr;
            newsptr->prev = newsptr->next = nullptr;
            newsptr->Use = true;
            sptr = *instrumentStarHead;
            INSTRUMENTSTAR *savePtr;
            while (sptr != nullptr) {
                if (strncmp(AUID, sptr->AUID, sizeof(AUID)) < 0) {  // This is where to put star
                    newsptr->next = sptr;
                    newsptr->prev = sptr->prev;
                    if (sptr->prev != nullptr) {
                        sptr->prev->next = newsptr;
                    } else {
                        *instrumentStarHead = newsptr;
                        sptr->prev = newsptr;
                    }
                    break;
                } else {
                    savePtr = sptr;
                    sptr = sptr->next;
                }
            }
            if (sptr == nullptr) { // either have null list or at the end of list
                if (*instrumentStarHead == nullptr) {
                    *instrumentStarHead = newsptr;     // null list
                } else {
                    savePtr->next = newsptr;   // put new star at end of list
                    newsptr->prev = savePtr;
                }
            }
            nStars++;

        } else { // Star found, put in photometry point

            sptr->tail->next = pptr;
            pptr->prev = sptr->tail;
            sptr->tail = pptr;
        }
        nRecords++;
    } while (! feof(fptr));
    fclose(fptr);

    sprintf(Message, "*** Info - Read %d photometry records from file %s and put into %d stars",
            nRecords, FileName, nStars);
    mainWindow->StatusPrint(Message);

    // Report to user results

    sptr = *instrumentStarHead;
    int numPhots;
    while (sptr != nullptr) {
        numPhots = 0;
        sprintf(Message, "\nStar %11s  RA: %8.5lf  DEC: %8.5lf", sptr->AUID, sptr->ra, sptr->dec);
        mainWindow->StatusPrint(Message);
        pptr = sptr->head;
        while (pptr != nullptr) {
            sprintf(buffer, "%7.3lf %c %6.3lf +/- %5.3lf  ", pptr->airMass, pptr->filter, pptr->mag, pptr->magErr);
            mainWindow->StatusPrint(buffer);
            pptr = pptr->next;
            numPhots++;
        }
        sprintf(buffer, "Star %11s had %d photometry points", sptr->AUID, numPhots);
        mainWindow->StatusPrint(buffer);
        sptr = sptr->next;
    }


}

bool TransformToZeroAirMassMags(INSTRUMENTSTAR *instrumentStarHead, AIRMASS *airMassCoeffs) {

    INSTRUMENTSTAR *isPtr;
    STAR *sPtr;

    // Do we have stars?

    if (instrumentStarHead == nullptr) {
        mainWindow->StatusPrint("*** Warning - Instrument star list is empty\n");
        return false;
    }

    // Loop over instrument stars

    isPtr = instrumentStarHead;
    while (isPtr != nullptr) {

        // Loop over photometry points,
    }

    return false;
}


bool ComputeZeroAirmassMags(INSTRUMENTSTAR *instrumentStarHead, AIRMASS *airMassCoeffs) {

    INSTRUMENTSTAR *sptr;
    PHOTOMETRYPOINT *pptr;
    int nPhots[MAXNUMPHOTFILTERS], i, j;
    double mags[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS], magErrs[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
    double airMass[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
    double K[MAXNUMPHOTFILTERS];
    double sumzamMag, sumwgt, zamMag, wgt;

    // Compute zero airmass magnitudes of the photometry of these "standard" stars

    mainWindow->StatusPrint("*** Info - Computing zero air mass mags (ComputeAirMassCoeff)");

    sptr = instrumentStarHead;
    while (sptr != NULL) {

        if (! sptr->Use) {
            sptr = sptr->next;
            continue;
        }

        // Collect up all photometry entries

        pptr = sptr->head;
        for (i=0; i<4; i++) nPhots[i] = 0;
        while (pptr != NULL) {
            switch(pptr->filter) {
                case 'B':
                    mags[0][nPhots[0]] = pptr->mag;
                    magErrs[0][nPhots[0]] = pptr->magErr;
                    airMass[0][nPhots[0]++] = pptr->airMass;
                    break;
                case 'V':
                    mags[1][nPhots[1]] = pptr->mag;
                    magErrs[1][nPhots[1]] = pptr->magErr;
                    airMass[1][nPhots[1]++] = pptr->airMass;
                    break;
                case 'R':
                    mags[2][nPhots[2]] = pptr->mag;
                    magErrs[2][nPhots[2]] = pptr->magErr;
                    airMass[2][nPhots[2]++] = pptr->airMass;
                    break;
                case 'I':
                    mags[3][nPhots[3]] = pptr->mag;
                    magErrs[3][nPhots[3]] = pptr->magErr;
                    airMass[3][nPhots[3]++] = pptr->airMass;
                    break;
            }
            pptr = pptr->next;
        }

        // Compute zero air mass mags

        for (i=0; i<4; i++) { // loop over b, v, r, i

            if (! airMassCoeffs->Valid[i])
                continue;
            K[i] = airMassCoeffs->K[i];

            if (nPhots[i] > 0) {
                sumzamMag = sumwgt = 0.0;
                for (j=0; j<nPhots[i]; j++) {
                    zamMag = mags[i][j] - K[i]*airMass[i][j];
                    wgt = 1.0 / (magErrs[i][j]*magErrs[i][j]);
                    sumzamMag += zamMag * wgt;
                    sumwgt += wgt;
                }
                zamMag = sumzamMag / sumwgt;
                sptr->zeroAMMag[i] = zamMag;
                sptr->zeroAMMagErr[i] = sqrt(1.0/sumwgt);
            } else {
                sptr->zeroAMMag[i] = 999.0;
            }
        }
        sptr = sptr->next;
    }
    mainWindow->StatusPrint("*** Info - Finished computing zero air mass mags (ComputeAirMassCoeff)");

    return true;
}


void WriteCCDAUTOPhotometry(INSTRUMENTSTAR *instrumentStarHead) {

    FILE *fptr;
    char Message[500];
    INSTRUMENTSTAR *sptr;

    // Ask user to browse for output file & open the file

    QFileDialog dialog(mainWindow, "Save Photometry File");
    QString fileName = QFileDialog::getSaveFileName(mainWindow, "Open File", BASE_PATH, "All Files (*.*)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return;

    fptr = fopen(FileName, "w");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open photometry output file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return;
    }

    // Loop over all stars

    fprintf(fptr, "Star #\t RA (hours)\t DEC (degs)\t B +/ Err\t V +/- Err\t R +/- Err\t I +/- Err\n");
    sptr = instrumentStarHead;
    while (sptr != nullptr) {

        fprintf(fptr, "%11s\t %lf\t %lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\n",
                sptr->AUID, sptr->ra, sptr->dec,
                sptr->correctedMag[0], sptr->correctedMagErr[0],
                sptr->correctedMag[1], sptr->correctedMagErr[1],
                sptr->correctedMag[2], sptr->correctedMagErr[2],
                sptr->correctedMag[3], sptr->correctedMagErr[3]);
        sptr = sptr->next;
    }

    fclose(fptr);
}


void WriteAAVSOPhotometry(INSTRUMENTSTAR *instrumentStarHead) {

    Q_UNUSED(instrumentStarHead);

}


void writeTransformedPhotometry(INSTRUMENTSTAR *instrumentStarHead, PHOTOMETRY_RECORD_TYPE type) {

    INSTRUMENTSTAR *isPtr;
    STAR star;
    PHOTOMETRYPOINT *pPtr;

    isPtr = instrumentStarHead;
    while (isPtr != nullptr) {
        star.standardStar = isPtr->matchPtr;
        strncpy(star.starID, isPtr->AUID, sizeof(star.starID));
        star.dec = isPtr->dec;
        star.ra = isPtr->ra;
        pPtr = isPtr->head;
        while (pPtr != nullptr) {
            star.flux = pPtr->starFlux;
            star.skyFlux = pPtr->skyFlux;
            star.fwhm = pPtr->fwhm;
            star.mag = isPtr->correctedMag
            switch (type) {
                case PHOTOMETRY_RECORD_TYPE::CCDAUTO:
                    WriteCCDAUTOPhotometry(instrumentStarHead);
                    break;
                case PHOTOMETRY_RECORD_TYPE::AAVSO_EXTENDED:
                    WriteAAVSOPhotometry(instrumentStarHead);
                    break;
                case PHOTOMETRY_RECORD_TYPE::SCREEN:
                    break;
            }
        isPtr = isPtr->next;

}

bool doPlateSolutionAstrometryNet() {

    char Command[500], Message[500];
    double fieldCenterRA, fieldCenterDEC;
    int hours, mins, degs, result;
    double secs;

    fieldCenterDEC = fieldCenterRA = -999;
    double fieldSearchRadius = 1.0; // degrees
    double fieldScaleLowerBound = 0.1;
    double fieldScaleUpperBound = 1.0;
    ccd->Image.wcsValid = false;

    mainWindow->StatusPrint("*** Info - Performing automatic plate solving on current image using 'Astrometry.net' code.\n");

    // Get estimate of field center (RA,DEC)

    OBJECT obj;
    if (GetObjectInfo(ccd->Image.ObjectName, &obj)) {     // Get from object field in image
        sscanf(obj.ra, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &fieldCenterRA);
        fieldCenterRA *= 360./24.0;
        sscanf(obj.dec, "%d:%d:%lf", &degs, &mins, &secs);
        ConvertDMStoDEC(degs, mins, secs, &fieldCenterDEC);

    } else if (mainWindow->mount.IsConnected()) {   // Get from telescope if connected.
        mainWindow->mount.getRADEC(&fieldCenterRA, &fieldCenterRA);
        fieldCenterRA *= 360.0/24.0;

    } else {
        sprintf(Message, "*** Warning - Can't determine estimate of field center for image: %s (doPlateSolutionAstrometryNet)", ccd->Image.FileName);
    }

    // Construct "solve-field" command line to run Astrometry.net code
    // Format:  solve-field -3 <RA-center-in-degs> -4 <DEC-center-in-degs> -5 <search-radius-in-degs> -O -D /home/Observatory/ImageData/AstrometryTemp
    //          -L <low-bound-to-plate-scale> -H <high-bound-to-plate-scale> -u <units-of-plate-scale> <fits-file>

    if (fieldCenterRA >= 0.0) {
        sprintf(Command,
                "solve-field -3 %6.1lf -4 %6.1lf -5 %5.1lf -O -p -N none -l 30 -D %s -L %6.2lf -H %6.2lf -u app %s",
                fieldCenterRA, fieldCenterDEC, fieldSearchRadius, ASTROMETRY_TEMP_DIR, fieldScaleLowerBound, fieldScaleUpperBound, ccd->Image.FileName);
    } else {
        sprintf(Command, "solve-field -O -p -N none -l 30 -D %s -L %6.2lf -H %6.2lf -u app %s",
                ASTROMETRY_TEMP_DIR, fieldScaleLowerBound, fieldScaleUpperBound, ccd->Image.FileName);
    }
    result = system(Command);
    if (result != 0) {
        sprintf(Message, "*** Warning - Astrometry.net code returned exit error code: %i for image: %s\n", result, ccd->Image.FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // field solve success, get solution

    char *headerStr = nullptr;
    int nKeys=0;
    char WCSFileName[500];
    fitsfile *fptr;
    struct wcsprm *wcs;
    int nRejected, nWCS;

        // Open fits file for reading of solution (*.wcs file)

    char *cPtr1 = strrchr(ccd->Image.FileName, '/');
    if (cPtr1 == nullptr) {
        mainWindow->StatusPrint("*** Fatal - Can't find end of path in image file name.");
        return false;
    }
    cPtr1++;
    char *cPtr2 = strrchr(ccd->Image.FileName, '.');
    if (cPtr1 == nullptr) {
        mainWindow->StatusPrint("*** Fatal - Can't find start of file extension in image file name.");
        return false;
    }
//    cPtr2--;
    char baseName[100];
    memset(baseName, 0, sizeof(baseName));
    strncpy(baseName, cPtr1, (cPtr2-cPtr1));

    sprintf(WCSFileName, "%s/%s.wcs", ASTROMETRY_TEMP_DIR, baseName);
    int status = 0;
    if (ffopen(&fptr, WCSFileName, READONLY, &status)) {
        ShowFitsError();
        return false;
    }

        // Read in fits header int single string to be used by wcslib

    status = 0;
    fits_convert_hdr2str(fptr, 1, nullptr, 0, &headerStr, &nKeys, &status);

    if (status) {
        fits_report_error(stderr, status);
        // Don't forget to close the file on error
        fits_close_file(fptr, &status);
        return false;
    }

        // Setup WCS stuff (get info from fits header)

    status = wcspih(headerStr, nKeys, 0, 0, &nRejected, &nWCS, &wcs);
    if (status != 0) {
        // Handle error
    }

    memcpy(&ccd->Image.wcs, wcs, sizeof(wcsprm));
    ccd->Image.wcsValid = true;

    sprintf(Message, "*** Info - Successfully completed plate solution for %s", ccd->Image.FileName);
    mainWindow->StatusPrint(Message);

    return true;
}
