#include "asicamera.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

ASICamera::ASICamera() {

    Inited = false;
    controlCaps = nullptr;
    numOfControlCaps = -1;
    camID = -1;
    efwInitialized = false;
}


bool ASICamera::EstablishLink(CAMERA_MODELS_DEFINED model) {

    char Message[300], name[160];

    // Get camera name

    strncpy(name, mainWindow->DefinedCameraNames[model], sizeof(name));

    // Get number of ASI cameras attached to computer

    int numDevices = ASIGetNumOfConnectedCameras();

    if (numDevices <= 0) {
        mainWindow->StatusPrint("*** FATAL - No ASI cameras attached.\n");
        return false;
    }

    // Search through attached cameras looking for requested camera

    bool cameraFound = false;
    for (int i=0; i<numDevices; i++) {
        ASIGetCameraProperty(&ASICameraInfo, i);
        if (strncmp(ASICameraInfo.Name, name, sizeof(ASICameraInfo.Name)) == 0) {
            cameraFound = true;
            camID = i;
            break;
        }
    }

    // If camera not found, let user know

    if (! cameraFound) {
        sprintf(Message, "*** WARNING - Can't find camera %s.\n", name);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Open link to camera

    ASI_ERROR_CODE status = ASIOpenCamera(camID);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** WARNING - Can't open link to camera %s.\n", name);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Init camera

    status = ASIInitCamera(camID);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** WARNING - Can't initialize camera %s.\n", name);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Get Control capacities/ranges

    status = ASIGetNumOfControls(camID, &numOfControlCaps);
    if ((status != ASI_SUCCESS) || (numOfControlCaps <= 0) || (numOfControlCaps > 100)) {
        sprintf(Message, "*** WARNING - Can't get # of controls for camera %s.\n", name);
        mainWindow->StatusPrint(Message);
        return false;
    }
    controlCaps = (ASI_CONTROL_CAPS *) malloc(sizeof(ASI_CONTROL_CAPS)*numOfControlCaps);
    for (int i=0; i<numOfControlCaps; i++) {
        status = ASIGetControlCaps(camID, i, &controlCaps[i]);
        if (status != ASI_SUCCESS) {
            sprintf(Message, "*** WARNING - Can't get control info (%i) for camera %s.\n", i, name);
            mainWindow->StatusPrint(Message);
            return false;
        }
    }

    // Print out some info on camera

    sprintf(Message, "*** Info - Established link to ASI Camera: %s.", ASICameraInfo.Name);
    mainWindow->StatusPrint(Message);

    return true;
}


bool ASICamera::GetCameraInfo(CCD *ccd) {

    char Message[300];

    ASI_ERROR_CODE status = ASIGetCameraProperty(&ccd->asi_info, camID);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get camera info for %s\n", ASICameraInfo.Name);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Get all

    // Get other needed parameters

        // Gain (e-'s/ADC)

    long gain;
    ASI_BOOL Auto;
    status = ASIGetControlValue(camID, ASI_CONTROL_TYPE::ASI_GAIN, &gain, &Auto);
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Can't get ASI camera gain.\n");
        return false;
    }
    ccd->gain = gain;
    ccd->readNoise = 2.0;  // ASI2600MM Pro specs say 1.0-3.3 e-'s

        // Setup frame sizes vs binning

    for (int ibin=0; ibin<3; ibin++) {
        ccd->info.readoutInfo[ibin].gain = gain;
        ccd->info.readoutInfo[ibin].height = ccd->asi_info.MaxHeight/(ibin+1);
        ccd->info.readoutInfo[ibin].width = ccd->asi_info.MaxWidth/(ibin+1);
        ccd->info.readoutInfo[ibin].pixelHeight = ccd->info.readoutInfo[ibin].pixelWidth =
            ccd->asi_info.PixelSize * (ibin+1);
    }

        // Mininum exposure time

    for (int i=0; i<numOfControlCaps; i++) {
        switch(controlCaps[i].ControlType) {
            case ASI_CONTROL_TYPE::ASI_EXPOSURE:
                ccd->MinExposure = double(controlCaps[i].MinValue)/1.0e6;  // Convert from us (microsecs) to secs
                break;
            default:
                break;
        }
    }

    return true;
}


