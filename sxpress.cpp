#include "sxpress.h"
#include "mainwindow.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

SXpress::SXpress(QObject *parent) : QObject(parent) {

    curSetPointTemp = -999.0;
    coolerEnabled = false;
    busy = false;
    sxDebug(false);
    ctx = nullptr;
    n = -1;
    sxHandle = nullptr;
    sxPIDs[0] = { 0x105, "SXVF-M5", 0 };
    sxPIDs[1] = { 0x305, "SXVF-M5C", 0 };
    sxPIDs[2] = { 0x107, "SXVF-M7", 0 };
    sxPIDs[3] = { 0x307, "SXVF-M7C", 0 };
    sxPIDs[4] = { 0x308, "SXVF-M8C", 0 };
    sxPIDs[5] = { 0x109, "SXVF-M9", 0 };
    sxPIDs[6] = { 0x325, "SXVR-M25C", 0 };
    sxPIDs[7] = { 0x326, "SXVR-M26C", 0 },
    sxPIDs[8] = { 0x115, "SXVR-H5", 0 };
    sxPIDs[9] = { 0x119, "SXVR-H9", 0 };
    sxPIDs[10] = { 0x319, "SXVR-H9C", 0 };
    sxPIDs[11] = { 0x100, "SXVR-H9", 0 };
    sxPIDs[12] = { 0x300, "SXVR-H9C", 0 };
    sxPIDs[13] = { 0x126, "SXVR-H16", 0 };
    sxPIDs[14] = { 0x128, "SXVR-H18", 0 };
    sxPIDs[15] = { 0x135, "SXVR-H35", 0 };
    sxPIDs[16] = { 0x136, "SXVR-H36", 0 };
    sxPIDs[17] = { 0x137, "SXVR-H360", 0 };
    sxPIDs[18] = { 0x139, "SXVR-H390", 0 };
    sxPIDs[19] = { 0x194, "SXVR-H694", 0 };
    sxPIDs[20] = { 0x394, "SXVR-H694C", 0 };
    sxPIDs[21] = { 0x174, "SXVR-H674", 0 };
    sxPIDs[22] = { 0x374, "SXVR-H674C", 0 };
    sxPIDs[23] = { 0x198, "SX-814", 0 };
    sxPIDs[24] = { 0x398, "SX-814C", 0 };
    sxPIDs[25] = { 0x189, "SX-825", 0 };
    sxPIDs[26] = { 0x389, "SX-825C", 0 };
    sxPIDs[27] = { 0x184, "SX-834", 0 };
    sxPIDs[28] = { 0x384, "SX-834C", 0 };
    sxPIDs[29] = { 0x507, "LodeStar", 0 };
    sxPIDs[30] = { 0x517, "CoStar", 0 };
    sxPIDs[31] = { 0x509, "SuperStar", 0 };
    sxPIDs[32] = { 0x525, "UltraStar", 0 };
    sxPIDs[33] = { 0x601, "SX-56", 0 };
    sxPIDs[34] = { 0x604, "SX-46", 0 };
    sxPIDs[35] = { 0x605, "SX-46C", 0 };
    sxPIDs[36] = { 0x606, "SX-50", 0 };
    sxPIDs[37] = { 0x607, "SX-50C", 0 };
    sxPIDs[38] = { 0x200, "MX Camera", 0 };
    sxPIDs[39] = { 0, nullptr, 0 };
}


SXpress::~SXpress() {


}


