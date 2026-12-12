#ifndef DOROUTINES_H
#define DOROUTINES_H

#pragma once

//#include <string.h>
//#include <stdlib.h>
//#include <stdio.h>
//#include <errno.h>
//#include <math.h>

//#include <time.h>
//#include "longnam.h"
//#include "fitsio.h"
#include "defines.h"
#include "types.h"
#include "sbigudrv.h"

// prototypes

// SBIG camera interface routines

int pCam_CFWCommand(CFWParams *cfwp, CFWResults *cfwr);
int pCam_EndExposure(EndExposureParams *parms);
int pCam_EstablishLink(char *device);
int pCam_GetCCDInfo(GetCCDInfoParams *parms, void *results);
int pCam_GetCCDTemperature(double *ccdTemp);
int pCam_GetStatus(void);
void pCam_GetStatusString(char *text);
int pCam_QueryCommandStatus(QueryCommandStatusParams *parms,
                QueryCommandStatusResults *results);
int pCam_QueryTemperatureStatus(MY_LOGICAL *enabled, double *ccd_temp,
                double *air_temp, double *setpointTemp,
                double *percentTE);
int pCam_ReadoutLine(ReadoutLineParams *parms,
             unsigned short *results);
int pCam_SetTemperatureRegulation(MY_LOGICAL enable,
                  double setpoint);
int pCam_StartExposure(StartExposureParams2 *parms);
int pCam_Unlink(void);


    // These routines are because you can't have circular header files

bool AcquireGuideFrame(CCD *ccd, SINGLESETTINGS *settings);
bool AddObject(OBJECT *obj);
bool AddStar(STAR **starList, STAR *sptr);
void AddToPhotPlot(int starNum, STAR *sptr, char *UT, double HJD, char filter);
bool AdjustListStars(IMAGE *Image, STAR **starList, bool *retry, int whichWindow);
void Anomaly(double MA, double S, double *NU, double *EA);
void ast_coord(double ao, double bo, double ap, double bp, double a1,
           double b1, double *a2, double *b2);
void AutoBumpScope(STAR *starList);
bool AutoDefineStarList(IMAGE *image, STAR *starList, PHOTOMETRYSETTINGS *settings);
bool autoGuider(void);
bool BumpScope(double delra, double deldec);
bool CalcAveStdDev(double *data, int numPts, double *ave, double *stddev);
void CalcObsParms(double *AirMass, double *JD, double *HJD,
          OBJECT *objectInfo, OBSSETTINGS *ObsSettings,
          char *UTBuffer, char *UTDBuffer, double exposure);
bool CalibrateSlitEnd(int *x, int *y);
//void CircleStar(System::Windows::Forms::PictureBox^ pictureBox, double x, double y);
void ClearMarkStarList(void);
void clearListStars(STAR **starList);
bool ComputePlateSolution();
bool ComputeZeroAirmassMags(INSTRUMENTSTAR *instrumentStarHead, AIRMASS *airMassCoeffs);
bool ComputeZeroAirmassMagsDiff(DIFFPHOTSET *setPtr, AIRMASS *airMassCoeffs);
void ConvertJDtoHJD(double ra, double dec, double jd, double *lt, double *hjd);
void ConvertRAtoHMS(double ra, int *hours, int *mins, double *secs);
double ConvertRAString(char *string);
double ConvertDECString(char *string);
void ConvertDECtoDMS(double dec, int *degs, int *mins, double *secs);
void ConvertDMStoDEC(int degs, int mins, double secs, double *dec);
void ConvertHMStoRA(int hours, int mins, double secs, double *ra);
void ConvertHMStoUT(int hours, int mins, double secs, double *ut);
void DecimalDay(int day, int hour, int minute, int second, int sec100, double *DecDay);
int  decrementRunMainIterationTimer(void *data);
bool DeleteObject(char *name);
void DeleteStar(STAR **starList);
void DisplayPSF(PIXCELL *PixList, double fitMax, double fitFWHM);
bool doAutoFocusing(AUTOFOCUSSETTINGS *settings);
bool doAutoFocusingCalibrationRun(AUTOFOCUSSETTINGS *settings);
bool doFocuserConnect();
bool doFocuserDisconnect();
bool doFocuserIsConnected();
bool doFocuserGetPosition(int *position);
bool doFocuserGetTemperature(double *temperature);
bool doFocuserMoveAbs(int position);
bool doFocuserIsMoving();
bool doFocuserSyncPosition(int position);
void DoBiasFrameSeries(void);
void doCenterStar(void);
void DoSpectraCalFrameSeries();
bool DoCalibrations(char *BiasDir, int BiasOption, char *DarkDir, int DarkOption, char *FlatDir, int FlatOption, CCD *ccd);
bool doCopyStarList(STAR **newList, STAR *oldList);
void DoDarkFrameSeries(void);
bool DoDomeFunction(int function, int *value);
bool DoDomeFunctionDDW(int function, int *value, bool state);
void doFilterWheel(CCD *ccd, int function, int *status, int *Position);
void doFinish(CCD *ccd, int *status);
void DoFlatFrameSeries(void);
bool doHalfFluxDiameter(IMAGE *Image, STAR *star);
void doLinkToCamera(CCD *ccd, int *status);
void DoMainEvents(void);
bool doPhotometry(IMAGE *Image, short Window, bool JustPSF, STAR *star);
void DoPhotPlot(DIFFPHOT *List);
bool doPlateSolutionAstrometryNet();
double doPolyFit(double *xData, double *yData, double *yErr, int numPts, double *parms, int order);
void doSetTempOffCamera(CCD *ccd);
bool doSetTempOnCamera(CCD *ccd, double f);
void doShowStatus(CCD *ccd, int *status);
double doSplineFit(double *xData, double *yData, double *yErr, int numPts, double *ySmooth);
void doUnlinkToCamera(CCD *ccd, int *status);
void doUpdatePlateSolution();
void EndCCDExposure(CCD *ccd, StartExposureParams2 *expose);
bool Equatorial2Pixel(double ra, double dec, double *x, double *y);
bool establish_link(CCD *ccd, int Open);
bool ExposeSingleFrame(int whichWindow);
bool ExposeSeriesFrames(void);
bool ExposeSpectraSeriesFrames(void);
void fcn( int *NPar, double *grad, double *fval, double *FitParms,
      int *iflag, double (*futil)(double[] ) );
