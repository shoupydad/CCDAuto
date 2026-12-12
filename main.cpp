#include "mainwindow.h"
#include <QApplication>
#include <QProcess>
#include <QThread>

// My includes

#include "defines.h"
#include "types.h"
#include "externs.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

//MainWindow *mainWindow;

int main(int argc, char *argv[]) {

    FILE *fptr;
    char line[160];

    QApplication a(argc, argv);

    mainWindow = new MainWindow();
    DontUpdate = true;

    strncpy(lastDirUsed, DEFAULT_IMAGE_DIRECTORY, sizeof(lastDirUsed));

    // Init spectra settings

    spectraSettings.Echelle = true;
    spectraSettings.RemoveHotPixels = true;
    spectraSettings.DispAxis = 1;
    spectraSettings.minPeakAp = 1000;
    spectraSettings.defaultApWidth = 20;
    spectraSettings.dispersionGuess = -0.1000;
    spectraSettings.isCalContinuousImage = false;
    spectraSettings.isCalBrightLineImage = false;
    spectraSettings.isObjectImage = false;
    spectraSettings.minWavelengthGuess = 5000.0;

    /* Init photometry settings */

    photometrySettings.aperatureRadius = 8.0;
    photometrySettings.AperatureScaledToFWHM = false;
    photometrySettings.ApFWHMScale = 1.4;
    photometrySettings.zeroPoint = 21.8;
    photometrySettings.findRadius = 10.0;
    photometrySettings.failFindPercent = 10.0;
    photometrySettings.minPeak = 10.0;  // minPeak = background + N * sigmaOfBackground
    photometrySettings.maxPeak = 60000.0;
    photometrySettings.minFWHM = 3.0;
    photometrySettings.maxFWHM = 7.0;
    photometrySettings.minSeparation = 10.0;
    photometrySettings.autoFind = false;
    photometrySettings.logCCDAutoFormat = false;
    photometrySettings.logAAVSOFormat = false;
    photometrySettings.Interactive = false;
    photometrySettings.skyInnerRadius = 15.0;
    photometrySettings.skyOuterRadius = 20.0;
    photometrySettings.skySigmaCut = 5.0;
    photometrySettings.offsetSky = false;
    photometrySettings.CalibrateImages = false;
    strncpy(photometrySettings.logBaseName, "Target", sizeof(photometrySettings.logBaseName));
    strncpy(photometrySettings.logDir, DEFAULT_PHOTOMETRY_LOG_DIRECTORY, sizeof(photometrySettings.logDir));
    photometrySettings.logCCDAutoFilePtr = nullptr;
    photometrySettings.logAAVSOFilePtr = nullptr;
    photometrySettings.AAVSOPrintHeading = false;
    photometrySettings.plotResults = false;
    strncpy(photometrySettings.plotHardcopyType,"none", sizeof(photometrySettings.plotHardcopyType));
    strncpy(CurrentImageFileName, "", sizeof(CurrentImageFileName));

    /* Init Slit spectrograph guiding */

    GuidingSlitSettings.slitX0 = DEFAULTSLITX0;
    GuidingSlitSettings.slitY0 = DEFAULTSLITY0;
    GuidingSlitSettings.slitX1 = DEFAULTSLITX1;
    GuidingSlitSettings.slitY1 = DEFAULTSLITY1;
    GuidingSlitSettings.interval = 20.0;
    GuidingSlitSettings.exposure = 5.0;
    GuidingSlitSettings.XScale = DEFAULTGUIDINGXPIXELSCALE;
    GuidingSlitSettings.YScale = DEFAULTGUIDINGYPIXELSCALE;

    /* Init CCD Settings (type & port) */

    strncpy(ccdSettings.ImagingType,mainWindow->DefinedCameraNames[CAMERA_MODELS_DEFINED::ZWO_ASI2600MM], sizeof(ccdSettings.ImagingType));
    strncpy(ccdSettings.ImagingPort,ZWO_ASI2600MM_PORT, sizeof(ccdSettings.ImagingPort));
    ccdSettings.ImagingMake = CAMERA_MODELS_DEFINED::ZWO_ASI2600MM;
    strncpy(ccdSettings.SpectroType,mainWindow->DefinedCameraNames[CAMERA_MODELS_DEFINED::ZWO_ASI2600MM], sizeof(ccdSettings.SpectroType));
    strncpy(ccdSettings.SpectroPort,ZWO_ASI2600MM_PORT, sizeof(ccdSettings.SpectroPort));
    ccdSettings.SpectroMake = CAMERA_MODELS_DEFINED::ZWO_ASI2600MM;
    strncpy(ccdSettings.TrackingType,mainWindow->DefinedCameraNames[CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI], sizeof(ccdSettings.TrackingType));
    strncpy(ccdSettings.TrackingPort,ZWO_ASI220MM_MINI_PORT, sizeof(ccdSettings.TrackingPort));
    ccdSettings.TrackingMake = ZWO_ASI220MM_MINI;

    /* Init imaging ccd info structure */

    strncpy(ImagingCCD.port, ccdSettings.ImagingPort, sizeof(ImagingCCD.port));
    strncpy(ImagingCCD.name, ccdSettings.ImagingType, sizeof(ImagingCCD.name));
    ImagingCCD.make = ccdSettings.ImagingMake;
    ImagingCCD.Linked = false;
    ImagingCCD.filterPosition = -1;
    ImagingCCD.Temp = 0.0;
    ImagingCCD.TempOn = false;
    ImagingCCD.FanOn = false;
    ImagingCCD.Image.saved = false;
    ImagingCCD.Image.light_frame.active = false;
    ImagingCCD.Image.dark_frame.active = false;
    strncpy(ImagingCCD.Image.FileName, "", sizeof(ImagingCCD.Image.FileName));
    ImagingCCD.FlatImage.saved = false;
    ImagingCCD.FlatImage.light_frame.active = false;
    ImagingCCD.FlatImage.dark_frame.active = false;
    strncpy(ImagingCCD.FlatImage.FileName,"", sizeof(ImagingCCD.FlatImage.FileName));
    ImagingCCD.Image.plateSolution.status = -4;
    ImagingCCD.Image.plateSolution.PixelScale = 0.78; // "/pixel
    ImagingCCD.Image.bias_frame.frame = nullptr;
    ImagingCCD.Image.dark_frame.frame = nullptr;
    ImagingCCD.Image.light_frame.frame = nullptr;
    ImagingCCD.FlatImage.bias_frame.frame = nullptr;
    ImagingCCD.FlatImage.dark_frame.frame = nullptr;
    ImagingCCD.FlatImage.light_frame.frame = nullptr;

    /* Init spectro ccd info structure */

    strncpy(SpectroCCD.port, ccdSettings.SpectroPort, sizeof(SpectroCCD.port));
    strncpy(SpectroCCD.name, ccdSettings.SpectroType, sizeof(SpectroCCD.name));
    SpectroCCD.make = ccdSettings.SpectroMake;
    SpectroCCD.Linked = false;
    SpectroCCD.filterPosition = 1;
    SpectroCCD.Temp = 0.0;
    SpectroCCD.TempOn = false;
    SpectroCCD.FanOn = false;
    SpectroCCD.Image.saved = false;
    SpectroCCD.Image.light_frame.active = false;
    SpectroCCD.Image.dark_frame.active = false;
    strncpy(SpectroCCD.Image.FileName,"", sizeof(SpectroCCD.Image.FileName));
    SpectroCCD.FlatImage.saved = false;
    SpectroCCD.FlatImage.light_frame.active = false;
    SpectroCCD.FlatImage.dark_frame.active = false;
    strncpy(SpectroCCD.FlatImage.FileName,"", sizeof(SpectroCCD.FlatImage.FileName));
    SpectroCCD.Image.bias_frame.frame = nullptr;
    SpectroCCD.Image.dark_frame.frame = nullptr;
    SpectroCCD.Image.light_frame.frame = nullptr;
    SpectroCCD.FlatImage.bias_frame.frame = nullptr;
    SpectroCCD.FlatImage.dark_frame.frame = nullptr;
    SpectroCCD.FlatImage.light_frame.frame = nullptr;

    /* Init tracking ccd info structure */

    strncpy(TrackingCCD.port, ccdSettings.TrackingPort, sizeof(TrackingCCD.port));
    strncpy(TrackingCCD.name, ccdSettings.TrackingType, sizeof(TrackingCCD.name));
    TrackingCCD.make = ccdSettings.TrackingMake;
    TrackingCCD.Linked = false;
    TrackingCCD.filterPosition = 1;
    TrackingCCD.Temp = 0.0;
    TrackingCCD.TempOn = false;
    TrackingCCD.FanOn = false;
    TrackingCCD.Image.saved = false;
    TrackingCCD.Image.light_frame.active = false;
    TrackingCCD.Image.dark_frame.active = false;
    strncpy(TrackingCCD.Image.FileName,"", sizeof(TrackingCCD.Image.FileName));
    TrackingCCD.FlatImage.saved = false;
    TrackingCCD.FlatImage.light_frame.active = false;
    TrackingCCD.FlatImage.dark_frame.active = false;
    strncpy(TrackingCCD.FlatImage.FileName,"", sizeof(TrackingCCD.Image.FileName));
    TrackingCCD.Image.bias_frame.frame = nullptr;
    TrackingCCD.Image.dark_frame.frame = nullptr;
    TrackingCCD.Image.light_frame.frame = nullptr;
    TrackingCCD.FlatImage.bias_frame.frame = nullptr;
    TrackingCCD.FlatImage.dark_frame.frame = nullptr;
    TrackingCCD.FlatImage.light_frame.frame = nullptr;

    // Set ccd to be imaging as default

  //  ccd = &ImagingCCD;

    singleSettings.exposureTime = 1.0;
    singleSettings.whichCCD = 0;   /* 0 = imaging, 1 = tracking */
    singleSettings.binning = 1;  /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    singleSettings.x = 0;
    singleSettings.y = 0;
    singleSettings.h = 0;
    singleSettings.w = 0;
    singleSettings.biasOption = CAL_OPTION_DONTDO;
    singleSettings.darkOption = CAL_OPTION_FROMFILE;  /* Reuse dark frames */
    singleSettings.darkMethod = DARK_FRAME_METHODS::STANDARD;
    singleSettings.flatOption = CAL_OPTION_FROMFILE;  /* Do not do flat fielding */
    strncpy(singleSettings.ObjectName,"", sizeof(singleSettings.ObjectName));
    strncpy(singleSettings.ImageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(singleSettings.ImageDir));
    strncpy(singleSettings.BiasDir, DEFAULT_IMAGE_DIRECTORY, sizeof(singleSettings.BiasDir));
    strncpy(singleSettings.DarkDir, DEFAULT_IMAGE_DIRECTORY, sizeof(singleSettings.DarkDir));
    strncpy(singleSettings.FlatDir, DEFAULT_IMAGE_DIRECTORY, sizeof(singleSettings.FlatDir));

    guideImageSettings.exposureTime = 5.0;
    guideImageSettings.whichCCD = 0;   /* 0 = imaging, 1 = tracking */
    guideImageSettings.binning = 0;  /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    guideImageSettings.x = 0;
    guideImageSettings.y = 0;
    guideImageSettings.w = 640;
    guideImageSettings.h = 480;
    guideImageSettings.darkOption = CAL_OPTION_DONTDO;  /* Don't do darks */
    guideImageSettings.flatOption = CAL_OPTION_DONTDO;  /* Do not do flat fielding */
    strncpy(guideImageSettings.ObjectName,"", sizeof(guideImageSettings.ObjectName));
    strncpy(guideImageSettings.ImageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(guideImageSettings.ImageDir));
    strncpy(guideImageSettings.DarkDir, DEFAULT_IMAGE_DIRECTORY, sizeof(guideImageSettings.DarkDir));
    strncpy(guideImageSettings.FlatDir, DEFAULT_IMAGE_DIRECTORY, sizeof(guideImageSettings.FlatDir));

    seriesSettings.startHours = 19.0;
    seriesSettings.duration   = 1.0;
    seriesSettings.interval   = 60.0;
    seriesSettings.startSeqNum = 0;
    strncpy(seriesSettings.objectName,"", sizeof(seriesSettings.objectName));
    strncpy(seriesSettings.imageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(seriesSettings.imageDir));
    strncpy(seriesSettings.BiasDir, DEFAULT_IMAGE_DIRECTORY, sizeof(seriesSettings.BiasDir));
    strncpy(seriesSettings.DarkDir, DEFAULT_IMAGE_DIRECTORY, sizeof(seriesSettings.DarkDir));
    strncpy(seriesSettings.FlatDir, DEFAULT_IMAGE_DIRECTORY, sizeof(seriesSettings.FlatDir));
    seriesSettings.filterSeq.Use[0] = false; /* U */
    seriesSettings.filterSeq.Use[1] = false; /* B */
    seriesSettings.filterSeq.Use[2] = false; /* V */
    seriesSettings.filterSeq.Use[3] = false; /* R */
    seriesSettings.filterSeq.Use[4] = false; /* I */
    seriesSettings.filterSeq.Use[5] = false; /* C unfiltered */
    seriesSettings.filterSeq.exposures[0] = 0.0;
    seriesSettings.filterSeq.exposures[1] = 0.0;
    seriesSettings.filterSeq.exposures[2] = 0.0;
    seriesSettings.filterSeq.exposures[3] = 0.0;
    seriesSettings.filterSeq.exposures[4] = 0.0;
    seriesSettings.filterSeq.exposures[5] = 0.0;
    seriesSettings.whichCCD = 0;   /* 0 = imaging, 1 = tracking */
    seriesSettings.binning = 1;  /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    seriesSettings.x = 0;
    seriesSettings.y = 0;
    seriesSettings.h = 0;
    seriesSettings.w = 0;
    seriesSettings.biasOption = CAL_OPTION_DONTDO;
    seriesSettings.darkOption = CAL_OPTION_FROMFILE;
    seriesSettings.darkMethod = DARK_FRAME_METHODS::STANDARD;
    seriesSettings.flatOption = CAL_OPTION_FROMFILE;
    seriesSettings.AutoBumpScope = false;

    spectraSeriesSettings.startSeqNum = 0;
    strncpy(spectraSeriesSettings.objectName,"", sizeof(spectraSeriesSettings.objectName));
    strncpy(spectraSeriesSettings.imageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(spectraSeriesSettings.imageDir));
    strncpy(spectraSeriesSettings.BiasDir, DEFAULT_IMAGE_DIRECTORY, sizeof(spectraSeriesSettings.BiasDir));
    strncpy(spectraSeriesSettings.DarkDir, DEFAULT_IMAGE_DIRECTORY, sizeof(spectraSeriesSettings.DarkDir));
    strncpy(spectraSeriesSettings.FlatDir, DEFAULT_IMAGE_DIRECTORY, sizeof(spectraSeriesSettings.FlatDir));
    spectraSeriesSettings.whichCCD = 0;   /* 0 = imaging, 1 = tracking */
    spectraSeriesSettings.binning = 1;  /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    spectraSeriesSettings.x = 0;
    spectraSeriesSettings.y = 0;
    spectraSeriesSettings.h = 0;
    spectraSeriesSettings.w = 0;
    spectraSeriesSettings.biasOption = CAL_OPTION_FROMFILE;
    spectraSeriesSettings.darkOption = CAL_OPTION_DONTDO;
    spectraSeriesSettings.darkMethod = DARK_FRAME_METHODS::STANDARD;
    spectraSeriesSettings.flatOption = CAL_OPTION_DONTDO;


    biasFrameSettings.numFrames = 5;
    biasFrameSettings.combineMethod = 1;  /* 1=median, 2=mean */
    biasFrameSettings.x = 0;
    biasFrameSettings.y = 0;
    biasFrameSettings.h = 0;
    biasFrameSettings.w = 0;
    biasFrameSettings.binning=1;       /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    biasFrameSettings.whichCCD = 0;    /* 0 = imaging, 1 = tracking */
    biasFrameSettings.exposureTime = -1;
    biasFrameSettings.saveEachFrame = false;
    strncpy(biasFrameSettings.imageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(biasFrameSettings.imageDir));

    darkFrameSettings.numFrames = 5;
    darkFrameSettings.combineMethod = 1;  /* 1=median, 2=mean */
    darkFrameSettings.x = 0;
    darkFrameSettings.y = 0;
    darkFrameSettings.h = 0;
    darkFrameSettings.w = 0;
    darkFrameSettings.biasOption = CAL_OPTION_DONTDO;
    darkFrameSettings.darkMethod = DARK_FRAME_METHODS::STANDARD;
    darkFrameSettings.binning=1;       /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    darkFrameSettings.whichCCD = 0;    /* 0 = imaging, 1 = tracking */
    darkFrameSettings.exposureTime = 1.0;
    darkFrameSettings.saveEachFrame = false;
    strncpy(darkFrameSettings.imageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(darkFrameSettings.imageDir));
    strncpy(darkFrameSettings.BiasDir, DEFAULT_IMAGE_DIRECTORY, sizeof(darkFrameSettings.BiasDir));

    spectraCalFrameSettings.numFrames = 5;
    spectraCalFrameSettings.combineMethod = 1;  /* 1=median, 2=mean */
    spectraCalFrameSettings.x = 0;
    spectraCalFrameSettings.y = 0;
    spectraCalFrameSettings.h = 0;
    spectraCalFrameSettings.w = 0;
    spectraCalFrameSettings.biasOption = CAL_OPTION_DONTDO;
    spectraCalFrameSettings.darkMethod = DARK_FRAME_METHODS::STANDARD;
    spectraCalFrameSettings.binning=1;       /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    spectraCalFrameSettings.whichCCD = 0;    /* 0 = imaging, 1 = tracking */
    spectraCalFrameSettings.exposureTime = 1.0;
    spectraCalFrameSettings.saveEachFrame = false;
    strncpy(spectraCalFrameSettings.imageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(darkFrameSettings.imageDir));
    strncpy(spectraCalFrameSettings.BiasDir, DEFAULT_IMAGE_DIRECTORY, sizeof(darkFrameSettings.BiasDir));

    flatFrameSettings.numFrames = 5;
    flatFrameSettings.combineMethod = 1;  /* 1=median, 2=mean */
    flatFrameSettings.x = 0;
    flatFrameSettings.y = 0;
    flatFrameSettings.h = 0;
    flatFrameSettings.w = 0;
    flatFrameSettings.binning=1;       /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    flatFrameSettings.whichCCD = 0;    /* 0 = imaging, 1 = tracking */
    flatFrameSettings.exposureTime = 1.0;
    flatFrameSettings.darkOption = CAL_OPTION_FROMFILE;
    flatFrameSettings.darkMethod = DARK_FRAME_METHODS::STANDARD;
    flatFrameSettings.biasOption = CAL_OPTION_DONTDO;
    flatFrameSettings.saveEachFrame = false;
    strncpy(flatFrameSettings.imageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(flatFrameSettings.imageDir));
    strncpy(flatFrameSettings.BiasDir, DEFAULT_IMAGE_DIRECTORY, sizeof(flatFrameSettings.BiasDir));
    strncpy(flatFrameSettings.DarkDir, DEFAULT_IMAGE_DIRECTORY, sizeof(flatFrameSettings.DarkDir));
    flatFrameSettings.filterSeq.Use[0] = false; /* U */
    flatFrameSettings.filterSeq.Use[1] = false; /* B */
    flatFrameSettings.filterSeq.Use[2] = true; /* V */
    flatFrameSettings.filterSeq.Use[3] = false; /* R */
    flatFrameSettings.filterSeq.Use[4] = false; /* I */
    flatFrameSettings.filterSeq.Use[5] = false;  /* C unfiltered */
    flatFrameSettings.filterSeq.exposures[0] = 0.0;
    flatFrameSettings.filterSeq.exposures[1] = 0.0;
    flatFrameSettings.filterSeq.exposures[2] = 1.0;
    flatFrameSettings.filterSeq.exposures[3] = 0.0;
    flatFrameSettings.filterSeq.exposures[4] = 0.0;
    flatFrameSettings.filterSeq.exposures[4] = 0.0;

    stackSettings.numFrames = 5;
    stackSettings.x = 0;
    stackSettings.y = 0;
    stackSettings.h = 0;
    stackSettings.w = 0;
    stackSettings.binning=1;       /* 0 = 1x1, 1 = 2x2, 2 = 3x3 */
    stackSettings.whichCCD = 0;    /* 0 = imaging, 1 = tracking */
    stackSettings.exposureTime = 60.0;
    stackSettings.biasOption = CAL_OPTION_DONTDO;
    stackSettings.darkOption = CAL_OPTION_FROMFILE;
    stackSettings.flatOption = CAL_OPTION_FROMFILE;
    strncpy(stackSettings.imageDir, DEFAULT_IMAGE_DIRECTORY, sizeof(stackSettings.imageDir));
    strncpy(stackSettings.DarkDir, DEFAULT_IMAGE_DIRECTORY, sizeof(stackSettings.DarkDir));
    strncpy(stackSettings.FlatDir, DEFAULT_IMAGE_DIRECTORY, sizeof(stackSettings.FlatDir));

    // Init the list of available scopes

    strncpy(ScopeList[0].name, "HubbleOptics 20 UL Newtonian", sizeof(ScopeList[1].name));
    strncpy(ScopeList[0].type, "Newtonian", sizeof(ScopeList[1].type));
    ScopeList[0].FocalLength = 2.135; // m
    ScopeList[0].FocalRatio = 4.2;
    ScopeList[0].PrimaryDia = 0.508; // m
    strncpy(ScopeList[1].name, "16\" LX-200 GPS", sizeof(ScopeList[0].name));
    strncpy(ScopeList[1].type, "Schmidt-Cassegrain", sizeof(ScopeList[0].type));
    ScopeList[1].FocalLength = 4.064; // m
    ScopeList[1].FocalRatio = 10.0;
    ScopeList[1].PrimaryDia = 0.4064; // m
    strncpy(ScopeList[2].name, "80mm Refractor", sizeof(ScopeList[4].name));
    strncpy(ScopeList[2].type, "Refractor", sizeof(ScopeList[4].type));
    ScopeList[2].FocalLength = 0.912; // m
    ScopeList[2].FocalRatio = 11.4;
    ScopeList[2].PrimaryDia = 0.080; // m
    ScopeList[3].name[0] = 0;
    ScopeList[4].name[0] = 0;

    /* Init the Observatory settings */

    strncpy(ObsSettings.name, "The Shoup Observatory", sizeof(ObsSettings.name));
    strncpy(ObsSettings.IRAFName, IRAF_OBSERVATORY_NAME, sizeof(ObsSettings.IRAFName));
    ObsSettings.longitude = LONGITUDE;
    ObsSettings.latitude = LATITUDE;
    ObsSettings.elevation = Elevation; // meters
    ObsSettings.TimeZone = -5;
    strncpy(ObsSettings.Observer, "A. Shoup", sizeof(ObsSettings.Observer));
    strncpy(ObsSettings.Project, "Eclipsing Binary", sizeof(ObsSettings.Project));
    ObsSettings.ScopeNumber = 0;
    memcpy(&ObsSettings.scope, &ScopeList[0], sizeof(ObsSettings.scope));

    // Initial plate solution (astrometry)

    plateSolution.status = -4;  // none
    plateSolution.InitFieldCenterDEC = 0.0;  // deg.
    plateSolution.InitFieldCenterRA = 0.0;   // hours.
    plateSolution.PixelScale = 0.78;  // "/pixel
    ccd->Image.wcsValid = false;

    // Read in auto focus settings/calibrations

    fptr = fopen(DEFAULT_AUTOFOCUS_SETTINGS_FILENAME, "r");

    autoFocusSettings.startOffsetFromCurrent = 250; // offset from current focuser position to starting position
    autoFocusSettings.endOffsetFromCurrent = 250; // offset from current focuser position to ending position
    autoFocusSettings.numFramesPerPosition = 4;  // # of image frames to average over per focus position
    autoFocusSettings.focuserInterval = 50;       // stepsize from focuser point to focuser point
    autoFocusSettings.AutoFindStars = false;        // True if star list is automatically found from first image, or of user picks them
    autoFocusSettings.FunctionType = 0;          // function to fit HFD vs focuser position, 0 - parabola, 1 - ???
    autoFocusSettings.isDataFit = false;            // True if data has been fit sucessfully

    if (fptr != nullptr) {
        int i = 1;
        int ivalue;
        while (!feof(fptr)) {
            if (fgets(line, sizeof(line), fptr) == nullptr)
                break;
            switch (i) {
                case 1:  // offset from current focuser position to starting position
                    sscanf(line, "%d", &ivalue);
                    if (ivalue > 0) {
                        autoFocusSettings.startOffsetFromCurrent = ivalue;
                    }
                    i++;
                    break;
                case 2:  // offset from current focuser position to ending position
                    sscanf(line, "%d", &ivalue);
                    if (ivalue > 0) {
                        autoFocusSettings.endOffsetFromCurrent = ivalue;
                    }
                    i++;
                    break;
                case 3:  // # of image frames to average over per focus position
                    sscanf(line, "%d", &ivalue);
                    if ((ivalue > 0) && (ivalue < AF_MAX_FRAMES_PER_POINT)) {
                        autoFocusSettings.numFramesPerPosition = ivalue;
                    }
                    i++;
                    break;
                case 4:  // stepsize from focuser point to focuser point
                    sscanf(line, "%d", &ivalue);
                    if ((ivalue > 0) && (ivalue < MAX_FOCUS_STEP_SIZE)) {
                        autoFocusSettings.focuserInterval = ivalue;
                    }
                    i++;
                break;
            }
        }
        fclose(fptr);
    }

    // Setup/Initialize various data

    mainWindow->Observatory.SiteLatitude = SITE_LATITUDE;
    mainWindow->Observatory.SiteLongitude = SITE_LONGITUDE;
    strncpy(mainWindow->Observatory.SiteName,"Shoup Observatory", sizeof(mainWindow->Observatory.SiteName));
    mainWindow->Observatory.Open = false;
    mainWindow->Observatory.EnclosureType = 2;  // dome
    mainWindow->Observatory.Debug = 0;  // no debugging
    mainWindow->Observatory.DomeCountsPerDegreeCCW = mainWindow->Observatory.DomeCountsPerDegreeCW = 2.98;
    mainWindow->Observatory.DomeCurrentAzimuth = -999.0; // unknown
    mainWindow->Observatory.DomeHomeAzimuth = 0.0;  // in degrees
    mainWindow->Observatory.DomeParkAzimuth = 0.0;  // in degrees
    mainWindow->Observatory.DomeInitialized = false;
    mainWindow->Observatory.DomeLinked = false;  // dome not linked to scope
    mainWindow->Observatory.DomeSecondsPerDegreeCCW = 0.0;
    mainWindow->Observatory.DomeSecondsPerDegreeCW = 0.0;
    mainWindow->Observatory.HomeToOperateShutter = true;
    mainWindow->Observatory.ShutterPercentOpen = 0; // shutter not open;
    mainWindow->Observatory.ShutterOpenCloseTime = 100.0; // seconds
    strncpy(mainWindow->Observatory.FWPositions, "BVRIGHC", sizeof(mainWindow->Observatory.FWPositions));

    mainWindow->ScopeInfo.LastDECMoveWasNorth = true;
    mainWindow->ScopeInfo.LastRAMoveWasEast = true;

    DontUseFocuser = false;

    // Read in instrument selector settings

//    fptr = fopen(INSTRUMENTSELECTOR_SETTINGS_FILENAME, "r");
//    if (fptr == nullptr) {
//        mainWindow->instrumentController->ISSetPortPosition(0, 614);  // default CCD
//        mainWindow->instrumentController->ISSetPortPosition(1, 1006); // default Eye1
//        mainWindow->instrumentController->ISSetPortPosition(2, 1393); // default Spectro
//        mainWindow->instrumentController->ISSetPortPosition(3, 217);  // default Color
//        mainWindow->instrumentController->ISSetPortPosition(4, 1500); // default Park;
//    } else {
//        short p0, p1, p2, p3, p4;
//        int nItems = fscanf(fptr, "%hd %hd %hd %hd %hd", &p0, &p1, &p2, &p3, &p4);
//        if (nItems != 5) {
//            mainWindow->instrumentController->ISSetPortPosition(0, 614);  // default CCD
//            mainWindow->instrumentController->ISSetPortPosition(1, 1006); // default Eye1
//            mainWindow->instrumentController->ISSetPortPosition(2, 1393); // default Spectro
//            mainWindow->instrumentController->ISSetPortPosition(3, 217);  // default Color
//            mainWindow->instrumentController->ISSetPortPosition(4, 1500); // default Park;
//        } else {
//            mainWindow->instrumentController->ISSetPortPosition(0, p0);  // CCD
//            mainWindow->instrumentController->ISSetPortPosition(1, p1); // Eye1
//            mainWindow->instrumentController->ISSetPortPosition(2, p2); // Spectro
//            mainWindow->instrumentController->ISSetPortPosition(3, p3);  // Color
//            mainWindow->instrumentController->ISSetPortPosition(4, p4); // Park;
//        }
//        fclose(fptr);
//    }

    // Read in Focuser settings

    mainWindow->FocuserSettings.Installed = false;
    fptr = fopen(FOCUSER_SETTINGS_FILENAME, "r");

    mainWindow->FocuserSettings.currentPositionIndex = 0;
    if (fptr == nullptr) {

        mainWindow->FocuserSettings.TempCalSlope = 1.0;
        mainWindow->FocuserSettings.TempCalZeroPoint = 0.0;
        mainWindow->FocuserSettings.currentPosition = -9999;
        mainWindow->FocuserSettings.rawTemperature = -9999;
        mainWindow->FocuserSettings.Temperature = -9999;
        strncpy(mainWindow->FocuserSettings.FocusPositionNames[0], "Dummy Position", MAX_FOCUS_POSITION_NAME_LENGTH);
        mainWindow->FocuserSettings.FocusPositionValues[0] = 0;
        mainWindow->FocuserSettings.FocusPositionTemps[0] = -99.0;
        mainWindow->FocuserSettings.numFocusPositions = 1;

    } else {

        int i = 0;
        char line[80], *cptr;

        do {
            if (fgets(line, sizeof(line), fptr) == nullptr)  // Get line containing position & name, break if eof
                break;
            if ((cptr = strchr(line, '\n')) != nullptr)  // remove any newline char
                *cptr = 0;
            int nItems = sscanf(line, "%d %lf", &mainWindow->FocuserSettings.FocusPositionValues[i],
                                &mainWindow->FocuserSettings.FocusPositionTemps[i]);
            if (nItems == 2) {
                cptr = strchr(line, ':');
                if (cptr == nullptr) {
                    mainWindow->StatusPrint("*** Warning - Format error in Focuser Settings file");
                    break;
                }
                strncpy(mainWindow->FocuserSettings.FocusPositionNames[i], ++cptr, MAX_FOCUS_POSITION_NAME_LENGTH);
                i++;
                if (i >= MAX_NUM_FOCUS_POSITIONS)
                    break;
            } else
                break;
        } while (! feof(fptr));
        mainWindow->FocuserSettings.numFocusPositions = i;
        fclose(fptr);
    }

    // Read in AC Outlet settings

        // Default settings if error occurs

    mainWindow->SetACOutletName(1, "Mount/Scope");
    mainWindow->SetACOutletName(2, "SBIG CCD");
    mainWindow->SetACOutletName(3, "Mount");
    mainWindow->SetACOutletName(4, "Starlight CCD");
    mainWindow->SetACOutletName(5, "Flat Lights");
    mainWindow->SetACOutletName(6, "Dome Lights");

    fptr = fopen(ACOUTLET_SETTINGS_FILENAME, "r");
    if (fptr != nullptr) {
        for (int i=0; i<NUM_AC_OUTLETS; i++) {
            if (fgets(line, sizeof(line), fptr) == nullptr) break;
            char *ch = strchr(line, '\n');
            *ch = 0;  // take out new line
            mainWindow->SetACOutletName(i+1, line);
        }
        fclose(fptr);
    }

    // Read in Instrument Selector settings

        // Default settings if error occurs

    mainWindow->SetISPortName(1, "Eyepiece");
    mainWindow->SetISPortName(2, "B/W CCD");
    mainWindow->SetISPortName(3, "Color CCD");
    mainWindow->SetISPortName(4, "Spectro");

    fptr = fopen(INSTRUMENTSELECTOR_SETTINGS_FILENAME, "r");
    if (fptr != nullptr) {
        for (int i=0; i<NUM_IS_PORTS; i++) {
            if (fgets(line, sizeof(line), fptr) == nullptr) break;
            char *ch = strchr(line, '\n');
            *ch = 0;  // take out new line
            mainWindow->SetISPortName(i+1, line);
        }
        fclose(fptr);
    }

    // Startup indi server (I put this into .bashrc)

//    QProcess process;
//    QProcess::ProcessState state;
//    QStringList drivers;
//    drivers.append("indi_paramount_telescope");
//    process.start("indiserver", drivers);
////    process.start("indiserver", QStringList() <<
////                                    " indi_paramount_telescope" );
////                  " indi_ddw_dome"
////                  " indi_esatto_focus");
//    do {
//        state = process.state();
////        QThread::usleep(200000); // Let script startup.
//        usleep(200000);
//        if (state == QProcess::ProcessState::Starting)
//            printf("*** DEBUG - indiserver in starting state\n");
//        if (state == QProcess::ProcessState::NotRunning)
//            printf("*** DEBUG - indiserver in NotRuning state\n");
//        if (state == QProcess::ProcessState::Running)
//            printf("*** DEBUG - indiserver in runninging state\n");
//    } while (state != QProcess::ProcessState::Running);

//    QThread::usleep(2000000); // Let script startup.

    if (indiClient == nullptr) {
        indiClient = new IndiClient();
    }
    indiClient->setServer("localhost", 7624);

    indiClient->watchDevice(INDI_FOCUSER_NAME);
    indiClient->watchDevice(INDI_DOME_NAME);
    indiClient->watchDevice(INDI_MOUNT_NAME);

    indiClient->connectServer();

    DontUpdate = false;
    mainWindow->show();

    /* Init the object list */

    ObjectListHead = nullptr;
    InitObjectList(OBJECT_LIST_FILE_NAME);
//    strncpy(objectListFileName, OBJECT_LIST_FILE_NAME, sizeof(objectListFileName));

    /* Init image orientation */

    if (setImageOrientationDialog == nullptr)
        setImageOrientationDialog = new SetImageOrientatoinDialog();

    setImageOrientationDialog->SetRadioButtons(ORIENTATION_LEFT, ORIENTATION_DOWN); // Default, set North left and East down?

    return a.exec();
}
