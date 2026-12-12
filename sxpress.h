#ifndef SXPRESS_H
#define SXPRESS_H

#include <QObject>
#include <libusb-1.0/libusb.h>
#include "sbigudrv.h"
#include "types.h"


// Control request fields.

#define USB_REQ_TYPE     0
#define USB_REQ          1
#define USB_REQ_VALUE_L  2
#define USB_REQ_VALUE_H  3
#define USB_REQ_INDEX_L  4
#define USB_REQ_INDEX_H  5
#define USB_REQ_LENGTH_L 6
#define USB_REQ_LENGTH_H 7
#define USB_REQ_DATA     8

#define USB_REQ_DIR(r)   ((r) & (1 << 7))
#define USB_REQ_DATAOUT  0x00
#define USB_REQ_DATAIN   0x80
#define USB_REQ_KIND(r)  ((r) & (3 << 5))
#define USB_REQ_VENDOR   (2 << 5)
#define USB_REQ_STD      0
#define USB_REQ_RECIP(r) ((r)&31)
#define USB_REQ_DEVICE   0x00
#define USB_REQ_IFACE    0x01
#define USB_REQ_ENDPOINT 0x02
#define USB_DATAIN       0x80
#define USB_DATAOUT      0x00

// CCD camera control commands.

#define SXUSB_GET_FIRMWARE_VERSION 255
#define SXUSB_ECHO                 0
#define SXUSB_CLEAR_PIXELS         1
#define SXUSB_READ_PIXELS_DELAYED  2
#define SXUSB_READ_PIXELS          3
#define SXUSB_SET_TIMER            4
#define SXUSB_GET_TIMER            5
#define SXUSB_RESET                6
#define SXUSB_SET_CCD              7
#define SXUSB_GET_CCD              8
#define SXUSB_SET_STAR2K           9
#define SXUSB_WRITE_SERIAL_PORT    10
#define SXUSB_READ_SERIAL_PORT     11
#define SXUSB_SET_SERIAL           12
#define SXUSB_GET_SERIAL           13
#define SXUSB_CAMERA_MODEL         14
#define SXUSB_LOAD_EEPROM          15
#define SXUSB_SET_A2D              16
#define SXUSB_RED_A2D              17
#define SXUSB_READ_PIXELS_GATED    18
#define SXUSB_BUILD_NUMBER         19
#define SXUSB_COOLER_CONTROL       30
#define SXUSB_COOLER               30
#define SXUSB_COOLER_TEMPERATURE   31
#define SXUSB_SHUTTER_CONTROL      32
#define SXUSB_SHUTTER              32
#define SXUSB_READ_I2CPORT         33

#define SX_VID 0x1278

#define SX_USB_VID  0x4444
#define SX_USB_PID  0x4220
#define SX_USB_NAME "SX-USB"

#define BULK_IN  0x0082
#define BULK_OUT 0x0001

#define BULK_COMMAND_TIMEOUT 2000
#define BULK_DATA_TIMEOUT    40000 //Older SXV-M25C takes 14s unbinned

#ifdef __arm__
#define CHUNK_SIZE (4 * 1024 * 1024)
//#warning "ARM mode, 4MB CHUNK_SIZE"
#else
#define CHUNK_SIZE (16*1024*1024)
//#warning "Intel mode, 16MB CHUNK_SIZE"
#endif

#if 1
#define TRACE(c) (c)
#define DEBUG(c) (c)
#else
#define TRACE(c)
#define DEBUG(c)
#endif



//#ifndef USB1_HAS_LIBUSB_ERROR_NAME
//static char *libusb_error_name(int rc)
//{
//    static char buffer[30];
//    sprintf(buffer, "error %d", rc);
//    return buffer;
//}
//#endif


/*
 * CCD color representation.
 *  Packed colors allow individual sizes up to 16 bits.
 *  2X2 matrix bits are represented as:
 *      0 1
 *      2 3
 */