bool findAlignStar(FRAME *frame, double starX, double starY,
          int *offsetX, int *offsetY);
bool FindStar(FRAME *frame, int x1, int y1, int x2, int y2, STAR *star);
bool FitPSF(PIXCELL *PixList, double *fitMax, double *fitFWHM,
       double *fitX, double *fitY, double *ChiSq);
void flattenFrame(FRAME *light, FRAME *flat);
void freeImageBuffers(CCD *ccd);
void freepix(PIXCELL *PixList);
void funcs(double x, double y, double a[4], double *zmod, double dzda[4]);
bool gaussj(double a[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], double b[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], int size);
double gaussian2D(double fitMax, double fitFWHM, double r);
double gaussian1D(double fitMax, double fitFWHM, double mu, double x);
//bool GetAFolder(const char *description, char *folder);
double GetAveFWHM(double starX, double starY);
void GetCCDFrameSettings(CCD *ccd, int *x, int *y, int *w, int *h, int b);
bool get_ccd_info(CCD *ccd);
bool GetCCDTemperature(CCD *ccd, double *ccd_temp);
bool GetImage(CCD *ccd, StartReadoutParams *readout, bool Light, unsigned short *image_data);
bool GetObjectInfo(const char *objectName, OBJECT *objectInfo);
bool GetOrionFWPosition(int *position);
void GetPhotometrySettings(void);
void GetPhotometrySettingsDialogValues(void);
bool GetRefStarsFromUSNOB1(double MinRA, double MaxRA, double MinDEC, double MaxDEC, double MaxMag, REFSTARS *refStars);
bool GetScopePosition(double *ScopeRA, double *ScopeDEC, double *ScopeAZ, double *ScopeALT);
double HWHMPix(PIXCELL *PixList);
int imedian(int *data, int num);
bool  InitObjectList(const char *fileName);
double JulDay(int IDay, double RFrac, int IMon, int IYear);
void JulianDay(int year, int month, int day, int hour, int minute, int second, int sec100, double *jd);
bool loadDiffInstrumentMags(DIFFPHOTSET *setPtr);
void loadImageAstrometry(unsigned short *sp, int x, int y, int w, int h, int binning);
void loadImageFocusing(unsigned short *frame, int width, int height);
void loadImageImaging(unsigned short *frame, int width, int height);
void loadImageTracking(unsigned short *frame, int width, int height);
void loadImageSpectra(unsigned short *frame, int width, int height);
void loadImageFocusing(unsigned short *frame, int width, int height);
bool loadInstrumentMags(INSTRUMENTSTAR **instrumentStarHead);
bool loadPlateSolution(char *fileName);
bool loadRefChartAstrometry(IMAGE *image);
bool loadTransforms(TRANSCOEFF *transCoeff, AIRMASS *airMassCoeffs);
STANDARDSTAR *loadAAVSOFieldStarsByName(char *fieldName, int fieldType);
double LocalSiderealTime(double JD, double longitude);
void lmst(double julian_date, double *lst);
//void MainTimerCallback(QObject *dummy);
//void MarkStar(System::Windows::Forms::PictureBox^ pictureBox, double x, double y);
bool MeasureFocusingHFD(FRAME *light, double *hfd, double *x, double *y, double *peak, int whichProcess);
bool measureListStars(IMAGE *Image, STAR *list);
int MessageBox(const char *prompt, int buttons, bool Modal);
bool mrqmin(double x[], double y[], double z[], double sig[], int ndata,
        double a[MAX_NUM_FIT_PARMS], double covar[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], double alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS],
        double *chisq, double *alambda, int numParms);
