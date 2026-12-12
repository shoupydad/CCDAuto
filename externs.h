#ifndef EXTERNS_H
#define EXTERNS_H

//#include "wcslib/wcslib.h"
#include "currentimagewindow.h"
#include "astrometrywindow.h"
#include "progressdialog.h"
#include "guidingprogressdialog.h"
#include "queryrdialog.h"
#include "pickalignstardialog.h"
#include "photometryplotwindow.h"
#include "dataplotwindow.h"
#include "photometrysettingsdialog.h"
#include "opencalibratedialog.h"
#include "definelistdialog.h"
#include "aavsophotodialog.h"
#include "objectlistdialog.h"
#include "initializeastrometrydialog.h"
#include "singlesettingsdialog.h"
#include "camerasettingsdialog.h"
#include "biasframesettingsdialog.h"
#include "darkframesettingsdialog.h"
#include "flatframedialog.h"
#include "seriessettingsdialog.h"
#include "spectracaldialog.h"
#include "opencalibratedialog.h"
#include "histogramplotwindow.h"
#include "observatorysettingsdialog.h"
#include "types.h"
#include "getgraphrangedialog.h"
#include "editacoutletnamesdialog.h"
#include "editinstrumentselectorportsdialog.h"
#include "adjustfocuserdialog.h"
#include "yesnodialog.h"
#include "spectraimagewindow.h"
#include "spectrasettingsdialog.h"
#include "querysdialog.h"
#include "photometrytransformsdialog.h"
#include "astrocalcs.h"
#include "slewscopedialog.h"
#include "correctimagefilesdialog.h"
#include "autofocuscaldialog.h"
#include "autofocussettingsdialog.h"
#include "queryidialog.h"
#include "okaydialog.h"
#include "calibrateimagesdialog.h"
#include "sortimagesdialog.h"
#include "analyzefocusdatadialog.h"
#include "standardfieldparmsdialog.h"
#include "calibrateinstrumentselectordialog.h"
#include "indiclient.h"
#include "setimageorientatoindialog.h"
#include "spectraobjectdialog.h"

/* externs */

extern IndiClient *indiClient;

extern SeriesSettingsDialog *seriesSettingsDialog;
extern CurrentImageWindow *currentImageWindow;
extern AstrometryWindow *astrometryWindow;
extern SpectraImageWindow *spectraImageWindow;
extern ProgressDialog *progressDialog;
extern GuidingProgressDialog *guidingProgressDialog;
extern PickAlignStarDialog *pickAlignStarDialog;
extern PhotometryPlotWindow *photometryPlotWindow;
extern DataPlotWindow *dataPlotWindow;
extern DefineListDialog *defineListDialog;
extern PhotometrySettingsDialog *photometrySettingsDialog;
extern OpenCalibrateDialog *openCalibrateDialog;
extern AAVSOPhotoDialog *aavsoPhotoDialog;
extern ObjectListDialog *objectListDialog;
extern InitializeAstrometryDialog *initializeAstrometryDialog;
extern SingleSettingsDialog *singleSettingsDialog;
extern CameraSettingsDialog *cameraSettingsDialog;
extern BiasFrameSettingsDialog *biasFrameSettingsDialog;
extern DarkFrameSettingsDialog *darkFrameSettingsDialog;
extern FlatFrameDialog *flatFrameDialog;
extern SpectraCalDialog *spectraCalDialog;
extern HistogramPlotWindow *histogramPlotWindow;
extern ObservatorySettingsDialog *observatorySettingsDialog;
extern GetGraphRangeDialog *getGraphRangeDialog;
extern EditACOutletNamesDialog *editACOutletNamesDialog;
extern EditInstrumentSelectorPortsDialog *editInstrumentSelectorPortsDialog;
extern AdjustFocuserDialog *adjustFocuserDialog;
extern YesNoDialog *yesNoDialog;
extern SpectraSettingsDialog *spectraSettingsDialog;
extern QueryiDialog *queryIDialog;
extern QueryRDialog *queryRDialog;
extern QuerySDialog *querySDialog;
extern PhotometryTransformsDialog *photometryTransformsDialog;
extern SlewScopeDialog *slewScopeDialog;
extern CorrectImageFilesDialog *correctImageFilesDialog;
extern AutoFocusCalDialog *autoFocusCalDialog;
extern AutoFocusSettingsDialog *autoFocusSettingsDialog;
extern OkayDialog *okayDialog;
extern CalibrateImagesDialog *calibrateImagesDialog;
extern SortImagesDialog *sortImagesDialog;
extern AnalyzeFocusDataDialog *analyzeFocusDataDialog;
extern StandardFieldParmsDialog *standardFieldParmsDialog;
extern CalibrateInstrumentSelectorDialog *calibrateInstrumentSelector;
extern SetImageOrientatoinDialog *setImageOrientationDialog;
extern SpectraObjectDialog *spectraObjectDialog;