bool SXpress::EstablishLink(char *name) {

    int i;
    char Message[200];

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

    // Discover all starlight xpress cameras available

    if (n <= 0) {
        n = sxList(devices, names, 20);
    }
    if (n <= 0) {
        sprintf(Message, "*** WARNING - No sx ccds found... (EstablishLink)");
        mainWindow->StatusPrint(Message);
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    // Connect to ccd given by requested name

    for (i=0; i<n; i++) {
        if (strcmp(name, names[i]) == 0) break;
    }

    // Check if found correct ccd

    if (i >= n) {
        sprintf(Message, "*** WARNING - Requested ccd (%s) not found... (EstablishLink)", name);
        mainWindow->StatusPrint(Message);
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    // Open this ccd

    if (! sxOpen(devices[i], &sxHandle)) {
        sprintf(Message, "*** WARNING - Can't open sx ccd (%s)... (EstablishLink)\n", name);
        mainWindow->StatusPrint(Message);
        sxHandle = nullptr;
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    mainWindow->DontUpdateCCD = false;
    sxDebug(true);
    return true;
}


bool SXpress::Unlink() {

    if (sxHandle != nullptr) {
        sxClose(&sxHandle);
        sxHandle = nullptr;
    }
    return false;
}


bool SXpress::QueryTemperatureStatus(bool *enabled, double *curTemp, double *airTemp, double *setPointTemp, double *percentTE) {

    unsigned char retStatus;
    unsigned short retTemp;
    unsigned short setTemp;
    *enabled = false;
    *curTemp = -999;
    *airTemp = -999;
    *setPointTemp = -999;
    *percentTE = -999;

    // Check if linked to ccd

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't get sx ccd temperature, link to ccd first. (GetTemperature)\n");
        return false;
    }

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

    setTemp = curSetPointTemp*10 + 2730;
    if (! sxSetCooler(sxHandle, coolerEnabled, setTemp, &retStatus, &retTemp)) {
        mainWindow->StatusPrint("*** WARNING - Error getting sx ccd temperature (GetTemperature)\n");
        mainWindow->DontUpdateCCD = false;
        return false;
    }
    *curTemp = (retTemp - 2730)/10.0;
    *enabled = (retStatus != 0);
//    if (*enabled != coolerEnabled) {
//        mainWindow->StatusPrint("*** DEBUG - enabled != coolerEnabled!!!\n");
//    }
//    coolerEnabled = (retStatus != 0);
    *setPointTemp = curSetPointTemp;

    mainWindow->DontUpdateCCD = false;
    return true;
}


bool SXpress::GetTemperature(double *curTemp) {

    unsigned char retStatus;
    unsigned short retTemp;
    unsigned short setTemp;

    *curTemp = -999;

    // Check if linked to ccd

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't get sx ccd temperature, link to ccd first. (GetTemperature)\n");
        return false;
    }

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

    setTemp = curSetPointTemp*10 + 2730;
    if (! sxSetCooler(sxHandle, coolerEnabled, setTemp, &retStatus, &retTemp)) {
        mainWindow->StatusPrint("*** WARNING - Error getting sx ccd temperature (GetTemperature)\n");
        mainWindow->DontUpdateCCD = false;
        return false;
    }
    *curTemp = (retTemp - 2730)/10.0;
//    coolerEnabled = (retStatus != 0);

    mainWindow->DontUpdateCCD = false;
    return true;
}


bool SXpress::SetTemperature(bool enable, double setPointTemp) {

    unsigned char retStatus;
    unsigned short retTemp;
    unsigned short setTemp;

    // If turning on, make sure set point temperature is in valid range

    if (enable) {
        if ((setPointTemp < MIN_SXPRESS_TEMP_SETPOINT) || (setPointTemp > MAX_SXPRESS_TEMP_SETPOINT)) {
            char Message[200];
            sprintf(Message, "*** WARNING - SXPRESS ccd set point temp out of range: %lf (SetTemperature)\n", setPointTemp);
            mainWindow->StatusPrint(Message);
            return false;
        }
    }

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't set sx ccd temperature, link to ccd first. (SetTemperature)\n");
        return false;
    }

    setTemp = setPointTemp*10 + 2730; // Convert to tenths of Kelvin
    if (! sxSetCooler(sxHandle, enable, setTemp, &retStatus, &retTemp)) {
        mainWindow->StatusPrint("*** WARNING - Error getting sx ccd temperature (GetTemperature)\n");
        return false;
    }
    curSetPointTemp = setPointTemp;
    coolerEnabled = enable;

    return true;
}


