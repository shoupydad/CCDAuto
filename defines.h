#ifndef DEFINES_H
#define DEFINES_H

#ifndef PI
    #define PI  3.14159265358
#endif

#ifndef PI2
    #define PI2 6.28318530718
#endif

// Photometry transforms constants

#define MAXNUMSTARS 200
#define MAXNUMDIFFSTARS 100
#define PEAK_AT_SATURATION 60000

#define CURRENT_PHOTOMETRY_FORMAT 2
#define OLDEST_PHOTOMETRY_FORMAT 1
#define STARID_LENGTH 21

#define MAXNUMPHOTMAGS 200
#define MAXNUMMAGS 20
#define MAXNUMBIASES 20
#define MAXNUMDARKS 20
#define MAXNUMFLATS 20
#define MAXNUMSPECCALS 20
#define MAXFRAMESIZE 2504*3326
#define MAXNUMREFSTARS 5000
#define MAXNUMPHOTVALUES 5000
#define MAXNUMPHOTFILTERS 4
#define ESATTO_FOCUSER_MAX_STEP 1000000  // 0.01 micron/step
#define EAF_FOCUSER_MAX_STEP 16000
#define EAF_FOCUSER_BACKLASH 38  // in steps, same both directions
#define NOANSWER 0
#define YESNO 1
#define CANCEL 2
#define YES 3
#define NO 4
#define OKAY 5
#define IMAGE_HIST_BIN_SIZE 50.0
#define RA_COMPARE_DIFF 0.00001
#define DEC_COMPARE_DIFF 0.0001
#define MAX_NUM_FIT_PARMS 20
#define FIT_FUNCTION_GAUSSIAN2D 2
#define FIT_FUNCTION_GAUSSIAN1D 1
#define B_FILTER_INDEX 0
#define V_FILTER_INDEX 1
#define R_FILTER_INDEX 2
#define I_FILTER_INDEX 3
#define TIME_AXIS_UT 2
#define TIME_AXIS_HJD 1
#define TIME_AXIS_PHASE 0

#define CCDAUTO_PHOTOMETRY_FORMAT 0
#define AAVSO_PHOTOMETRY_FORMAT 1

#define TRANSFORM_AIRMASS_COEFF_HEADER "Air Mass Coefficients:\n"
#define TRANSFORM_COEFF_HEADER "Transform Coefficients:\n"

// Spectra constants

#define MAX_NUM_ID_LINES 50
#define MAX_NUM_REF_LINES 500
#define MAX_NUM_AP_POINTS 10000
#define MAX_NUM_SPECTRA_FIT_POINTS 10000
#define MAX_NUM_ECHELLE_APERATURES 30
#define DISPERSION_ALONG_ROW 1
#define DISPERSION_ALONG_COL 2
#define GRATING_GROOVE_SPACING 126600  // In Angstoms (A)
#define GRATING_BLAZE_ANGLE_RAD 1.0996
#define MAX_NUM_DISPERSION_PARMS 10
#define IDLINE_FIND_WINDOW_PIXEL 20
#define IDLINE_FIND_WINDOW_LAMBDA 2.0

// Focus constants

#define MAX_FOCUS_POSITION_NAME_LENGTH 80
#define MAX_NUM_FOCUS_POSITIONS 16

    // Auto focus constants

#define MIN_FOCUS_POSITION 0
#define MAX_FOCUS_POSITION 1000
#define MIN_STAR_PEAK_VALUE 500
#define MAX_STAR_PEAK_VALUE 60000
#define MAX_FOCUS_STEP_SIZE 100
#define AFCAL_MAX_FRAMES_PER_POINT 10
#define AFCAL_MAX_STARS_PER_FRAME 10
#define AFCAL_MAX_POINTS 100
#define AF_MAX_FRAMES_PER_POINT 10
#define AF_MAX_STARS_PER_FRAME 10
#define AF_MAX_POINTS 100

// Option #'s for bias/darks/flats