extern AstroCalcs astroCalcs;

extern bool GlobalDebug;
extern bool DoUpdate;
extern bool DontUseFocuser;
extern PIXCELL *pixpointer;
extern double FitPSFfwhm;
extern double FitPSFmax;
extern double FitPSFx;
extern double FitPSFy;
extern char filterSet[NUMFILTERS];
extern OBJNODE *ObjectListHead;
extern char objectListFileName[160];
extern CCD ImagingCCD;
extern CCD SpectroCCD;
extern CCD TrackingCCD;
extern CCD *ccd;
extern CCDSETTINGS ccdSettings;
extern int MessageBoxAnswer;
extern int OverWriteDialogAnswer;
extern double queryr_dialog_answer;
extern void *dummy;
extern int dataIsReady;
extern int ImageInProgress;
extern int ExitMenuItemClicked;
extern bool CurrentImageWindowCloseButtonClicked;
extern bool AstrometryWindowCloseButtonClicked;
extern char CurrentImageFileName[160];
extern SCOPE ScopeList[MAX_NUM_SCOPES];
extern int fitFunctionType;

extern int DownLoadCancel;
extern int ObjectListEditable;
extern int CancelSetAlignStar;
extern int CancelCurrentAcquire;
extern int CancelCurrentGuidingAcquire;
extern int AlignStarFound;
extern int ImagingDownloadInProgress;
extern bool ImagingShutterClosed;
extern bool DontAskSaveImage;
extern int DontShowImageProgress;
extern int DontShowGuidingProgress;
extern int queueID;
extern double ScopeRA;
extern double ScopeDEC;
extern int GetScopeRADEC;
extern bool SettingISCheckBoxBySoftware;

extern AUTOFOCUSSETTINGS autoFocusSettings;
extern BIASFRAMESETTINGS biasFrameSettings;
extern BIASFRAMESETTINGS biasFrameSettings_Save;
extern DARKFRAMESETTINGS darkFrameSettings;
extern DARKFRAMESETTINGS darkFrameSettings_Save;
extern FLATFRAMESETTINGS flatFrameSettings;
extern FLATFRAMESETTINGS flatFrameSettings_Save;
extern GUIDINGSLITSETTINGS GuidingSlitSettings;
extern GUIDINGSLITSETTINGS GuidingSlitSettings_save;
extern SPECTRACALFRAMESETTINGS spectraCalFrameSettings;
extern SPECTRACALFRAMESETTINGS spectraCalFrameSettings_save;
extern SPECTRASERIESSETTINGS spectraSeriesSettings;
extern SPECTRASERIESSETTINGS spectraSeriesSettings_save;
extern OBSSETTINGS ObsSettings;
extern OBSSETTINGS ObsSettings_Save;
extern PHOTOMETRYSETTINGS photometrySettings;
extern PLATESOLU plateSolution;
extern PLATESOLU plateSolution_save;
extern PLATESTARS plateStars;
extern REFSTARS refStars;
extern SERIESSETTINGS seriesSettings;
extern SERIESSETTINGS seriesSettings_Save;
extern SINGLESETTINGS singleSettings;
extern SINGLESETTINGS singleSettings_Save;
extern SINGLESETTINGS guideImageSettings;
extern SINGLESETTINGS guideImageSettings_Save;
extern STACKSETTINGS stackSettings;
extern STACKSETTINGS stackSettings_Save;
extern SPECTRASETTINGS spectraSettings;

extern SPECTRADATA spectraData;

extern bool UserStopBatch;
extern bool DontUpdate;
extern bool StartSeriesASAP;
extern bool PauseSeries;
extern bool StopSeries;
extern bool SeriesStarted;
extern bool PleaseStartSeries;
extern char binningString[3][4];

extern FLATNODE *FlatFrameHead;
extern STAR *CurrentStarList;
extern STAR *CurrentStarListSave;
extern STAR *baseStarList;
extern bool CurrentStarListDefined;
extern bool DoingAstrometry;
extern short MapFilterToIndex[26];
extern char lastDirUsed[MAX_DIR_CHARS];
extern STANDARDFIELD *standardFieldHead;

extern wcsprm currentWCS;

#endif // EXTERNS_H