bool ASICamera::GetTemperature(double *ccdTemp, double *airTemp, double *setPointTemp, double *percentTE) {

    long value;
    ASI_BOOL bAuto;
    char Message[300];

    // In case we fail...

    *ccdTemp = *airTemp = *setPointTemp = *percentTE = -999.0;

    // Get ccd temperature

    ASI_ERROR_CODE status = ASIGetControlValue(camID, ASI_TEMPERATURE, &value, &bAuto);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get camera sensor temperature for %s\n", ASICameraInfo.Name);
        mainWindow->StatusPrint(Message);
        return false;
    }
    *ccdTemp  = double(value)/10.0;

    // Get target ccd temperature

    status = ASIGetControlValue(camID, ASI_TARGET_TEMP, &value, &bAuto);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get camera target temperature for %s\n", ASICameraInfo.Name);
        mainWindow->StatusPrint(Message);
        return false;
    }
    *setPointTemp = double(value);

    // Get cooler percent power

    status = ASIGetControlValue(camID, ASI_COOLER_POWER_PERC, &value, &bAuto);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get camera cooler percent power for %s\n", ASICameraInfo.Name);
        mainWindow->StatusPrint(Message);
        return false;
    }
    *percentTE = double(value);

    return true;
}

bool ASICamera::SetTemperature(double temperature) {

    ASI_ERROR_CODE status;
    ASI_BOOL bAuto = ASI_FALSE;
    long tempVal = temperature;
    char Message[300];

    status = ASISetControlValue(camID, ASI_CONTROL_TYPE::ASI_TARGET_TEMP, tempVal, bAuto);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** Warning can't set ASI camera temperature to %lf\n", temperature);
        mainWindow->StatusPrint(Message);
        return false;
    }

    status = ASISetControlValue(camID, ASI_CONTROL_TYPE::ASI_COOLER_ON, 1, ASI_FALSE);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** Warning can't turn on ASI camera cooling to (%lf)\n", temperature);
        mainWindow->StatusPrint(Message);
        return false;
    }

    return true;
}


bool ASICamera::GetExposureStatus(ASI_EXPOSURE_STATUS *expStatus) {

    char Message[300];

    ASI_ERROR_CODE status = ASIGetExpStatus(camID, expStatus);
    if (status != ASI_SUCCESS) {
        sprintf(Message, "*** Warning - Can't get exposure status for ASI camera %s\n", mainWindow->DefinedCameraNames[CAMERA_MODELS_DEFINED::ZWO_ASI2600MM]);
        mainWindow->StatusPrint(Message);
        return false;
    }

    return true;
}


bool ASICamera::StartExposure(StartExposureParams2 *expose, StartReadoutParams *readout) {

    // Setup controls for this exposure

        // ROI

    ASI_ERROR_CODE status = ASISetROIFormat(camID, readout->width, readout->height, readout->readoutMode+1, ASI_IMG_RAW16);
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Can't set ROI for ASI camera.\n");
        return false;
    }

        // Starting position

    status = ASISetStartPos(camID, readout->left, readout->top);
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Can't set starting position for ASI camera.\n");
        return false;
    }

        // exposure time

    long expTimeMicroSec = expose->exposureTime * 1.0e4;  // exposureTime is in 1/100 of a second
    status = ASISetControlValue(camID, ASI_CONTROL_TYPE::ASI_EXPOSURE, expTimeMicroSec, ASI_FALSE);
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Can't set starting position for ASI camera.\n");
        return false;
    }

    // Start exposure

    status = ASIStartExposure(camID, ASI_FALSE);
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Can't start exposure for ASI camera.\n");
        return false;
    }
    return true;
}


bool ASICamera::StopExposure() {

    ASI_ERROR_CODE status = ASIStopExposure(camID);
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Can't stop exposure for ASI camera.\n");
        return false;
    }
    return true;
}

bool ASICamera::GetImage(unsigned short *image_data, long bufSize) {

    unsigned char *bufPtr = (unsigned char *) image_data;
    mainWindow->StatusPrint("*** DEBUG - Starting 'ASIGetDataAfterExp'...\n");
    ASI_ERROR_CODE status = ASIGetDataAfterExp(camID, bufPtr, bufSize);
    mainWindow->StatusPrint("*** DEBUG - 'ASIGetDataAfterExp' returned...\n");
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Can't get image data after exposure for ASI camera.\n");
        return false;
    }

    return true;
}