bool SXpress::ReadStatus(unsigned long *TimerValue) {

    *TimerValue = 0;

    // Check if linked to ccd

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** Warning - Can't get sx ccd timer value, link to ccd first. (ReadStatus)\n");
        return false;
    }

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

    if (! sxGetTimer(sxHandle, TimerValue)) {
        mainWindow->StatusPrint("*** WARNING - Error getting sx ccd timer value. (ReadStatus)\n");
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    mainWindow->DontUpdateCCD = false;
    return true;
}


bool SXpress::GetImage(StartReadoutParams *readout, unsigned short *image_data, unsigned int nPixelsToRead) {

    // Check if linked to ccd

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** Warning - Can't read sx ccd image, link to ccd first. (GetImage)\n");
        return false;
    }

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

    if (! sxReadPixels(sxHandle, image_data, 2*nPixelsToRead)) {
        mainWindow->StatusPrint("*** Warning - Error reading sx ccd image. (GetImage)\n");
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    mainWindow->DontUpdateCCD = false;
    if (readout == nullptr) return true;
    return true;
}


bool SXpress::GetCCDInfo(SX_CCD_INFO *info) {

    // Check if linked to ccd

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** Warning - Can't get sx ccd info, link to ccd first. (GetCCDInfo)\n");
        return false;
    }

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

    if (! sxGetCameraParams(sxHandle, 0, &params)) {
        mainWindow->StatusPrint("*** Warning - Error getting sx ccd info (GetCCDInfo)\n");
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    info->MaxRows = params.height;
    info->MaxColumns = params.width;
    info->PixelXSize = params.pix_width;
    info->PixelYSize = params.pix_height;
    info->BitsPerPixel = params.bits_per_pixel;
    info->Gain = 0.27; // e-'s per ADC
    info->Noise = 3.5; // e-'s RMS read noise
    info->TempScale = 10.0;
    info->TempCal = 2730.0;  // Tc = (TempCal - rawTemp)/TempScale
    info->ImgColumns = params.width - params.hback_porch - params.hfront_porch;
    info->ImgRows = params.height - params.vback_porch - params.vfront_porch;
    info->MaxBinX = info->MaxBinY = 5; // arbitrary
    info->MaxExposeTime = 3600.0; // 1 hour, arbitary
    info->MinExposeTime = 0.001; // 1 ms, arbitary

    mainWindow->DontUpdateCCD = false;
    return true;
}


bool SXpress::StartExposure(StartExposureParams2 *expose, StartReadoutParams *readout) {

    // Check if linked to ccd

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** Warning - Can't start sx ccd exposure, link to ccd first. (StartExposure)\n");
        return false;
    }

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

    unsigned short xBin = readout->readoutMode+1;
    unsigned short yBin = readout->readoutMode+1;
    if (! sxExposePixels(sxHandle, 0, 0, expose->left, expose->top, expose->width, expose->height, xBin, yBin, expose->exposureTime*10)) {
        mainWindow->StatusPrint("*** Warning - Error starting sx ccd exposure. (StartExposure).\n");
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    mainWindow->DontUpdateCCD = false;
    return true;
}


bool SXpress::Reset() {

    // Check if linked to ccd

    if (sxHandle == nullptr) {
        mainWindow->StatusPrint("*** Warning - Can't reset sx ccd, link to ccd first. (Reset)\n");
        return false;
    }

    // Disable ccd status updates

    mainWindow->DontUpdateCCD = true;

//    libusb_reset_device(sxHandle);

    if (! sxReset(sxHandle)) {
        mainWindow->StatusPrint("*** Warning - Error reseting sx ccd. (Reset).\n");
        mainWindow->DontUpdateCCD = false;
        return false;
    }

    mainWindow->DontUpdateCCD = false;
    return true;
}


