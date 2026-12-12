
#include "defines.h"
#include "types.h"
#include "externs.h"
#include "astrocalcs.h"

/* globals */

MainWindow *mainWindow;

IndiClient *indiClient;

CurrentImageWindow *currentImageWindow;
AstrometryWindow *astrometryWindow;
SpectraImageWindow *spectraImageWindow;
ProgressDialog *progressDialog;
GuidingProgressDialog *guidingProgressDialog;
PickAlignStarDialog *pickAlignStarDialog;
PhotometryPlotWindow *photometryPlotWindow;
DataPlotWindow *dataPlotWindow;
DefineListDialog *defineListDialog;
PhotometrySettingsDialog *photometrySettingsDialog;
OpenCalibrateDialog *openCalibrateDialog;
AAVSOPhotoDialog *aavsoPhotoDialog;
ObjectListDialog *objectListDialog;
InitializeAstrometryDialog *initializeAstrometryDialog;
SingleSettingsDialog *singleSettingsDialog;
CameraSettingsDialog *cameraSettingsDialog;
BiasFrameSettingsDialog *biasFrameSettingsDialog;
DarkFrameSettingsDialog *darkFrameSettingsDialog;
FlatFrameDialog *flatFrameDialog;
SeriesSettingsDialog *seriesSettingsDialog;
SpectraObjectDialog *spectraObjectDialog;
SpectraCalDialog *spectraCalDialog;
HistogramPlotWindow *histogramPlotWindow;
ObservatorySettingsDialog *observatorySettingsDialog;
GetGraphRangeDialog *getGraphRangeDialog;
EditACOutletNamesDialog *editACOutletNamesDialog;
EditInstrumentSelectorPortsDialog *editInstrumentSelectorPortsDialog;
AdjustFocuserDialog *adjustFocuserDialog;
YesNoDialog *yesNoDialog;
SpectraSettingsDialog *spectraSettingsDialog;
QueryiDialog *queryIDialog;
QueryRDialog *queryRDialog;
QuerySDialog *querySDialog;
PhotometryTransformsDialog *photometryTransformsDialog;
SlewScopeDialog *slewScopeDialog;
CorrectImageFilesDialog *correctImageFilesDialog;
AutoFocusCalDialog *autoFocusCalDialog;
AutoFocusSettingsDialog *autoFocusSettingsDialog;
OkayDialog *okayDialog;
CalibrateImagesDialog *calibrateImagesDialog;
SortImagesDialog *sortImagesDialog;
AnalyzeFocusDataDialog *analyzeFocusDataDialog;
StandardFieldParmsDialog *standardFieldParmsDialog;
CalibrateInstrumentSelectorDialog *calibrateInstrumentSelector;
SetImageOrientatoinDialog *setImageOrientationDialog;
AstroCalcs astroCalcs;

bool GlobalDebug=false;

bool DoUpdate=false;
bool DontUseFocuser;
PIXCELL *pixpointer;
double FitPSFfwhm;
double FitPSFmax;
double FitPSFx;
double FitPSFy;

OBJNODE *ObjectListHead;
char objectListFileName[160];
CCD ImagingCCD;
CCD SpectroCCD;
CCD TrackingCCD;
CCD *ccd=&ImagingCCD;
CCDSETTINGS ccdSettings;
int MessageBoxAnswer = NOANSWER;
int OverWriteDialogAnswer=NOANSWER;
//void (*queryr_dialog_ok_function)(CCD *ccd, int *status);
double queryr_dialog_answer;
void *dummy;
char CurrentImageFileName[160];
SCOPE ScopeList[5];
int fitFunctionType;

int dataIsReady = false;
//int input_tag = 0;

char filterSet[NUMFILTERS] = {'B','V','R','I','*','*','*'};
bool DontAskSaveImage=false;
int DontShowImageProgress;
int DontShowGuidingProgress;
bool ImagingShutterClosed=true;
int ImageInProgress=false;
int ExitMenuItemClicked=false;
bool CurrentImageWindowCloseButtonClicked=false;
bool AstrometryWindowCloseButtonClicked=false;
bool SettingISCheckBoxBySoftware;


int DownLoadCancel=false;
int ObjectListEditable=false;
int CancelSetAlignStar;
int CancelCurrentAcquire=false;
int CancelCurrentGuidingAcquire=false;
int AlignStarFound;
int ImagingDownloadInProgress=false;
int queueID = -1;
double ScopeRA=0.0;
double ScopeDEC=0.0;
int GetScopeRADEC=true;

AUTOFOCUSSETTINGS autoFocusSettings;
BIASFRAMESETTINGS biasFrameSettings;
BIASFRAMESETTINGS biasFrameSettings_Save;
DARKFRAMESETTINGS darkFrameSettings;
DARKFRAMESETTINGS darkFrameSettings_Save;
FLATFRAMESETTINGS flatFrameSettings;
FLATFRAMESETTINGS flatFrameSettings_Save;
GUIDINGSLITSETTINGS GuidingSlitSettings;
GUIDINGSLITSETTINGS GuidingSlitSettings_save;
SPECTRACALFRAMESETTINGS spectraCalFrameSettings;
SPECTRACALFRAMESETTINGS spectraCalFrameSettings_save;
SPECTRASERIESSETTINGS spectraSeriesSettings;
SPECTRASERIESSETTINGS spectrSeriesFrameSettings_save;
OBSSETTINGS ObsSettings;
OBSSETTINGS ObsSettings_Save;
PHOTOMETRYSETTINGS photometrySettings;
PLATESOLU plateSolution;
PLATESOLU plateSolution_save;
PLATESTARS plateStars;
REFSTARS refStars;
SERIESSETTINGS seriesSettings;
SERIESSETTINGS seriesSettings_Save;
SINGLESETTINGS singleSettings;
SINGLESETTINGS singleSettings_Save;
SINGLESETTINGS guideImageSettings;
SINGLESETTINGS guideImageSettings_Save;
STACKSETTINGS stackSettings;
STACKSETTINGS stackSettings_Save;
SPECTRASETTINGS spectraSettings;
SPECTRADATA spectraData;

bool UserStopBatch=false;
bool DontUpdate=false;
bool StartSeriesASAP=false;
bool PauseSeries=false;
bool StopSeries=false;
bool SeriesStarted=false;
bool PleaseStartSeries=false;
char binningString[3][4]={"1x1","2x2","3x3"};

FLATNODE *FlatFrameHead=nullptr;
STAR *CurrentStarList=nullptr;
STAR *CurrentStarListSave=nullptr;
STAR *baseStarList=nullptr;
bool CurrentStarListDefined=false;
bool DoingAstrometry=false;
short MapFilterToIndex[26];
char lastDirUsed[MAX_DIR_CHARS];
STANDARDFIELD *standardFieldHead=nullptr;

wcsprm currentWCS;
