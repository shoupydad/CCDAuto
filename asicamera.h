#ifndef ASICAMERA_H
#define ASICAMERA_H

#include "types.h"
#include "EFW_filter.h"
#include "doroutines.h"

class ASICamera
{
public:
    ASICamera();

    bool EstablishLink(CAMERA_MODELS_DEFINED model);
    bool Unlink();
    bool GetCameraInfo(CCD *ccd);
    bool GetTemperature(double *ccdTemp, double *airTemp, double *setPointTemp, double *percentTE);
    bool SetTemperature(double temperature);
    bool GetExposureStatus(ASI_EXPOSURE_STATUS *expStatus);
    bool StartExposure(StartExposureParams2 *expose, StartReadoutParams *readout);
    bool StopExposure();
    bool GetImage(unsigned short *image_data, long bufSize);
    bool EFWFilter(int function, int *position, int *status);

private:

    // Camera stuff

    bool Inited;
    ASI_CAMERA_INFO ASICameraInfo;
    int camID;
    int numOfControlCaps;
    ASI_CONTROL_CAPS *controlCaps;
    int exposureIndex;

    // Filter wheel stuff

    EFW_INFO efwInfo;
    bool efwInitialized;
    int *PIDs;
    int numEFWs;
    int currentPos;
};

#endif // ASICAMERA_H