void mrqcof(double x[], double y[], double z[], double sig[], int ndata,
        double a[MAX_NUM_FIT_PARMS], double alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], double beta[MAX_NUM_FIT_PARMS], double *chisq, int numParms);
bool  query(char *prompt);
//bool  QueryCCDExposureStatus(CCD *ccd, StartExposureParams2 *expose);
bool queryi(char *prefix, int *answer, char *suffix, int Min, int Max);
void queryr(char *prefix, double *answer, char *suffix, double Min, double Max);
void querys(char *prompt, char *answer, int length);
bool QueryCCDTemperatureStatus(CCD *ccd, bool *enabled, double *ccdTemp, double *airTemp, double *setPointTemp, double *percentTE);
bool Pixel2Equatorial(double x, double y, double *ra, double *dec);
void print_stats(unsigned short *b, int w, int h);
void putpix(double val, double x, double y, double r, PIXCELL *(*PixList));
void putpixval(double val, double rawval, double x, double y, double r, PIXCELL *(*PixList));
bool readBias(char *Dir, IMAGE *Image, int forFrame);
bool readDark(char *dir, DARK_FRAME_METHODS method, IMAGE *Image);
bool readFlat(char *Dir, CCD *ccd);
bool readLight(char *fileName, IMAGE *Image);
void RefreshCurrentImageWindow(void);
void RefreshPhotometryPlotWindow(void);
void RefreshPhotometySettingsDialog(void);
void removeHotPixels(FRAME *light);
void RunMainIteration(double seconds);
bool SendOSUrobMessage(char Command, int *IntParms, double *DoubleParms);
bool setAlignStar(double *starX, double *starY);
bool SetOrionFWPosition(int position);
bool SetCFW6APosition(int position);
bool SetObjectInfo(char *objectName, OBJECT *objectInfo);
void SetScopePositionPolling(bool On);
void SetImageScrollAreaSize(int whichWindow, int width, int height);
bool SetupStandardFields(const char *fileName);
void ShowDefineListDialog(void);
void ShowFitsError(void);
void ShowGuidingProgress(const char *Label, int percent);
void ShowPhotometrySettingsDialog(void);
void SetPhotometrySettingsDialogValues(void);
void ShowObjectListDialog(void);
void ShowAstrometryWindow(void);
void ShowImageProgress(const char *Label, int percent);
void ShowInitializeAstrometryDialog(void);
void ShowUpdateMX916Keywords(void);
void sla_FITXY(int ITYPE, int NP, double XYE[2][100], double XYM[2][100],
               double COEFFS[6], int *J);
void sla_DMAT(int N, double A[4][4], double Y[4], double *D, int *JF, int IW[4]);
void sla_DMXV(double DM[4][4], double VA[3], double VB[3]);
bool slitGuider(void *data);
bool snap_callback(double percent);
bool snapImaging(CCD *ccd, StartExposureParams2 *expose, StartReadoutParams *readout,
         IMAGE *image);
//bool snapTracking(CCD *ccd, StartExposureParams2 *expose, StartReadoutParams *readout,
//		  IMAGE *image);
int  StandardStarsToStarList(STANDARDSTAR *standardList, STAR **starList);
bool StartExposure(CCD *ccd, StartExposureParams2 *expose, StartReadoutParams *readout);
void stripTrailingBlanks(char *string);
void sumFrames(IMAGE *Image, IMAGE *workingImage, int offsetX, int offsetY);
void Sun(double JD, double *SunLong, double *RSN);
bool TransformToStandard(INSTRUMENTSTAR *instrumentStarHead, AIRMASS *airMass, TRANSCOEFF *transCoeffs);
bool updateImageDisplay(void *dummy);
void updateStatusInfo(void);
bool updateListStars(IMAGE *Image, STAR *list);
bool UpdatePlateSolution(CCD *ccd, double *meanErr);
void usleep(int usecs);
void UpdateImage(void);
void UpdateGuideImage(void);
void UpdateSpectraImage(void);
void UpdateSeriesSettings(void);
void UpdateDarkFrameSettings(void);
void UpdateFlatFrameSettings(void);
void UpdateStackSettings(void);
void writeFITS(IMAGE *Image, int WhichFrame, const char *FileName, const char *Object);
void WriteObjectList(void);
bool writePhotometryRecord(FILE *fptr, STAR *sPtr, IMAGE *iPtr, PHOTOMETRY_RECORD_TYPE type);
void WriteStatus(char *text);
void writeTransformedPhotometry(INSTRUMENTSTAR *instrumentStarHead, PHOTOMETRY_RECORD_TYPE type);
void WriteCCDAUTOPhotometry(INSTRUMENTSTAR *instrumentStarHead);
void WriteAAVSOPhotometry(INSTRUMENTSTAR *instrumentStarHead);

#endif // DOROUTINES_H