//#define BIAS_AUTO      0  // Use old if matches, else get new
//#define BIAS_FORCE_NEW 1  // for new bias frame
//#define BIAS_FROM_FILE 2  // read bias frame from file
//#define BIAS_DONT_USE  3  // don't calibrate using bias frame

//#define DARK_AUTO      0  // Use old if matches, else get new
//#define DARK_FORCE_NEW 1  // for new dark frame
//#define DARK_FROM_FILE 2  // read dark frame from file
//#define DARK_DONT_USE  3  // don't calibrate using dark frame

//#define FLAT_REUSE     1  // reuse current flat frame
//#define FLAT_FROM_FILE 2  // read flat frame from file
//#define FLAT_DONT_USE  0  // don't calibrate using flat frame

#define CAL_OPTION_AUTOMATIC 0  // Use old if matches, else get new
#define CAL_OPTION_FORCE     1  // Force new cal frame
#define CAL_OPTION_FROMFILE  2  // Use cal frame from file
#define CAL_OPTION_DONTDO    3  // Don't use cal frame
#define CAL_OPTION_REUSE	 4
#define CAL_FLAT_OPTION_DONTDO   0
#define CAL_FLAT_OPTION_REUSE	 1
#define CAL_FLAT_OPTION_FROMFILE 2
//#define BIAS_FRAME_EXPOSURE_TIME 0.03  // Seconds
#define BIAS_INDEX 0
#define DARK_INDEX 1
#define LIGHT_INDEX 2

// Define calibration frame "object names"

#define DARK_FRAME_OBJECT_NAME "CAL - Dark"
#define BIAS_FRAME_OBJECT_NAME "CAL - Bias"
#define FLAT_FRAME_OBJECT_NAME "CAL - Flat"
#define CALCONT_FRAME_OBJECT_NAME "CAL - Cont"
#define CALBL_FRAME_OBJECT_NAME "CAL - BL"

// whichCCD numbers

#define WHICH_CCD_IMAGING  1
#define WHICH_CCD_SPECTRO  2
#define WHICH_CCD_TRACKING 3

#define MAX_OBJECT_NAME_CHARS 21
#define MAX_STARID_CHARS MAX_OBJECT_NAME_CHARS+11
#define MAX_DIR_CHARS 100  // Max # of chars in buffers for directory (path) names
#define MAX_FILENAME_CHARS MAX_DIR_CHARS + MAX_OBJECT_NAME_CHARS + 15

#define OBJECTSTRINGLENGTH 11

#define BASE_PATH "/home/Observatory/"

#define MAX_NUM_SCOPES 5
#define OBJECTLISTFILE "Objects.lst"  /* Text file of list of objects */
#define LONGITUDE 83.650556 /* longitude of The Shoup Observatory */
#define LATITUDE  39.960833 /* latitude of The Shoup Observatory */
#define Elevation 356 /* elevation of The Shoup Observatory in meters */
#define IRAF_OBSERVATORY_NAME "shoup"
#define DEFAULT_IMAGE_DIRECTORY	BASE_PATH "ImageData"
#define DEFAULT_LINE_LIST_DIRECTORY BASE_PATH "CCDAuto"
#define OBJECT_LIST_FILE_NAME BASE_PATH "CCDAuto/ObjectList.lst"
#define MOUNT_POSITION_LOG_FILE_NAME_THESKYX BASE_PATH "CCDAuto/Telescope Position.txt"
#define USNOB_CATALOG_PATH BASE_PATH "Catalogs/USNO-B1.0/"
#define DEFAULT_PHOTOMETRY_LOG_DIRECTORY BASE_PATH "ImageData"
#define DEFAULT_PHOTOMETRY_STANDARDS_DIRECTORY BASE_PATH "CCDAuto/PhotometricStandards"
#define DEFAULT_AUTOFOCUS_SETTINGS_FILENAME BASE_PATH "CCDAuto/AutoFocusSettings.txt"
#define INSTRUMENTSELECTOR_SETTINGS_FILENAME BASE_PATH "CCDAuto/InstrumentSelectorSettings.txt"
#define ACOUTLET_SETTINGS_FILENAME BASE_PATH "CCDAuto/ACOutletSettings.txt"
#define FOCUSER_SETTINGS_FILENAME BASE_PATH "CCDAuto/FocuserSettings.txt"
#define STANDARD_FIELDS_FILENAME BASE_PATH "CCDAuto/StandardFields.csv"

    // Script file names to interface to TheSkyX

