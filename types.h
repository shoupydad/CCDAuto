#ifndef TYPES_H
#define TYPES_H

#include <time.h>
#include <stdio.h>

#include "defines.h"
#include <libsbig/sbigudrv.h>
#include "wcslib/wcs.h"
#include "ASICamera2.h"

// Error Codes

#define SUCCESS 0  // No error


// Photometry structures/types

enum CALC_AM_COEFF_METHOD {
    USE_STANDARD_STARS,
    USE_ANY_STARS
};

enum PHOTOMETRY_RECORD_TYPE {
    CCDAUTO,
    AAVSO_EXTENDED,
    SCREEN
};

typedef struct _STANDARDSTAR {
    char AUID[MAX_STARID_CHARS];
    int label;
    double ra;
    double dec;
    double mags[MAXNUMPHOTFILTERS];
    double magErrs[MAXNUMPHOTFILTERS];
    struct _STANDARDSTAR *next;
    struct _STANDARDSTAR *prev;
} STANDARDSTAR;

typedef struct _PHOTOMETRYPOINT {
    bool Use;
    int seqNum;
    double mag;
    double magErr;
    char filter;
    int peak;
    double fwhm;
    double skyFlux;
    double starFlux;
    double UT;
    double HJD;
    double airMass;
    char ImageFileName[80];
    struct _PHOTOMETRYPOINT *next;
    struct _PHOTOMETRYPOINT *prev;
} PHOTOMETRYPOINT;