#define SXCCD_COLOR_PACKED_RGB        0x8000
#define SXCCD_COLOR_PACKED_BGR        0x4000
#define SXCCD_COLOR_PACKED_RED_SIZE   0x0F00
#define SXCCD_COLOR_PACKED_GREEN_SIZE 0x00F0
#define SXCCD_COLOR_PACKED_BLUE_SIZE  0x000F
#define SXCCD_COLOR_MATRIX_ALT_EVEN   0x2000
#define SXCCD_COLOR_MATRIX_ALT_ODD    0x1000
#define SXCCD_COLOR_MATRIX_2X2        0x0000
#define SXCCD_COLOR_MATRIX_RED_MASK   0x0F00
#define SXCCD_COLOR_MATRIX_GREEN_MASK 0x00F0
#define SXCCD_COLOR_MATRIX_BLUE_MASK  0x000F
#define SXCCD_COLOR_MONOCHROME        0x0FFF

/*
 * Capabilities (Caps) bit definitions.
 */
#define SXCCD_CAPS_STAR2K   0x01
#define SXCCD_CAPS_COMPRESS 0x02
#define SXCCD_CAPS_EEPROM   0x04
#define SXCCD_CAPS_GUIDER   0x08
#define SXUSB_CAPS_COOLER   0x10
#define SXUSB_CAPS_SHUTTER  0x20

/*
 * CCD command flags bit definitions.
 */
#define CCD_EXP_FLAGS_FIELD_ODD        0x01
#define CCD_EXP_FLAGS_FIELD_EVEN       0x02
#define CCD_EXP_FLAGS_FIELD_BOTH       (CCD_EXP_FLAGS_FIELD_EVEN | CCD_EXP_FLAGS_FIELD_ODD)
#define CCD_EXP_FLAGS_FIELD_MASK       CCD_EXP_FLAGS_FIELD_BOTH
#define CCD_EXP_FLAGS_SPARE2           0x04
#define CCD_EXP_FLAGS_NOWIPE_FRAME     0x08
#define CCD_EXP_FLAGS_SPARE4           0x10
#define CCD_EXP_FLAGS_TDI              0x20
#define CCD_EXP_FLAGS_NOCLEAR_FRAME    0x40
#define CCD_EXP_FLAGS_NOCLEAR_REGISTER 0x80

// Upper bits in byte of CCD_EXP_FLAGS word
#define CCD_EXP_FLAGS_SPARE8         0x01
#define CCD_EXP_FLAGS_SPARE9         0x02
#define CCD_EXP_FLAGS_SPARE10        0x04
#define CCD_EXP_FLAGS_SPARE11        0x08
#define CCD_EXP_FLAGS_SPARE12        0x10
#define CCD_EXP_FLAGS_SHUTTER_MANUAL 0x20
#define CCD_EXP_FLAGS_SHUTTER_OPEN   0x40
#define CCD_EXP_FLAGS_SHUTTER_CLOSE  0x80

/*
 * Serial port queries.
 */
#define SXCCD_SERIAL_PORT_AVAIL_OUTPUT 0
#define SXCCD_SERIAL_PORT_AVAIL_INPUT  1

/*
 * Limits.
 */
#define SXCCD_MAX_CAMS 2

/*
 * libusb types abstraction.
 */

#define DEVICE libusb_device *
#define USBHANDLE libusb_device_handle *

/*
 * Structure to hold camera information.
 */
struct t_sxccd_params
{
    unsigned short hfront_porch;
    unsigned short hback_porch;
    unsigned short width;
    unsigned short vfront_porch;
    unsigned short vback_porch;
    unsigned short height;
    float pix_width;
    float pix_height;
    unsigned short color_matrix;
    char bits_per_pixel;
    char num_serial_ports;
    char extra_caps;
    char vclk_delay;
};

typedef struct {
            int pid;
            const char *name;
            int seq;
        } SX_PIDS;


class SXpress : public QObject
{
    Q_OBJECT
public:
    explicit SXpress(QObject *parent = nullptr);
    ~SXpress();