#define TSXSCRIPT_GET_MOUNT_RADEC BASE_PATH "CCDAuto/TSXScripts/MountGetRaDec.js"
#define TSXSCRIPT_BUMP_MOUNT BASE_PATH "CCDAuto/TSXScripts/MountBump.js"
#define TSXSCRIPT_SLEWTO_MOUNT BASE_PATH "CCDAuto/TSXScripts/MountGoto.js"
#define TSXSCRIPT_FINDHOME_MOUNT BASE_PATH "CCDAuto/TSXScripts/MountFindHome.js"
#define TSXSCRIPT_PARK_MOUNT BASE_PATH "CCDAuto/TSXScripts/MountPark.js"
#define TSXSCRIPT_UNPARK_MOUNT BASE_PATH "CCDAuto/TSXScripts/MountUnpark.js"
#define TSXSCRIPT_IS_MOUNT_SLEWING BASE_PATH "CCDAuto/TSXScripts/MountIsSlewing.js"

#define MOUNT_DIRECT_CONNECT false

    // Macros

#define XYtoPixel(f,x,y) y*f->w+x
#define MouseXYtoFrameXY(mx,my,f,fx,fy) fx = mx; fy = f->h - my;
#define FrameXYtoMouseXY(f,fx,fy,mx,my) mx = fx; my = f->h - fy;

    // Astrometry constants

#define MAX_MAG_REF_STARS 16.0
#define ORIENTATION_UP    1
#define ORIENTATION_RIGHT 2
#define ORIENTATION_DOWN  3
#define ORIENTATION_LEFT  4
#define ASTROMETRY_TEMP_DIR "/home/Observatory/ImageData/AstrometryTemp"


    // AAVSO photometry format constants

#define AAVSOTYPE "Extended"
#define AAVSOOBSCOD "SUY"
#define AAVSOSOFTWARE "CCDAuto 2.0"
#define AAVSODELIM ","
#define AAVSODATE "HJD"
#define AAVSOOBSTYPE "CCD"

#define RED 0
#define GREEN 1
#define BLUE 2
#define NUMFILTERS 7
#define BFILTERNUM 0
#define VFILTERNUM 1
#define RFILTERNUM 2
#define IFILTERNUM 3
#define HFILTERNUM 4
#define GFILTERNUM 5
#define CFILTERNUM 6
#define FW_FUNCTION_MOVE 0   // Function # to move filter wheel to a new position
#define FW_FUNCTION_QUERY 1  // Function # to get current position of filter wheel
#define FW_FUNCTION_CALIBRATE 2
#define FW_MAX_POSITION_NUM

// Camera definitions

#define CANONCCD "Canon 350D"
#define STARSHOOTPRO "Orion StarShoot Pro V2.0"
#define STARSHOOTPRO_PORT "usb"
#define STARSHOOTAUTOGUIDER "Orion StarShoot Autoguider"
#define STARSHOOTAUTOGUIDER_PORT "usb"
#define SBIG_STF_8300_NAME "SBIG STF-8300"
#define SBIG_STF_8300_CCD_PORT "usb"
#define STARLIGHTXPRESS_SX694_NAME "SXVR-H694"
#define STARLIGHTXPRESSCCD_SX694_PORT "usb"
#define ZWO_ASI2600MM_NAME "ZWO ASI2600MM Pro"
#define ZWO_ASI2600MM_PORT "usb"
#define ZWO_ASI220MM_MINI_NAME "ZWO ASI220MM-Mini"
#define ZWO_ASI220MM_MINI_PORT "usb"