bool SXpress::Init()  {

    if (ctx == nullptr) {
        int rc = libusb_init(&ctx);
        if (rc < 0) {
            char Message[200];
            sprintf(Message, "*** Warning - Can't init libusb, error: %s (Init)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
    }
    return true;
}


void SXpress::sxDebug(bool enable) {

    debugEnabled = enable;
}


bool SXpress::sxIsInterlaced(short model) {

    bool interlaced = model & 0x40;
    if (model == 0x84)
        return true;
    model &= 0x1F;
    if (model == 0x16 || model == 0x17 || model == 0x18 || model == 0x19)
        return false;
    return interlaced;
}


bool SXpress::sxIsColor(short model) {

    // JM 2019-12-24: This cannot be used to detect color camera as it fails
    // to detect some cameras like M25C
    //return model & 0x80;

    // From checking SX sources, appears anything above 0x50 is color
    return (model > 0x50);
}


bool SXpress::sxIsICX453(short model) {

    return model == 0x59;
}


int SXpress::sxList(DEVICE *sxDevices, const char **names, int maxCount) {

    Init();
    int count = 0;
    libusb_device **usb_devices;
    struct libusb_device_descriptor descriptor;
    ssize_t total = libusb_get_device_list(ctx, &usb_devices);
    if (total < 0) {
        mainWindow->StatusPrint("*** WARNING - Can't get sx ccd device list\n");
        return 0;
    }
    for (int i = 0; sxPIDs[i].pid; i++)
        sxPIDs[i].seq = 0;
    for (int i = 0; i < total && count < maxCount; i++) {
        libusb_device *device = usb_devices[i];
        if (!libusb_get_device_descriptor(device, &descriptor)) {
            if (descriptor.idVendor == SX_VID) {
                int pid = descriptor.idProduct;
                for (int i = 0; sxPIDs[i].pid; i++) {
                    if (pid == sxPIDs[i].pid) {
                        int seq = (++sxPIDs[i].seq);
                        names[count] = (char *)malloc(16);
                        if (seq == 1)
                            strcpy((char *)names[count], sxPIDs[i].name);
                        else
                            sprintf((char *)names[count], "%s #%d", sxPIDs[i].name, seq);
                        sxDevices[count++] = device;
                        libusb_ref_device(device);
                        break;
                    }
                }
            } else if (descriptor.idVendor == SX_USB_VID && descriptor.idProduct == SX_USB_PID) {
                names[count]       = SX_USB_NAME;
                sxDevices[count++] = device;
                libusb_ref_device(device);
            }
        }
    }
    libusb_free_device_list(usb_devices, 1);
    return count;
}


bool SXpress::sxOpen(DEVICE sxDevice, USBHANDLE *sxHandle) {

    char Message[200];

    Init();
    int rc = libusb_open(sxDevice, sxHandle);
    if (rc >= 0) {
        if (libusb_kernel_driver_active(*sxHandle, 0) == 1) {
            rc = libusb_detach_kernel_driver(*sxHandle, 0);
            if (rc < 0) {
                sprintf(Message, "*** WARNING - Error detaching kernel driver: %s (sxOpen)\n", libusb_error_name(rc));
                mainWindow->StatusPrint(Message);
                return false;
            }
        }
        struct libusb_config_descriptor *config;
        rc = libusb_get_config_descriptor(sxDevice, 0, &config);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error getting config: %s (sxOpen)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        int interface = config->interface->altsetting->bInterfaceNumber;
        rc            = libusb_claim_interface(*sxHandle, interface);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error claiming interface: %s (sxOpen)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
    }

    return true;
}


int SXpress::sxOpen(USBHANDLE *sxHandles) {

    Init();
    DEVICE devices[20];
    const char *names[20];
    int count  = sxList(devices, names, 20);
    int result = 0;
    int rc     = 0;
    for (int i = 0; rc >= 0 && i < count; i++) {
        USBHANDLE handle;
        rc = sxOpen(devices[i], &handle);
        if (rc >= 0) {
            sxHandles[result++] = handle;
        }
        if (rc < 0)
            return rc;
    }
    return result;
}


void SXpress::sxClose(USBHANDLE *sxHandle) {

    libusb_close(*sxHandle);
    *sxHandle = nullptr;
}


bool SXpress::sxReset(USBHANDLE sxHandle) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;

    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAOUT;
    setup_data[USB_REQ]          = SXUSB_RESET;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 0;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error reseting sx ccd: %s (sxReset)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    return rc >= 0;
}


unsigned short SXpress::sxGetCameraModel(USBHANDLE sxHandle) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;

    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_CAMERA_MODEL;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 2;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxGetCameraModel)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }

    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 2, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxGetCameraModel)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred == 2) {
            int result = setup_data[0] | (setup_data[1] << 8);
            return result;
        }
    }
    return 0;
}