bool ASICamera::Unlink() {

    ASI_ERROR_CODE status = ASICloseCamera(camID);
    if (status != ASI_SUCCESS) {
        mainWindow->StatusPrint("*** Warning - Got an error closing link to ASI camera.\n");
        return false;
    }

    return true;
}

bool ASICamera::EFWFilter(int function, int *position, int *status) {

    EFW_ERROR_CODE Status;
    char Message[300];
    const char *version;
    unsigned char major=0, minor=0, build=0;

    // If not already initialized, fiind filter wheel and open connection to it

    Status = EFW_SUCCESS;
    if (! efwInitialized) {

        numEFWs = EFWGetNum();   // Get number of attached filter wheels
        if (numEFWs <= 0) {
            mainWindow->StatusPrint("*** Warning - Can't find Zwo EFW filter wheel.\n");
            *status = Status;
            return false;
        }

        PIDs = new int[numEFWs];     // Get PID of each filter wheel
        Status = EFWGetID(numEFWs-1, PIDs);
        if (Status != EFW_SUCCESS) {
            sprintf(Message, "*** Warning - Got error %d getting EFW PIDs.\n", Status);
            mainWindow->StatusPrint(Message);
            *status = Status;
            return false;
        }

        Status = EFWOpen(PIDs[0]); // Open connection to first (only?) filter wheel
        if (Status != EFW_SUCCESS) {
            sprintf(Message, "*** Warning - Got error %d opening connection to filter wheel.\n", Status);
            mainWindow->StatusPrint(Message);
            *status = Status;
            return false;
        }

        version = EFWGetSDKVersion();  // Get SDK version
        if (version == nullptr) {
            sprintf(Message, "*** Warning - Got error getting SDK version for filter wheel.\n");
            mainWindow->StatusPrint(Message);
            return false;
        }
        sprintf(Message, "*** Info - EFW SDK version: %s\n", version);
        mainWindow->StatusPrint(Message);

            // Get firmware version

        Status = EFWGetFirmwareVersion(PIDs[0], &major, &minor, &build);
        if (Status != EFW_SUCCESS) {
            sprintf(Message, "*** Warning - Got error %d while getting filter wheel firmware version.\n", Status);
            mainWindow->StatusPrint(Message);
            *status = Status;
            return false;
        }
        sprintf(Message, "*** Info - EFW firmware version: %d.%d.%d\n", int(major), int(minor), int(build));
        mainWindow->StatusPrint(Message);

            // Get filter wheel properties

        Status = EFWGetProperty(PIDs[0], &efwInfo);
        if (Status != EFW_SUCCESS) {
            sprintf(Message, "*** Warning - Got error %d getting filter wheel properties.\n", Status);
            mainWindow->StatusPrint(Message);
            *status = Status;
            return false;
        }

        efwInitialized = true;
    }

    // Perform requested function

    switch (function) {
        case FW_FUNCTION_MOVE:
            Status = EFWSetPosition(PIDs[0], *position-1);
            if (Status != EFW_SUCCESS) {
                sprintf(Message, "*** Warning - Got error %d setting filter wheel position.\n", Status);
                mainWindow->StatusPrint(Message);
                *status = Status;
                return false;
            }
            usleep(2000000);  // Wait 2 seconds
            break;
        case FW_FUNCTION_QUERY:
            Status = EFWGetPosition(PIDs[0], position);
            if (Status != EFW_SUCCESS) {
                sprintf(Message, "*** Warning - Got error %d getting filter wheel position.\n", Status);
                mainWindow->StatusPrint(Message);
                *status = Status;
                return false;
            }
            break;
        case FW_FUNCTION_CALIBRATE:
            Status = EFWCalibrate(PIDs[0]);
            if (Status != EFW_SUCCESS) {
                sprintf(Message, "*** Warning - Got error %d starting filter wheel calibration.\n", Status);
                mainWindow->StatusPrint(Message);
                *status = Status;
                return false;
            }
            break;
        default:
            sprintf(Message, "*** Warning - Bad filter wheel function: %d.\n", function);
            mainWindow->StatusPrint(Message);
            break;
    }

    return true;
}