#define MAXCOOLPOWER 255.0
#define DEFAULTU8300BIAS 1400     // ADC
#define DEFAULTU8300DARKNOISE 0.002 // e-'s per sec per pixel @ -10 C
#define DEFAULTU8300READNOISE 9.3 // e-'s RMS
#define DEFAULTU8300GAIN 0.37 // e-'s per ADC
#define TIMEZONE 8
#define OBSERVER "A. Shoup"
#define EPOCH 2000
#define OBJECTLISTFILE "Objects.lst"
#define OBSERVATORY_NAME "UCIROB"
#define MAXNUMOBJECTS 1000
#define MAXTEMPDIFF 1.0
#define ON true
#define OFF false
#define MIN_SXPRESS_TEMP_SETPOINT -40.0
#define MAX_SXPRESS_TEMP_SETPOINT 30.0
#define DEFAULT_SXPRESS_H694_NROWS 2200
#define DEFAULT_SXPRESS_H694_NCOLS 2750

#define SBIG_MAKE 0
#define APOGEE47P_MAKE 1
#define APOGEEU8300_MAKE 2
#define SXPRESS_MAKE 3
#define MEADE_MAKE 4
#define CANON_MAKE 5
#define SSPRO_MAKE 6
#define SSAG_MAKE 7

#define DEFAULTGUIDINGXPIXELSCALE 0.467
#define DEFAULTGUIDINGYPIXELSCALE 0.467
#define DEFAULTGUIDINGINTERVAL 20.0
#define DEFAULTGUIDINGEXPTIME 5.0
#define DEFAULTSLITX0 1
#define DEFAULTSLITY0 200
#define DEFAULTSLITX1 639
#define DEFAULTSLITY1 199

// Orion StarShoot Pro defines

#define ASCOM_CAM_STATE_IDLE 0
#define ASCOM_CAM_STATE_WAITING 1
#define ASCOM_CAM_STATE_EXPOSING 2
#define ASCOM_CAM_STATE_READING 3
#define ASCOM_CAM_STATE_DOWNLOAD 4
#define ASCOM_CAM_STATE_ERROR 5

//#define PI 3.141592654
#define HALFPI 1.570796327
#define DEG2RAD 0.0174533
#define RAD2DEG 57.29578

    // Display window constants

#define CURRENTIMAGEWINDOW 0
#define GUIDEIMAGEWINDOW 1
#define ASTROMETRYWINDOWIMAGE 2
#define ASTROMETRYWINDOWCHART 3
#define SPECTRAIMAGEWINDOW 4
#define CURRENTFOCUSIMAGEWINDOW 5

// SBIG ccd parameters

#define SBIG_GAIN 0.37 // e's/adu
#define SBIG_READNOISE 9.3 // e's
#define SBIG_MIN_EXPOSE 0.09 // seconds
#define SBIG_MAX_EXPOSE 3600 // seconds
#define SBIG_MIN_BINNING 1   // Obviously
#define SBIG_MAX_BINNING 15

    // Constants

#define RELEASE_VERSION 3.00

//#define NOANSWER 0
//#define CANCEL 2
//#define YES 3
//#define NO 4
//#define OKAY 5
#define SITE_LATITUDE 40.73498
#define SITE_LONGITUDE -84.02741
#define SCOPEDOMEOFFSET 3.0  // feet to north
#define DOMERADIUS 7.5 // feet
#define DEG2RAD 0.0174533
#define SLEWRATE_BUMP 0.188e-6 // slew rate for bumping scope in arcmin/microsec
#define MAX_FOCUS_POSITION_NAME_LENGTH 80
#define MAX_NUM_FOCUS_POSITIONS 16
#define ARCMIN_TO_HOURS 0.001111111 // Multiply arcmins by this to get to hours

    // Indi definitions

// CCD driver names

#define INDI_CCD_SIMULATOR "CCD Simulator"
#define INDI_SBIG_CCD_NAME "SBIG CCD"
#define INDI_IMAGING_CCD_NAME INDI_SBIG_CCD_NAME
#define INDI_SPECTRO_CCD_NAME INDI_CCD_SIMULATOR
#define INDI_TRACKING_CCD_NAME INDI_CCD_SIMULATOR