unsigned long SXpress::sxGetFirmwareVersion(USBHANDLE sxHandle) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_GET_FIRMWARE_VERSION;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 4;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending command sx ccd: %s (sxGetFirmwareVersion)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 4, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxGetFirmwareVersion)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred) {
            unsigned long result = ((unsigned long)setup_data[0] | ((unsigned long)setup_data[1] << 8) |
                                    ((unsigned long)setup_data[2] << 16) | ((unsigned long)setup_data[3] << 24));
            return result;
        }
    }
    return 0;
}


unsigned short SXpress::sxGetBuildNumber(USBHANDLE sxHandle) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE] = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]      = SXUSB_BUILD_NUMBER;
    ;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 2;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxGetBuildNumber)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 2, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxGetBuildNumber)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred == 2) {
            unsigned long result = ((unsigned long)setup_data[0] | ((unsigned long)setup_data[1] << 8));
            return result;
        }
    }
    return 0;
}


int SXpress::sxGetCameraParams(USBHANDLE sxHandle, unsigned short camIndex, struct t_sxccd_params *params) {

    char Message[200];
    unsigned char setup_data[17];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_GET_CCD;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = (char)camIndex;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 17;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxGetCameraParams)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 17, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxGetCameraParams)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred == 17) {
            params->hfront_porch     = setup_data[0];
            params->hback_porch      = setup_data[1];
            params->width            = setup_data[2] | (setup_data[3] << 8);
            params->vfront_porch     = setup_data[4];
            params->vback_porch      = setup_data[5];
            params->height           = setup_data[6] | (setup_data[7] << 8);
            params->pix_width        = (float)((setup_data[8] | (setup_data[9] << 8)) / 256.0);
            params->pix_height       = (float)((setup_data[10] | (setup_data[11] << 8)) / 256.0);
            params->color_matrix     = setup_data[12] | (setup_data[13] << 8);
            params->bits_per_pixel   = setup_data[14];
            params->num_serial_ports = setup_data[15];
            params->extra_caps       = setup_data[16];
        }
    }
    return rc >= 0;
}


int SXpress::sxSetShutter(USBHANDLE sxHandle, unsigned short state) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR;
    setup_data[USB_REQ]          = SXUSB_SHUTTER;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = state ? 128 : 64;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 0;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxSetShutter)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 2, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxSetShutter)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred == 2) {
            return 1;
        }
    }
    return 0;
}


int SXpress::sxSetTimer(USBHANDLE sxHandle, unsigned long msec) {

    char Message[200];
    unsigned char setup_data[12];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAOUT;
    setup_data[USB_REQ]          = SXUSB_SET_TIMER;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 4;
    setup_data[USB_REQ_LENGTH_H] = 0;
    setup_data[USB_REQ_DATA + 0] = (unsigned char)msec;
    setup_data[USB_REQ_DATA + 1] = (unsigned char)(msec >> 8);
    setup_data[USB_REQ_DATA + 2] = (unsigned char)(msec >> 16);
    setup_data[USB_REQ_DATA + 3] = (unsigned char)(msec >> 24);
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 12, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxSetTimer)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    return rc >= 0;
}


unsigned long SXpress::sxGetTimer(USBHANDLE sxHandle, unsigned long *value) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;

    *value = 0;

    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_GET_TIMER;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 4;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxGetTimer)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 4, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxGetTimer)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred == 4) {
            *value = ((unsigned long)setup_data[0] | ((unsigned long)setup_data[1] << 8) |
                                    ((unsigned long)setup_data[2] << 16) | ((unsigned long)setup_data[3] << 24));
            return true;
        }
    }
    return false;
}