    bool EstablishLink(char *name);
    bool Unlink();
    bool QueryTemperatureStatus(bool *enabled, double *curTemp, double *airTemp, double *setPointTemp, double *percentTE);
    bool SetTemperature(bool enable, double setPointTemp);
    bool GetTemperature(double *curTemp);
    bool ReadStatus(unsigned long *TimerValue);
    bool GetImage(StartReadoutParams *readout, unsigned short *image_data, unsigned int nPixelsToRead);
    bool GetCCDInfo(SX_CCD_INFO *info);
    bool StartExposure(StartExposureParams2 *expose, StartReadoutParams *readout);
    bool Reset();

private:

    bool Init();
    void sxDebug(bool enable);
    int sxList(DEVICE *sxDevices, const char **names, int maxCount);
    int sxOpen(USBHANDLE *sxHandles);
    bool sxOpen(DEVICE sxDevice, USBHANDLE *sxHandle);
    void sxClose(USBHANDLE *sxHandle);
    unsigned short sxGetCameraModel(USBHANDLE sxHandle);
    unsigned long sxGetFirmwareVersion(USBHANDLE sxHandle);
    unsigned short sxGetBuildNumber(USBHANDLE sxHandle);
    bool sxReset(USBHANDLE sxHandle);
    int sxGetCameraParams(USBHANDLE sxHandle, unsigned short camIndex, struct t_sxccd_params *params);
    bool sxClearPixels(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex);
    bool sxLatchPixels(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex, unsigned short xoffset,
                      unsigned short yoffset, unsigned short width, unsigned short height, unsigned short xbin,
                      unsigned short ybin);
    bool sxExposePixels(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex, unsigned short xoffset,
                       unsigned short yoffset, unsigned short width, unsigned short height, unsigned short xbin,
                       unsigned short ybin, unsigned long msec);
    bool sxExposePixelsGated(USBHANDLE sxHandle, unsigned short flags, unsigned short camIndex, unsigned short xoffset,
                            unsigned short yoffset, unsigned short width, unsigned short height, unsigned short xbin,
                            unsigned short ybin, unsigned long msec);
    bool sxReadPixels(USBHANDLE sxHandle, void *pixels, unsigned long count);
    int sxSetShutter(USBHANDLE sxHandle, unsigned short state);
    int sxSetTimer(USBHANDLE sxHandle, unsigned long msec);
    unsigned long sxGetTimer(USBHANDLE sxHandle, unsigned long *value);
    bool sxSetSTAR2000(USBHANDLE sxHandle, char star2k);
    int sxSetSerialPort(USBHANDLE sxHandle, unsigned short portIndex, unsigned short property, unsigned short value);
    unsigned short sxGetSerialPort(USBHANDLE sxHandle, unsigned short portIndex, unsigned short property);
    bool sxWriteSerialPort(USBHANDLE sxHandle, unsigned short portIndex, unsigned short flush, unsigned short count,
                          char *data);
    bool sxReadSerialPort(USBHANDLE sxHandle, unsigned short portIndex, unsigned short count, char *data);
    bool sxReadEEPROM(USBHANDLE sxHandle, unsigned short address, unsigned short count, char *data);
    bool sxSetCooler(USBHANDLE sxHandle, bool SetStatus, unsigned short SetTemp, unsigned char *RetStatus,
                    unsigned short *RetTemp);
    bool sxIsInterlaced(short model);
    bool sxIsColor(short model);
    bool sxIsICX453(short model);

    double curSetPointTemp;
    bool coolerEnabled;
    bool busy;
    int n;
    DEVICE devices[20];
    const char *names[20];
    USBHANDLE handles[20];
    USBHANDLE sxHandle;
    struct t_sxccd_params params;
    libusb_context *ctx;
    bool debugEnabled;
    SX_PIDS sxPIDs[40];

signals:

};

#endif // SXPRESS_H