#define INDI_CCD_SIMULATOR_NAME "Simple CCD"
#define INDI_MOUNT_SIMULATOR_NAME "Telescope Simulator"
#define INDI_FOCUSER_SIMULATOR_NAME "Focuser Simulator"
#define INDI_DOME_SIMULATOR_NAME "Dome Simulator"
#define INDI_FILTER_SIMULATOR_NAME "Filter Simulator"

#define INDI_DDW_DOME_NAME "DDW Dome"
//#define INDI_ESATTO_FOCUSER_NAME "Sesto Senso"
#define INDI_ESATTO_FOCUSER_NAME "Esatto"
#define INDI_EAF_FOCUSER_NAME "ASI EAF"
#define INDI_PARAMOUNT_MOUNT_NAME "Paramount"

#define INDI_CCD_NAME INDI_CCD_SIMULATOR_NAME
#define INDI_MOUNT_NAME INDI_PARAMOUNT_MOUNT_NAME
//#define INDI_FOCUSER_NAME INDI_ESATTO_FOCUSER_NAME
#define INDI_FOCUSER_NAME INDI_EAF_FOCUSER_NAME
#define INDI_DOME_NAME INDI_DDW_DOME_NAME
#define INDI_FILTER_NAME INDI_FILTER_SIMULATOR_NAME

    // Instrument controller constants

#define INSTRUMENT_CONTROLLER_PORT_NAME "ttyACM0"
#define INSTRUMENT_CONTROLLER_READ_TIMEOUT 10.0 // in Seconds
#define INSTRUMENT_CONTROLLER_SUCCESS "$SUCCESS#"
#define INSTRUMENT_CONTROLLER_FAIL "$FAILED#"
#define INSTRUMENT_CONTROLLER_OPEN_COVERS "$MC_OPN#"
#define INSTRUMENT_CONTROLLER_CLOSE_COVERS "$MC_CLS#"
#define INSTRUMENT_CONTROLLER_GET_STATUS_COVERS "$MC_GET#"
#define INSTRUMENT_CONTROLLER_COVERS_STATUS_OPEN "$MC_OPN#"
#define INSTRUMENT_CONTROLLER_COVERS_STATUS_CLOSED "$MC_CLS#"
#define INSTRUMENT_CONTROLLER_COVERS_STATUS_UND "$MC_UND#"
#define INSTRUMENT_CONTROLLER_HOME_IS "$IS_HOM#"
#define INSTRUMENT_CONTROLLER_GET_IS_POSITION "$IS_GET#"
#define INSTRUMENT_CONTROLLER_STEP_IS "$IS_STE"
#define INSTRUMENT_CONTROLLER_MOV_IS  "$IS_MOV"
//#define INSTRUMENT_CONTROLLER_SPECTRO_LAMP_ON "$SC_LON#"
//#define INSTRUMENT_CONTROLLER_SPECTRO_LAMP_OFF "$SC_LOF#"
//#define INSTRUMENT_CONTROLLER_SPECTRO_MOVE_MIC "$SC_MOV"
//#define INSTRUMENT_CONTROLLER_SPECTRO_GET_WAVE "$SC_GET#"
#define INSTRUMENT_CONTROLLER_SPECTRO_LAMP_ON "$ES_CAL#"
#define INSTRUMENT_CONTROLLER_SPECTRO_LAMP_OFF "$ES_OBJ#"
#define INSTRUMENT_CONTROLLER_SPECTRO_MOVE_MIC "$SC_MOV"
#define INSTRUMENT_CONTROLLER_SPECTRO_GET_WAVE "$SC_GET#"
#define INSTRUMENT_CONTROLLER_AC_ON "$AC_ON"
#define INSTRUMENT_CONTROLLER_AC_OFF "$AC_OFF"
#define INSTRUMENT_CONTROLLER_AC_GET "$AC_GET#"
#define INSTRUMENT_CONTROLLER_FW_GET "$FW_GET#"
#define INSTRUMENT_CONTROLLER_FW_INIT "$FW_INI#"
#define INSTRUMENT_CONTROLLER_FW_MOV "$FW_MOV"
#define TC_MC_WAITTIME_MS 8000 // time to wait for mirror covers to finish opening/closing
#define TC_IS_WAITTIME_MS 8000 // time to wait for instrument selector move to finish
#define TC_GET_WAITTIME_MS 0 // time to wait for getting instrument selector position
#define TC_DEFAULT_WAITTIME_MS 0 // time to wait for mirror covers to finish opening/closing
#define TC_SP_LAMP_WAITTIME_MS 5000 // time to wait for spectrograph lamp to turn on/off & source to move
#define TC_SP_WAVELENGTH_WAITTIME_MS 20000 // time to wait for spectrograph to change wavelength
#define TC_AC_WAITTIME_MS 3000

    // AC outlet constants