bool SXpress::sxSetCooler(USBHANDLE sxHandle, bool setStatus, unsigned short setTemp, unsigned char *retStatus,
                unsigned short *retTemp) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR;
    setup_data[USB_REQ]          = SXUSB_COOLER;
    setup_data[USB_REQ_VALUE_L]  = setTemp & 0xFF;
    setup_data[USB_REQ_VALUE_H]  = (setTemp >> 8) & 0xFF;
    setup_data[USB_REQ_INDEX_L]  = setStatus ? 1 : 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 0;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxSetCooler)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 3, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxSetCooler)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred) {
            *retTemp = (setup_data[1] * 256) + setup_data[0];
            if (setup_data[2]) {
                *retStatus = 1;
            } else {
                *retStatus = 0;
            }
//            DEBUG(log(true, "sxSetCooler: status: %d -> %d\n", setStatus, *retStatus));
//            DEBUG(log(true, "sxSetCooler: temperature: %4.1f -> %4.1f\n", (setTemp - 2730) / 10.0,
//                      (*retTemp - 2730) / 10.0));
            return true;
        }
    }
    return false;
}


bool SXpress::sxClearPixels(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAOUT;
    setup_data[USB_REQ]          = SXUSB_CLEAR_PIXELS;
    setup_data[USB_REQ_VALUE_L]  = (unsigned char)flags;
    setup_data[USB_REQ_VALUE_H]  = flags >> 8;
    setup_data[USB_REQ_INDEX_L]  = (unsigned char)camIndex;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 0;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxClearPixels)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    return rc >= 0;
}


bool SXpress::sxLatchPixels(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex, unsigned short xoffset,
                  unsigned short yoffset, unsigned short width, unsigned short height, unsigned short xbin,
                  unsigned short ybin) {

    char Message[200];
    unsigned char setup_data[18];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAOUT;
    setup_data[USB_REQ]          = SXUSB_READ_PIXELS;
    setup_data[USB_REQ_VALUE_L]  = (unsigned char)flags;
    setup_data[USB_REQ_VALUE_H]  = flags >> 8;
    setup_data[USB_REQ_INDEX_L]  = (unsigned char)camIndex;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 10;
    setup_data[USB_REQ_LENGTH_H] = 0;
    setup_data[USB_REQ_DATA + 0] = xoffset & 0xFF;
    setup_data[USB_REQ_DATA + 1] = xoffset >> 8;
    setup_data[USB_REQ_DATA + 2] = yoffset & 0xFF;
    setup_data[USB_REQ_DATA + 3] = yoffset >> 8;
    setup_data[USB_REQ_DATA + 4] = width & 0xFF;
    setup_data[USB_REQ_DATA + 5] = width >> 8;
    setup_data[USB_REQ_DATA + 6] = height & 0xFF;
    setup_data[USB_REQ_DATA + 7] = height >> 8;
    setup_data[USB_REQ_DATA + 8] = (unsigned char)xbin;
    setup_data[USB_REQ_DATA + 9] = (unsigned char)ybin;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 18, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxLatchPixels)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    return rc >= 0;
}