typedef struct _PHOTOMETRYSET {
    int nPhots[MAXNUMPHOTFILTERS];
    bool doFit[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
    double mags[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
    double magErrs[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
    double airMass[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
} PHOTOMETRYSET;

typedef struct _STAR {
    STANDARDSTAR *standardStar;
    char starID[MAX_STARID_CHARS];
    int found;
    bool measured;
    int max;
    double x, y;
    double ra, dec;
    double fwhm;
    double hfd;
    double mag;
    double magErr;
    double peak;
    double flux;
    double skyFlux;
    struct _STAR *next;
    struct _STAR *prev;
} STAR;

typedef struct _MARKSTAR {
    char starID[MAX_STARID_CHARS];
    double x;
    double y;
    STAR *sPtr;
    struct _MARKSTAR *next;
} MARKSTAR;

typedef struct _INSTRUMENTSTAR {
    bool Use;
    char AUID[MAX_STARID_CHARS];
    double ra;
    double dec;
    double instrMagAve[MAXNUMPHOTFILTERS];
    double instrMagErr[MAXNUMPHOTFILTERS];
    double zeroAMMag[MAXNUMPHOTFILTERS];
    double zeroAMMagErr[MAXNUMPHOTFILTERS];
    double correctedMag[MAXNUMPHOTFILTERS];
    double correctedMagErr[MAXNUMPHOTFILTERS];
    double KVals[MAXNUMPHOTFILTERS];
    double KValErrs[MAXNUMPHOTFILTERS];
    double KValsChiSq[MAXNUMPHOTFILTERS];
    int    KValsDOF[MAXNUMPHOTFILTERS];
    double color;
    bool doFit[MAXNUMPHOTFILTERS];
    PHOTOMETRYPOINT *head;
    PHOTOMETRYPOINT *tail;
    STANDARDSTAR *matchPtr;
    struct _INSTRUMENTSTAR *next;
    struct _INSTRUMENTSTAR *prev;
} INSTRUMENTSTAR;

typedef struct _TRANSCOEFF {
    bool valid[MAXNUMPHOTFILTERS];  // true if coefficients are valid for each filter 0-3, bvri
    double TColor;
    double TColorErr;
    double ZColor;
    double ZColorErr;
    double ColorRMS;
    double ColorChiSq;
    double ZPColor[MAXNUMPHOTFILTERS];
    double ZPColorErr[MAXNUMPHOTFILTERS];
    double ZP[MAXNUMPHOTFILTERS];
    double ZPErr[MAXNUMPHOTFILTERS];
    double RMS[MAXNUMPHOTFILTERS];
    double ChiSq[MAXNUMPHOTFILTERS];
} TRANSCOEFF;

typedef struct _AIRMASS {
    bool Valid[MAXNUMPHOTFILTERS];
    double Kp[MAXNUMPHOTFILTERS];
    double KpErr[MAXNUMPHOTFILTERS];
    double K[MAXNUMPHOTFILTERS];
    double KErr[MAXNUMPHOTFILTERS];
    double Chisq[MAXNUMPHOTFILTERS];
    int DOF[MAXNUMPHOTFILTERS];
} AIRMASS;

typedef struct _STANDARDFIELD {
    char name[80];
    double ra;  // in hours
    double dec; // in degs
    int FOV;  // in arcmins
    double magLimit;
    char special[80];
    char format[80];
    _STANDARDFIELD *next;
    _STANDARDFIELD *prev;
} STANDARDFIELD;

typedef struct _DIFFPHOT {
    double Mag[MAXNUMDIFFSTARS], MagErr[MAXNUMDIFFSTARS];
    double zeroAMMags[MAXNUMDIFFSTARS], zeroAMMagErrs[MAXNUMDIFFSTARS];
    double Colors[MAXNUMDIFFSTARS], ColorErrs[MAXNUMDIFFSTARS];
    double transformedMags[MAXNUMDIFFSTARS], transformedMagErrs[MAXNUMDIFFSTARS];
    double UT;
    double HJD;
    double Phase;
    char Filter;
    double airMass;
    int seqNum;
    char imageFileName[80];
    struct _DIFFPHOT *next;
    struct _DIFFPHOT *prev;
} DIFFPHOT;

enum DIFF_STAR_TYPES {
    VAR,
    COMP,
    CHECK
};

typedef struct _DIFFSTAR {
    DIFF_STAR_TYPES type;
    char AUID[20];
    bool Use;
    double ra;
    double dec;
    bool doFit[MAXNUMPHOTFILTERS];
    double standardMag[MAXNUMPHOTFILTERS];
    double standardMagErr[MAXNUMPHOTFILTERS];
    double KVals[MAXNUMPHOTFILTERS];
    double KValErrs[MAXNUMPHOTFILTERS];
    double KValsChiSq[MAXNUMPHOTFILTERS];
    int    KValsDOF[MAXNUMPHOTFILTERS];
    double color;
} DIFFSTAR;

typedef struct _DIFFPHOTSET {
    int numStars;
    DIFFSTAR stars[MAXNUMDIFFSTARS];
    DIFFPHOT *head;
    DIFFPHOT *tail;
} DIFFPHOTSET;

typedef struct {
    double aperatureRadius;
    bool  AperatureScaledToFWHM;
    double ApFWHMScale;
    double averageFWHM;
    double zeroPoint;
    double findRadius;
    double minPeak;
    double maxPeak;
    double minFWHM;
    double maxFWHM;
    double minSeparation;
    double failFindPercent;
    bool   autoFind;
    bool  logCCDAutoFormat;
    bool  logAAVSOFormat;
    char  logDir[MAX_DIR_CHARS];
    char  logBaseName[80];
    char  logCCDAutoFileName[MAX_FILENAME_CHARS];
    char  logAAVSOFileName[MAX_FILENAME_CHARS];
    FILE  *logCCDAutoFilePtr;
    FILE  *logAAVSOFilePtr;
    char  AAVSOCompStarID[15];
    char  AAVSOCheckStarID[15];
    char  AAVSOVarStarID[15];
    char  AAVSOChartDate[10];
    bool  AAVSOPrintHeading;
    bool  plotResults;
    char  plotHardcopyType[40];
    double skyInnerRadius;
    double skyOuterRadius;
    double skySigmaCut;
    bool  offsetSky;
    bool  CalibrateImages; // same as open + calibrate
    bool  Interactive;
} PHOTOMETRYSETTINGS;


// Spectrocopy structures/types

typedef struct _IDLINE {
    double pixelPos;
    double waveLength;
    double fitWaveLength;
} IDLINE;

typedef struct _FIT {
    double fitParms[MAX_NUM_FIT_PARMS];
    double chiSq;
    int fitType;  // 0 - poly
    int fitOrder;
} FIT;

typedef struct _SPECTRAPOINT {
    double y;
    double x;
    double lambda;
    double ySigma;
} SPECTRAPOINT;

typedef struct _APERTUREPOINT {
    double pixelPos;
    double x;
    double sigma;
} APERTUREPOINT;

typedef struct _APERTURE {
    int numPoints;
    double width;
    APERTUREPOINT points[MAX_NUM_AP_POINTS];
    APERTUREPOINT fit[MAX_NUM_AP_POINTS];
} APERTURE;

typedef struct _DISPERSION {
    IDLINE lines[MAX_NUM_ID_LINES];
    int numLines;
    int apNum;
    FIT fit;
} DISPERSION;

typedef struct _SPECTRA {
    SPECTRAPOINT points[MAX_NUM_AP_POINTS];
    int numPoints;
    int orderNum;
} SPECTRA;

typedef struct _IDREFLINE {
    int intensity;
    double wavelength;
    char element[10];
} IDREFLINE;

typedef struct _IDREFLINELIST {
    IDREFLINE lines[MAX_NUM_REF_LINES];
    int numLines;
} IDREFLINElIST;

typedef struct _SPECTRASETTINGS {
    int DispAxis;  // Override image value
    bool isCalContinuousImage;  // True if this is a continuous calibration image
    bool isCalBrightLineImage;  // True if this is a bright line calibration image
    bool isObjectImage;         // True if this is an object image
    bool Echelle;               // True if echelle spectra
    int minPeakAp;
    int defaultApWidth;
    bool RemoveHotPixels;
    double minWavelengthGuess;
    double dispersionGuess;
    int BLCalApCenter;
    int BLCalApWidth;
} SPECTRASETTINGS;

typedef struct _SPECTRADATA {
    APERTURE calContAps[MAX_NUM_ECHELLE_APERATURES];
    APERTURE objectAps[MAX_NUM_ECHELLE_APERATURES];
    SPECTRA calContSpectra[MAX_NUM_ECHELLE_APERATURES];
    SPECTRA objectSpectra[MAX_NUM_ECHELLE_APERATURES];
    SPECTRA calBLSpectra[MAX_NUM_ECHELLE_APERATURES];
    DISPERSION dispersion[MAX_NUM_ECHELLE_APERATURES];
    IDREFLINElIST refLineList;
} SPECTRADATA;


// Astrometry structures/types

enum STAR_FIELD_TYPES {
    STANDARD_PHOT_FIELD,
    TARGET_STAR_FIELD,
    CUSTOM_FIELD
};


typedef struct {
    int numStars;
    double pixelX[200];
    double pixelY[200];
    double RA[200];
    double DEC[200];
    double Mag[200];
} PLATESTARS;

typedef struct {
    int numStars;
    double RA[MAXNUMREFSTARS];
    double DEC[MAXNUMREFSTARS];
    double ProperMotionRA[MAXNUMREFSTARS];
    double ProperMotionDEC[MAXNUMREFSTARS];
    double Mag[MAXNUMREFSTARS];
    bool Marked[MAXNUMREFSTARS];
    int x[MAXNUMREFSTARS];
    int y[MAXNUMREFSTARS];
    double ChartXScale;
    double ChartYScale;
    double ChartMinRA;
    double ChartMinDEC;
} REFSTARS;

typedef struct {
    double coeffs[6];
    double InitFieldCenterRA;
    double InitFieldCenterDEC;
    double FieldCenterRA;
    double FieldCenterDEC;
    double PixelScale;
    double ErrorEst;
    int status;  // 0: Okay, else no solution
} PLATESOLU;


// Image acquisition structures/types

typedef struct _FOCUSERSETTINGS {
    bool Changed;
    bool Installed;
    bool UseIndiFocuser;
    double TempCalSlope;
    double TempCalZeroPoint;
    int currentPosition;
    int rawTemperature;
    double Temperature;
    int backlashValue;
    char FocusPositionNames[MAX_NUM_FOCUS_POSITIONS][MAX_FOCUS_POSITION_NAME_LENGTH];
    int FocusPositionValues[MAX_NUM_FOCUS_POSITIONS];
    double FocusPositionTemps[MAX_NUM_FOCUS_POSITIONS];
    int numFocusPositions;
    unsigned int currentPositionIndex;
} FOCUSERSETTINGS;

typedef struct {
    int slitX0;
    int slitY0;
    int slitX1;
    int slitY1;
    double interval;
    double exposure;
    bool Running;
    bool Live;
    double XScale;
    double YScale;
    double TargetX;
    double TargetY;
    double TargetMax;
    double lastOffsetX;
    double lastOffsetY;
} GUIDINGSLITSETTINGS;

typedef struct _PIXCELL{
    double val;
    double x, y, r;
    double rawval;
    struct _PIXCELL *next;
} PIXCELL;

typedef struct {
    bool Use[NUMFILTERS];
    double exposures[NUMFILTERS];
} FILTERSET;

typedef struct {
    int x,y,h,w;
    int whichCCD;
    int binning;
    bool active;
    double CCDTemp;
    double AirTemp;
    int focusPosition;
    time_t time; // Should be redeclared as system time type
    char UT[20];
    char UTDATE[20];
    double exposure;
    unsigned short *frame;
    //  unsigned short frame[1115136];
} FRAME;

typedef struct {
    char Filter[2];     // UBVRI or A = H-alpha, G = Grating
    char FileName[MAX_FILENAME_CHARS];
    char ObjectName[MAX_OBJECT_NAME_CHARS];
    PLATESOLU plateSolution;
    wcsprm wcs;
    bool wcsValid;
    int saved;
    int NorthDir;
    int EastDir;
    int DispAxis;  // Dispersion axis (0, not spectra, 1 - Disp. along rows, 2 - Disp along cols
    bool DoFrame[3];		// 0 - bias, 1 - dark, 2 - light
    FRAME light_frame;
    FRAME dark_frame;
    FRAME bias_frame;
} IMAGE;

// CCD types

#define CAMERA_NAME_SIZE 80

enum CAMERA_MODELS_DEFINED {
    SBIG_STF_8300U=0,
    STARLIGHT_XPRESS_SX694,
    ZWO_ASI2600MM,
    ZWO_ASI220MM_MINI,
    LAST
};

typedef struct {
    int MaxColumns;
    int MaxRows;
    int ImgColumns;
    int ImgRows;
    int MaxBinX;
    int MaxBinY;
    int BitsPerPixel;
    double TempCal;
    double TempScale;
    double Noise;
    double Gain;
    double PixelXSize;
    double PixelYSize;
    double MinExposeTime;
    double MaxExposeTime;
} SX_CCD_INFO;

typedef struct {
    char name[80];
    char port[80];
    unsigned short make;
    int Linked;
    double Temp;
    double TempSetPoint;
    double CoolerPower;
    int TempOn;
    int FanOn;
    int filterPosition;
    int ExposureInProgress;
    int DownLoadInProgress;
    int Busy;
    double gain;
    double readNoise;
    double MinExposure;  // in secs
    GetCCDInfoResults0 info;
    GetCCDInfoResults0 info1;
    GetCCDInfoResults2 info2;
    GetCCDInfoResults3 info3;
    SX_CCD_INFO sx_info;
    ASI_CAMERA_INFO asi_info;
    IMAGE Image;
    IMAGE FlatImage;
    IMAGE SpecCalImage;
} CCD;

typedef struct {
    char ImagingType[80];
    char ImagingPort[80];
    unsigned int ImagingMake;
    char SpectroType[80];
    char SpectroPort[80];
    unsigned int SpectroMake;
    char TrackingType[80];
    char TrackingPort[80];
    unsigned int TrackingMake;
} CCDSETTINGS;

enum DARK_FRAME_METHODS {
    STANDARD,
    RATE
};

typedef struct {
    char ObjectName[MAX_OBJECT_NAME_CHARS];
    char ImageDir[MAX_DIR_CHARS];
    char BiasDir[MAX_DIR_CHARS];
    char DarkDir[MAX_DIR_CHARS];
    char FlatDir[MAX_DIR_CHARS];
    double exposureTime;
    int biasOption;
    int darkOption;
    int flatOption;
    int whichCCD;
    int binning;
    int x, y, h, w;
    DARK_FRAME_METHODS darkMethod;
} SINGLESETTINGS;

typedef struct {
    FILTERSET filterSeq;
    char objectName[MAX_OBJECT_NAME_CHARS];
    char imageDir[MAX_DIR_CHARS];
    char DarkDir[MAX_DIR_CHARS];
    char FlatDir[MAX_DIR_CHARS];
    char BiasDir[MAX_DIR_CHARS];
    int biasOption;
    int darkOption;
    int flatOption;
    int whichCCD;
    int binning;
    int x, y, h, w;
    int startSeqNum;
    int AutoBumpScope;
    double startHours, duration;
    double interval;
    bool StartSeriesASAP;
    bool SaveRawImages;
    bool CloseObservatoryWhenDone;
    DARK_FRAME_METHODS darkMethod;
} SERIESSETTINGS;

typedef struct {
    char imageDir[MAX_DIR_CHARS];
    char BiasDir[MAX_DIR_CHARS];
    bool saveEachFrame;
    bool saveEachBias;
    int biasOption;
    int whichCCD;
    int binning;
    int x, y, h, w;
    int numFrames;
    int combineMethod;
    double exposureTime;
    double ccdTemp;
    DARK_FRAME_METHODS darkMethod;
} DARKFRAMESETTINGS;

typedef struct {
    char imageDir[MAX_DIR_CHARS];
    bool saveEachFrame;
    int whichCCD;
    int binning;
    int x, y, h, w;
    int numFrames;
    int combineMethod;
    double exposureTime;
    double ccdTemp;
} BIASFRAMESETTINGS;

typedef struct {
    FILTERSET filterSeq;
    char imageDir[MAX_DIR_CHARS];
    char DarkDir[MAX_DIR_CHARS];
    char BiasDir[MAX_DIR_CHARS];
    bool saveEachFrame;
    bool saveEachDark;
    bool saveEachBias;
    int whichCCD;
    int binning;
    int x, y, h, w;
    int numFrames;
    int biasOption;
    int darkOption;
    int combineMethod;
    double exposureTime;
    double ccdTemp;
    DARK_FRAME_METHODS darkMethod;
} FLATFRAMESETTINGS;

typedef struct {  // Used for spectra calibration frames (both continuous & bright line)
    char imageDir[MAX_DIR_CHARS];
    char DarkDir[MAX_DIR_CHARS];
    char BiasDir[MAX_DIR_CHARS];
    bool saveEachFrame;
    bool saveEachDark;
    bool saveEachBias;
    int calType;
    int biasOption;
    int darkOption;
    int whichCCD;
    int binning;
    int x, y, h, w;
    int numFrames;
    int combineMethod;
    double exposureTime;
    double ccdTemp;
    DARK_FRAME_METHODS darkMethod;
} SPECTRACALFRAMESETTINGS;

typedef struct {  // Used for spectra series on target star
    char objectName[MAX_OBJECT_NAME_CHARS];
    char imageDir[MAX_DIR_CHARS];
    char DarkDir[MAX_DIR_CHARS];
    char FlatDir[MAX_DIR_CHARS];
    char BiasDir[MAX_DIR_CHARS];
    int biasOption;
    int darkOption;
    int flatOption;
    double exposureTime;
    int whichCCD;
    int binning;
    int x, y, h, w;
    int startSeqNum;
    int numFrames;
    bool SaveRawImages;
    DARK_FRAME_METHODS darkMethod;
} SPECTRASERIESSETTINGS;


typedef struct {
    char imageDir[80];
    char BiasDir[MAX_DIR_CHARS];
    char DarkDir[MAX_DIR_CHARS];
    char FlatDir[MAX_DIR_CHARS];
    char ObjectName[MAX_OBJECT_NAME_CHARS];
    int whichCCD;
    int binning;
    int x, y, h, w;
    int numFrames;
    int biasOption;
    int darkOption;
    int flatOption;
    double exposureTime;
    double ccdTemp;
} STACKSETTINGS;

typedef struct _AUTOFOCUSSETTINGS {

    int startOffsetFromCurrent; // offset from current focuser position to starting position
    int endOffsetFromCurrent; // offset from current focuser position to ending position
    int numFramesPerPosition;  // # of image frames to average over per focus position
    int focuserInterval;       // stepsize from focuser point to focuser point
    bool AutoFindStars;        // True if star list is automatically found from first image, or of user picks them
    int FunctionType;          // function to fit HFD vs focuser position, 0 - parabola, 1 - ???
    double fitParms[10];       // Fit parameters based on type of function
    bool isDataFit;            // True if data has been fit sucessfully
} AUTOFOCUSSETTINGS;

typedef struct {
    char name[MAX_OBJECT_NAME_CHARS];
    char objectType[MAX_OBJECT_NAME_CHARS];
    char specType[MAX_OBJECT_NAME_CHARS];
    char varType[MAX_OBJECT_NAME_CHARS];
    char ra[12];
    char dec[13];
    double Mags[MAXNUMPHOTFILTERS];  // 0=B, 1=V, 2=R, 3=I
    double Period;
    double Epoch;
} OBJECT;

typedef struct _OBJNODE {
    OBJECT obj;
    struct _OBJNODE *next;
} OBJNODE;

typedef struct _FLATNODE {
    IMAGE Image;
    struct _FLATNODE *next;
} FLATNODE;

// Observatory structures/types

typedef struct {
    char name[80];
    char type[80];
    double PrimaryDia;
    double FocalRatio;
    double FocalLength;
} SCOPE;

typedef struct {
    char  name[80];
    char  IRAFName[80];
    double  latitude;
    double  longitude;
    double elevation;
    int   TimeZone;
    SCOPE scope;
    int   ScopeNumber;
    char  Observer[80];
    char  Project[80];
    bool   DaylightSavings;
} OBSSETTINGS;

typedef struct _SCOPEINFO {
    bool LinkOpen;
    bool Parked;
    bool Initialized;
    bool LastRAMoveWasEast;
    bool LastDECMoveWasNorth;
    double RA;
    double DEC;
    double Alt;
    double Az;
} SCOPEINFO;

typedef struct _OBSERVATORY {
    int Debug;
    char SiteName[80];
    double SiteLatitude;
    double SiteLongitude;
    unsigned int EnclosureType;	// 0 = non-automated, 1 = roll off, 2 = dome
    double ShutterOpenCloseTime;
    int ShutterPercentOpen;  // 100 - Full open, 0 - Full close, -999 - unknown
    double DomeHomeAzimuth;
    double DomeParkAzimuth;
    double DomeCurrentAzimuth;
    int   AutoSyncThreshold;
    short DSRInterlock;  // 0 - indeterminate, 1 - closed, 2 - open
    //    short DDWUserPins;
    //    short ROBOUserPins;
    double ScopeAzimuth;  // For use to link dome to scope, in degrees
    double DomeSecondsPerDegreeCW;
    double DomeSecondsPerDegreeCCW;
    double DomeCountsPerDegreeCW;
    double DomeCountsPerDegreeCCW;
    char FWPositions[8];
    bool  HomeToOperateShutter;
    bool  WeatherStationInstalled;
    bool  UPSInstalled;
    bool  PrecipitationDetectorInstalled;
    bool  WatchDogInstalled;
    bool  DomeHome;
    bool  DomeLinked;
    bool  DomeInitialized;
    bool  Open;
    bool  Parked;
    bool  ACPower[8];  // true - power on to that port;  1-4 via robofocus, 5-8 via ObsCon
    unsigned int ShutSpeed;	// Observatory shutdown parameters
    unsigned int ShutHumidity;
    unsigned int ShutIntLowTemp;
    unsigned int ShutIntHighTemp;
    unsigned int MaxWSFailures;
    long int TimeIncWeather;
    long int TimeIncChkSensors;
    char WeatherCom;		// Weather station/ups com port
} OBSERVATORY;

typedef struct _DOME_INFO {
    bool LinkOpen;
    unsigned short version;
    unsigned short TicksPerRotation;
    unsigned short HomePosition;  // in ticks
    unsigned short CoastDistance; // in ticks
    unsigned short CurrentDomeAzimuth; // in ticks
    bool Slaved;  // true - dome slaved to scope, false - not
    unsigned short ShutterState;  // 0 - indeterminate, 1 - closed, 2 - open
    unsigned short DSRState;  // 0 - indet., 1 - closed, 2 - open
    bool Home;  // true - dome at home, false, not
    unsigned short HomePositionCCWEdge; // in ticks
    unsigned short HomePositionCWEdge;  // in ticks
    unsigned short UserPinStatus; // bit-array, low 4 bits, 0 - off, 1 - on
    unsigned short ScopeAzimuth; // in degrees
} DOME_INFO;

typedef struct _INSTRUMENTSELECTORSETTINGS {
} INSTRUMENTSELECTORSETTINGS;

typedef struct _SPECTROGRAPHSETTINGS {
    bool Installed;
    short LowWavelength;
    short MidWavelength;
    short HighWavelength;
    double AngstromsPerStep;
    double AngstromsPerPixel;
    short NumPixels;
} SPECTROGRAPHSETTINGS;

typedef struct _DDW_INFO {
    bool LinkOpen;
    unsigned short version;
    unsigned short TicksPerRotation;
    unsigned short HomePosition;  // in ticks
    unsigned short CoastDistance; // in ticks
    unsigned short CurrentDomeAzimuth; // in ticks
    bool Slaved;  // true - dome slaved to scope, false - not
    unsigned short ShutterState;  // 0 - indeterminate, 1 - closed, 2 - open
    unsigned short DSRState;  // 0 - indet., 1 - closed, 2 - open
    unsigned short Home;  // Sensor, 0 = home, 1 = not home
    unsigned short HomePositionCCWEdge; // in ticks
    unsigned short HomePositionCWEdge;  // in ticks
    unsigned short UserPinStatus; // bit-array, low 4 bits, 0 - off, 1 - on
    unsigned short ScopeAzimuth; // in degrees
} DDW_INFO;


// Indi Lib Types

// Focuser info

typedef struct _INDI_FOCUSER {
    bool moving;
    bool focusReverseEnabled;
    int currentPosition;
    int backlash;
    double airTemp;
    double motorTemp;
    int maxPosition;
    int focusDir;       // 0 - CW, 1 - CCW
    int focusSpeed;
} INDI_FOCUSER;


#endif // TYPES_H