#define NUM_AC_OUTLETS 6
#define MAX_LENGTH_AC_OUTLET_NAME 80

    // RoboFocus definitions

#define ROBOFOCUSER_SERIAL_PORT_NAME "ttyUSB1"

    // Instrument selector port assignments

#define NUM_IS_PORTS 4
#define MAX_LENGTH_IS_PORT_NAME 80
#define HOMEPORT 0    // Position of home sensor
#define EYEPORT 4    // Instrument selector eyepiece port 1
#define COLORCCDPORT 2   // Color ccd port
#define CCDPORT  1    // ccd port
#define SPECTROPORT 3 // spectrograph port
#define PARKINGPORT 5 // Place to set selector on powerdown for fastest init

    // Filter wheel definitions

#define FW_B_POSITION 1
#define FW_V_POSITION 2
#define FW_R_POSITION 3
#define FW_I_POSITION 4
#define FW_G_POSITION 5  // Grating
#define FW_H_POSITION 6  // H-alpha
#define FW_C_POSITION 7  // Clear/empty
#define FW_MIN_POSITION 1
#define FW_MAX_POSITION 7

    // Slewing constants

#define GUIDINGRATE 2.0   // autoguiding rate in "/s
#define NORTH 1
#define SOUTH 2
#define EAST  3
#define WEST  4
#define ON    true
#define OFF   false
#define MAXSLEWSTEPSIZE 60.0 // in degrees

    // Mount Functions

#define MOUNT_INIT_LINK		0
#define MOUNT_CLOSE_LINK	1
#define MOUNT_INIT_MOUNT	2
#define MOUNT_PARK			3
#define MOUNT_UNPARK		4
#define MOUNT_MOVE			5
#define MOUNT_BUMP			6
#define MOUNT_GET_POSITION	7
#define MOUNT_POWERON		8
#define MOUNT_POWEROFF		9
#define MOUNT_CLEAR_BUSY   10
#define MOUNT_FOCUS		   11
#define MOUNT_JOG_NORTH    12
#define MOUNT_JOG_SOUTH    13
#define MOUNT_JOG_EAST     14
#define MOUNT_JOG_WEST     15
#define MOUNT_SET_TIMEDATE 16
#define MOUNT_GET_DATE     17
#define MOUNT_BAD_RA       -9999.0
#define MOUNT_BAD_DEC      -9999.0

// Digital Dome Works constants

#define DDW_CONTROLLER_PORT_NAME "ttyUSB0"
#define DDW_INIT					0
#define DDW_CLOSE					1
#define DDW_OPEN_SHUTTER			2
#define DDW_CLOSE_SHUTTER			3
#define DDW_ROTATE_DOME				5
#define DDW_HOME_DOME				6
#define DDW_GET_DOME_POSITION		7
#define DDW_TRAIN_DOME				8
#define DDW_STOP					9
#define DDW_SET_USER_PINS		   10
#define DDW_GET_DOME_STATUS		   11
#define DDW_DSR_INDET 0
#define DDW_DSR_CLOSED 1
#define DDW_DSR_OPEN 2
#define DDW_DOME_HOME 0
#define DDW_MAX_NUM_LINES       20
#define DDW_MAX_NUM_CHARS       160
#define DDW_DEFAULT_SHUTTER_TIME 120.0 // Shutter open/close time in seconds


#endif // DEFINES_H