bool SXpress::sxExposePixels(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex, unsigned short xoffset,
                   unsigned short yoffset, unsigned short width, unsigned short height, unsigned short xbin,
                   unsigned short ybin, unsigned long msec) {

    char Message[200];
    unsigned char setup_data[22];
    int transferred;
    setup_data[USB_REQ_TYPE]      = USB_REQ_VENDOR | USB_REQ_DATAOUT;
    setup_data[USB_REQ]           = SXUSB_READ_PIXELS_DELAYED;
    setup_data[USB_REQ_VALUE_L]   = (unsigned char)flags;
    setup_data[USB_REQ_VALUE_H]   = flags >> 8;
    setup_data[USB_REQ_INDEX_L]   = (unsigned char)camIndex;
    setup_data[USB_REQ_INDEX_H]   = 0;
    setup_data[USB_REQ_LENGTH_L]  = 14;
    setup_data[USB_REQ_LENGTH_H]  = 0;
    setup_data[USB_REQ_DATA + 0]  = xoffset & 0xFF;
    setup_data[USB_REQ_DATA + 1]  = xoffset >> 8;
    setup_data[USB_REQ_DATA + 2]  = yoffset & 0xFF;
    setup_data[USB_REQ_DATA + 3]  = yoffset >> 8;
    setup_data[USB_REQ_DATA + 4]  = width & 0xFF;
    setup_data[USB_REQ_DATA + 5]  = width >> 8;
    setup_data[USB_REQ_DATA + 6]  = height & 0xFF;
    setup_data[USB_REQ_DATA + 7]  = height >> 8;
    setup_data[USB_REQ_DATA + 8]  = (unsigned char)xbin-1;
    setup_data[USB_REQ_DATA + 9]  = (unsigned char)ybin-1;
    setup_data[USB_REQ_DATA + 10] = (unsigned char)msec;
    setup_data[USB_REQ_DATA + 11] = (unsigned char)(msec >> 8);
    setup_data[USB_REQ_DATA + 12] = (unsigned char)(msec >> 16);
    setup_data[USB_REQ_DATA + 13] = (unsigned char)(msec >> 24);
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 22, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxExposePixels)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }

    return rc >= 0;
}


bool SXpress::sxExposePixelsGated(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex, unsigned short xoffset,
                        unsigned short yoffset, unsigned short width, unsigned short height, unsigned short xbin,
                        unsigned short ybin, unsigned long msec) {

    char Message[200];
    unsigned char setup_data[22];
    int transferred;
    setup_data[USB_REQ_TYPE]      = USB_REQ_VENDOR | USB_REQ_DATAOUT;
    setup_data[USB_REQ]           = SXUSB_READ_PIXELS_GATED;
    setup_data[USB_REQ_VALUE_L]   = (unsigned char)flags;
    setup_data[USB_REQ_VALUE_H]   = flags >> 8;
    setup_data[USB_REQ_INDEX_L]   = (unsigned char)camIndex;
    setup_data[USB_REQ_INDEX_H]   = 0;
    setup_data[USB_REQ_LENGTH_L]  = 14;
    setup_data[USB_REQ_LENGTH_H]  = 0;
    setup_data[USB_REQ_DATA + 0]  = xoffset & 0xFF;
    setup_data[USB_REQ_DATA + 1]  = xoffset >> 8;
    setup_data[USB_REQ_DATA + 2]  = yoffset & 0xFF;
    setup_data[USB_REQ_DATA + 3]  = yoffset >> 8;
    setup_data[USB_REQ_DATA + 4]  = width & 0xFF;
    setup_data[USB_REQ_DATA + 5]  = width >> 8;
    setup_data[USB_REQ_DATA + 6]  = height & 0xFF;
    setup_data[USB_REQ_DATA + 7]  = height >> 8;
    setup_data[USB_REQ_DATA + 8]  = (unsigned char)xbin;
    setup_data[USB_REQ_DATA + 9]  = (unsigned char)ybin;
    setup_data[USB_REQ_DATA + 10] = (unsigned char)msec;
    setup_data[USB_REQ_DATA + 11] = (unsigned char)(msec >> 8);
    setup_data[USB_REQ_DATA + 12] = (unsigned char)(msec >> 16);
    setup_data[USB_REQ_DATA + 13] = (unsigned char)(msec >> 24);
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 22, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxExposePixelsGated)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    return rc >= 0;
}


bool SXpress::sxReadPixels(USBHANDLE sxHandle, void *pixels, unsigned long count) {

    char Message[200];
    int transferred;
    unsigned long read = 0;
    int rc             = 0;
    while (read < count && rc >= 0) {
        int size = count - read;
        if (size > CHUNK_SIZE)
            size = CHUNK_SIZE;
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, (unsigned char *)pixels + read, size, &transferred,
                                  BULK_DATA_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxReadPixels)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred >= 0) {
            read += transferred;
        }
    }
    return rc >= 0;
}


bool SXpress::sxSetSTAR2000(USBHANDLE sxHandle, char star2k) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAOUT;
    setup_data[USB_REQ]          = SXUSB_SET_STAR2K;
    setup_data[USB_REQ_VALUE_L]  = star2k;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 0;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sendinging sx ccd command: %s (sxReset)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    return rc >= 0;
}


unsigned short SXpress::sxGetSerialPort(USBHANDLE sxHandle, unsigned short portIndex, unsigned short property) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_GET_SERIAL;
    setup_data[USB_REQ_VALUE_L]  = (unsigned char)property;
    setup_data[USB_REQ_VALUE_H]  = property >> 8;
    setup_data[USB_REQ_INDEX_L]  = (unsigned char)portIndex;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = 2;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd: %s (sxGetSerialPort)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, setup_data, 2, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxGetSerialPort)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
        if (transferred) {
            int result = setup_data[0] | (setup_data[1] << 8);
            return result;
        }
    }
    return 0;
}


bool SXpress::sxWriteSerialPort(USBHANDLE sxHandle, unsigned short portIndex, unsigned short flush, unsigned short count, char *data) {

    char Message[200];
    unsigned char setup_data[72];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_WRITE_SERIAL_PORT;
    setup_data[USB_REQ_VALUE_L]  = (unsigned char)flush;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = (unsigned char)portIndex;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = (unsigned char)count;
    setup_data[USB_REQ_LENGTH_H] = 0;
    memcpy(setup_data + USB_REQ_DATA, data, count);
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, USB_REQ_DATA + count, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxWriteSerialPort)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    return rc >= 0;
}


bool SXpress::sxReadSerialPort(USBHANDLE sxHandle, unsigned short portIndex, unsigned short count, char *data) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_READ_SERIAL_PORT;
    setup_data[USB_REQ_VALUE_L]  = 0;
    setup_data[USB_REQ_VALUE_H]  = 0;
    setup_data[USB_REQ_INDEX_L]  = (unsigned char)portIndex;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = (unsigned char)count;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxReadSerialPort)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, (unsigned char *)data, count, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxReadSerialPort)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
    }
    return rc >= 0;
}


bool SXpress::sxReadEEPROM(USBHANDLE sxHandle, unsigned short address, unsigned short count, char *data) {

    char Message[200];
    unsigned char setup_data[8];
    int transferred;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ_TYPE]     = USB_REQ_VENDOR | USB_REQ_DATAIN;
    setup_data[USB_REQ]          = SXUSB_LOAD_EEPROM;
    setup_data[USB_REQ_VALUE_L]  = (unsigned char)address;
    setup_data[USB_REQ_VALUE_H]  = address >> 8;
    setup_data[USB_REQ_INDEX_L]  = 0;
    setup_data[USB_REQ_INDEX_H]  = 0;
    setup_data[USB_REQ_LENGTH_L] = (unsigned char)count;
    setup_data[USB_REQ_LENGTH_H] = 0;
    int rc = libusb_bulk_transfer(sxHandle, BULK_OUT, setup_data, 8, &transferred, BULK_COMMAND_TIMEOUT);
    if (rc < 0) {
        sprintf(Message, "*** WARNING - Error sending sx ccd command: %s (sxReadEEPROM)\n", libusb_error_name(rc));
        mainWindow->StatusPrint(Message);
        return false;
    }
    if (transferred == 8) {
        rc = libusb_bulk_transfer(sxHandle, BULK_IN, (unsigned char *)data, count, &transferred, BULK_COMMAND_TIMEOUT);
        if (rc < 0) {
            sprintf(Message, "*** WARNING - Error reading sx ccd data: %s (sxReadEEPROM)\n", libusb_error_name(rc));
            mainWindow->StatusPrint(Message);
            return false;
        }
    }
    return rc >= 0;
}
