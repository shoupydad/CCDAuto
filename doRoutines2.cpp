
//#include <queue.h>
#include <QMessageBox>
#include <QTime>
#include <QCoreApplication>
#include <QColor>
#include <QFileDialog>
#include <stdlib.h>
#include <time.h>
#include <fitsio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <gsl/gsl_fit.h>
#include <gsl/gsl_multifit.h>
#include <gsl/gsl_statistics.h>
#include <gsl/gsl_bspline.h>
#include <gsl/gsl_rng.h>
#include <QRandomGenerator>
#include <wcslib/wcslib.h>
#include "wcslib/wcs.h"
#include "defines.h"
#include "externs.h"
#include "mainwindow.h"
#include "currentimagewindow.h"
//#include "guideframewindow.h"
#include "progressdialog.h"
//#include "singlesettingsdialog.h"
//#include "seriessettingsdialog.h"
//#include "darkframesettingsdialog.h"
//#include "flatframedialog.h"
//#include "stacksettingsdialog.h"
//#include "okaydialog.h"
#include "yesnodialog.h"
#include "dataplotwindow.h"
#include "definelistdialog.h"
#include "photometrysettingsdialog.h"
#include "photometryplotwindow.h"
#include "objectlistdialog.h"
//#include "queryrdialog.h"
#include "astrometrywindow.h"
#include "initializeastrometrydialog.h"
#include "doroutines.h"
#include "aavsophotodialog.h"
//#include "ddwcontroller.h"

extern MainWindow *mainWindow;


bool doHalfFluxDiameter(IMAGE *Image, STAR *star) {

    FRAME *light;
    int imageMinX, imageMaxX, imageMinY, imageMaxY;
    int minX, maxX, minY, maxY, x, y, ipix, pixval;
    int numPixels, w, h;
    double r, val, medianSky, sigma;
    PIXCELL *PixList, *pptr, *prev, *next;
    char Message[500];

    // Debug values

    //    if (autoFocusCalDialog->Debugging) {
    //        double delF = autoFocusCalDialog->curFocusPosDebug-autoFocusCalDialog->centerFocusPosDebug;
    //        *HFD = 0.0001*delF*delF + 3.0 + QRandomGenerator::global()->generateDouble()/2.0;
    //        *starFlux = 100000.0;
    //        *skyFlux = 2000.0;
    //        return true;
    //    }

    // Default values

    star->hfd = -999.0;
    star->skyFlux = -999.0;
    star->flux = -999.0;

    // Get needed image parameters

    light = &Image->light_frame;
    h = Image->light_frame.h;
    w = Image->light_frame.w;
    imageMinX = Image->light_frame.x;
    imageMaxX = Image->light_frame.x + w;
    imageMinY = Image->light_frame.y;
    imageMaxY = Image->light_frame.y + h;

    // Get needed photometry parameters

    minX = int(star->x - photometrySettings.skyOuterRadius + 1);
    if (minX < imageMinX) minX = imageMinX;
    maxX = int(star->x+ photometrySettings.skyOuterRadius + 1);
    if (maxX > imageMaxX) maxX = imageMaxX;

    minY = int(star->y - photometrySettings.skyOuterRadius + 1);
    if (minY < imageMinY) minY = imageMinY;
    maxY = int(star->y + photometrySettings.skyOuterRadius + 1);
    if (maxY > imageMaxY) maxY = imageMaxY;

    // Find median sky pixel value (1st with no cuts)

    PixList = nullptr;
    numPixels = 0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            //ipix = (y-imageMinY) * w + (x-imageMinX);
            ipix = XYtoPixel(light,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
            pixval = light->frame[ipix];
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if ((r >= photometrySettings.skyInnerRadius) &&
                (r <= photometrySettings.skyOuterRadius)) {
                val = pixval;
                putpixval(val, 0.0, x, y, r, &PixList);
                numPixels++;
            }
        }
    }
    if (PixList == nullptr) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus...\n");
        freepix(PixList);
        return false;
    } else {
        pptr = PixList;
        ipix = 0;
        while ((pptr->next != nullptr) && (ipix < numPixels/2)) {
            pptr = pptr->next;
            ipix++;
        }
        medianSky = pptr->val;
    }

    // Find median sky pixel value (now with cuts)

    pptr = PixList;
    prev = nullptr;
    while (pptr != nullptr) {
        val = pptr->val;
        if (val > 0.0)
            sigma = sqrt(val);
        else
            sigma = 1.0;
        if (abs(val-medianSky)/sigma > photometrySettings.skySigmaCut) {
            if (prev == nullptr) {
                PixList = pptr->next;
                next = pptr->next;
            } else {
                prev->next = pptr->next;
                next = pptr->next;
            }
            free(pptr);
            numPixels--;
            pptr = next;
        } else {
            prev = pptr;
            pptr = pptr->next;
        }
    }
    if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus (after cuts)...\n");
        freepix(PixList);
        return false;
    } else {
        pptr = PixList;
        if (pptr == nullptr) {
            sprintf(Message, "*** Warning - PixList in doHalfFluxDiameters is null\n");
            mainWindow->StatusPrint(Message);
            return false;
        }
        ipix =0;
        while ((pptr->next != nullptr) && (ipix < numPixels/2)) {
            pptr = pptr->next;
            ipix++;
        }
        if (pptr != nullptr)
            medianSky = pptr->val;
        else
            medianSky = 0;
    }
    freepix(PixList);
    PixList = nullptr;

    // Find star flux & setup pixel list for half flux diameter

    numPixels = 0;
    star->flux = 0.0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y); // Changed to macro (doRoutines.h) ALS - 04-03-09
            pixval = light->frame[ipix];
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            putpix(double(pixval), double(x), double(y), r, &PixList);
            if (r <= photometrySettings.aperatureRadius) {
                star->flux += pixval;
                numPixels++;
            }
        }
    }

    // compute sky flux inside star aperature

    star->skyFlux = medianSky * numPixels;

    // Subtract sky flux from star

    star->flux -= star->skyFlux;
    if (star->flux <= 0.0) {
        sprintf(Message, "*** WARNING - star flux (%lf) <= 0.0 in photometry...\n", star->flux);
        mainWindow->StatusPrint(Message);
        freepix(PixList);
        return false;
    }

    // Finally, compute the distance from the center where we get half the starFlux

    double halfStarFlux = 0.0;
    int numPixsHalfFlux = 0;

    bool gotHalf = false;
    numPixsHalfFlux = 0;
    halfStarFlux = 0.0;
    pptr = PixList;
    while (pptr != nullptr) {
        pixval = pptr->val;
        halfStarFlux += pixval;
        numPixsHalfFlux++;
        gotHalf = (halfStarFlux-(medianSky*numPixsHalfFlux)) >= star->flux/2.0;
        if (gotHalf) break;
        pptr = pptr->next;
    }
    freepix(PixList);
    PixList = nullptr;

    if (gotHalf)
        star->hfd = pptr->r * 2.0;

    return true;
}

bool doPhotometry(IMAGE *Image, short Window, bool JustPSF, STAR *star) {

    FRAME *light, *dark;
    //    unsigned int rx, ry;
    int imageMinX, imageMaxX, imageMinY, imageMaxY;
    int minX, maxX, minY, maxY, x, y, ipix, pixval, centerVal;
    int numPixels, w, h, ntries, hours, degs, mins;
    double r, val, medianSky, sigma, error, fitFlux, fitFWHM, fitSigma, fitX, fitY, ChiSq, rmin, secs;
    double medianSkyRaw, StarFluxRaw, SkyFluxRaw, rawval;
    char buffer[80];
    PIXCELL *PixList, *pptr, *prev, *next;
    double bestFlux, bestFWHM, bestX, bestY, bestChiSq;
    char Message[500];

    // Default values

    fitX = fitY = fitFWHM = 0.0;

    // Get needed image parameters

    light = &Image->light_frame;
    dark  = &Image->dark_frame;
    h = Image->light_frame.h;
    w = Image->light_frame.w;
    imageMinX = Image->light_frame.x;
    imageMaxX = Image->light_frame.x + w;
    imageMinY = Image->light_frame.y;
    imageMaxY = Image->light_frame.y + h;

    // Get needed photometry parameters

    minX = int(star->x - photometrySettings.skyOuterRadius + 1);
    if (minX < imageMinX) minX = imageMinX;
    maxX = int(star->x + photometrySettings.skyOuterRadius + 1);
    if (maxX > imageMaxX) maxX = imageMaxX;

    minY = int(star->y - photometrySettings.skyOuterRadius + 1);
    if (minY < imageMinY) minY = imageMinY;
    maxY = int(star->y + photometrySettings.skyOuterRadius + 1);
    if (maxY > imageMaxY) maxY = imageMaxY;

    // Find median sky pixel value (1st with no cuts)

    PixList = nullptr;
    numPixels = 0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y);
            pixval = light->frame[ipix];
            rawval = 0;
            if (dark->frame != nullptr)
                rawval = dark->frame[ipix];
            if ((rawval > 0) && (rawval < 32767))
                rawval += pixval;
            else
                rawval = pixval + 1400+ccd->Image.light_frame.exposure*0.1; // guesstimate of dark+bias
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if ((r >= photometrySettings.skyInnerRadius) &&
                (r <= photometrySettings.skyOuterRadius)) {
                val = pixval;
                putpixval(val, rawval, x, y, r, &PixList);
                numPixels++;
            }
        }
    }
    if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus...\n");
        return false;
    } else {
        pptr = PixList;
        for (ipix=0; ipix<(numPixels/2); ipix++) {
            pptr = pptr->next;
        }
        medianSky = pptr->val;
    }

    // Find median sky pixel value (now with cuts)

    pptr = PixList;
    prev = nullptr;
    while (pptr != nullptr) {
        val = pptr->val;
        if (val > 0.0)
            sigma = sqrt(val);
        else
            sigma = 1.0;
        if (abs(val-medianSky)/sigma > photometrySettings.skySigmaCut) {
            if (prev == nullptr) {
                PixList = pptr->next;
                next = pptr->next;
            } else {
                prev->next = pptr->next;
                next = pptr->next;
            }
            free(pptr);
            numPixels--;
            pptr = next;
        } else {
            prev = pptr;
            pptr = pptr->next;
        }
    }
    if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in sky annulus (after cuts)...\n");
        return false;
    } else {
        pptr = PixList;
        for (ipix=0; ipix<(numPixels/2); ipix++) {
            pptr = pptr->next;
        }
        medianSky = pptr->val;
        medianSkyRaw = pptr->rawval;
    }

    // Fit PSF

    freepix(PixList);
    PixList = nullptr;
    numPixels = 0;
    rmin = 99999.0;
    centerVal = 0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y);
            pixval = light->frame[ipix];
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if (r <= photometrySettings.skyOuterRadius) {
                val = pixval - medianSky;
                putpix(val, x, y, r, &PixList);
                numPixels++;
                if (r < rmin) {
                    rmin = r;
                    centerVal = pixval;
                }
            }
        }
    }

    ChiSq = 99999.0;
    fitSigma = star->hfd/2.34;
    fitFlux = centerVal*(PI2*fitSigma*fitSigma);
    if (numPixels > 0) {
        bestY = bestX = bestFWHM = bestFlux = 0;
        ntries = 0;
        bestChiSq = 9.0e+10;
        do {
            fitX = star->x;
            fitY = star->y;
            FitPSF(PixList, &fitFlux, &fitSigma, &fitX, &fitY, &ChiSq);
            if (ChiSq > 0.0) {
                fitFWHM = fitSigma * 2.34;
                if ((ChiSq > 0.0) && (ChiSq < bestChiSq)) {
                    bestChiSq = ChiSq;
                    bestFWHM = fitFWHM;
                    bestX = fitX;
                    bestY = fitY;
                    bestFlux = fitFlux;
                }
            }
            ntries++;
        } while (ntries < 5);  // was 5 ALS
        if (bestChiSq >= 8.0e+10) {
            sprintf(Message, "*** Warning - PSF Fit failed on star: %20s. (doPhotometry)", star->starID);
            mainWindow->StatusPrint(Message);
        }
        star->fwhm = bestFWHM;
        star->x = bestX;
        star->y = bestY;
        ChiSq = bestChiSq;
        fitFlux = bestFlux;

        // Recompute r distribution w/ new fitted x & y

        freepix(PixList);
        PixList = nullptr;
        numPixels = 0;
        int peak = 0.0;
        for (x=minX; x<=maxX; x++) {
            for (y=minY; y<=maxY; y++) {
                ipix = XYtoPixel(light,x,y);
                pixval = light->frame[ipix];
                if (pixval > peak)
                    peak = pixval;
                r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
                if (r > 0.0) r = sqrt(r);
                if (r <= photometrySettings.skyOuterRadius) {
                    val = pixval - medianSky;
                    putpix(val, x, y, r, &PixList);
                    numPixels++;
                }
            }
        }
        star->peak = peak;
    }

    if (JustPSF) {
        freepix(PixList);
        return true;
    }

    // Find star flux

    numPixels = 0;
    double StarFlux = StarFluxRaw = 0.0;
    for (x=minX; x<=maxX; x++) {
        for (y=minY; y<=maxY; y++) {
            ipix = XYtoPixel(light,x,y);
            pixval = light->frame[ipix];
            rawval = 0;
            if (dark->frame != nullptr)
                rawval = dark->frame[ipix];
            if ((rawval > 0) && (rawval < 32767))
                rawval += pixval;
            else
                rawval = pixval + 1400+ccd->Image.light_frame.exposure*DEFAULTU8300DARKNOISE; // guesstimate of dark+bias
            r = (x-star->x)*(x-star->x) + (y-star->y)*(y-star->y);
            if (r > 0.0) r = sqrt(r);
            if (r <= photometrySettings.aperatureRadius) {
                StarFlux += pixval;
                StarFluxRaw += rawval;
                numPixels++;
            }
        }
    }

    // compute sky flux inside star aperature

    double SkyFlux = medianSky * numPixels;
    SkyFluxRaw = medianSkyRaw * numPixels;

    // Subtract sky flux from star

    StarFlux -= SkyFlux;
    if (StarFlux <= 0.0) {
        sprintf(Message, "*** WARNING = star flux (%lf) <= 0.0 on star %20s (doPhotometry)", StarFlux, star->starID);
        mainWindow->StatusPrint(Message);
        freepix(PixList);
        return false;
    }

    // Convert star flux to magnitude & save all measures in star

    star->mag = photometrySettings.zeroPoint - 2.5 * log10(StarFlux) +
                2.5 * log10(Image->light_frame.exposure);
    star->flux = StarFlux;
    error = sqrt(StarFluxRaw*ccd->gain + SkyFluxRaw*ccd->gain + ccd->readNoise*ccd->readNoise);
    star->magErr = 2.5*log10(1.0 + error / (StarFlux*ccd->gain));
    star->skyFlux = SkyFlux;
    star->measured = true;

    // Show results on current image window, Guiding window, or astrometry window

    switch (Window) {
    case CURRENTIMAGEWINDOW:
        sprintf(buffer, "%5.1f", star->fwhm);
        currentImageWindow->SetStellarPSFFWHM(buffer);
        sprintf(buffer, "%6.1lf", ChiSq);
        currentImageWindow->SetStellarPSFChiSq(buffer);
        sprintf(buffer, "%6.1lf", star->x);
        currentImageWindow->SetStellarPSFX(buffer);
        sprintf(buffer, "%6.1lf", star->y);
        currentImageWindow->SetStellarPSFY(buffer);
        if ((Image->plateSolution.status == 0) || (Image->wcsValid)) {
            Pixel2Equatorial(fitX, fitY, &star->ra, &star->dec);
            ConvertRAtoHMS(star->ra, &hours, &mins, &secs);
            double RADeg = star->ra * 360.0/24.0;
            sprintf(buffer, "%02d:%02d:%04.2f\n%8.4lf", hours, mins, secs, RADeg);
            currentImageWindow->SetStellarPSFRA(buffer);
            ConvertDECtoDMS(star->dec, &degs, &mins, &secs);
            sprintf(buffer, "%03d:%02d:%04.2f\n%8.4lf", degs, mins, secs, star->dec);
            currentImageWindow->SetStellarPSFDEC(buffer);
        } else {
            currentImageWindow->SetStellarPSFRA(" ");
            currentImageWindow->SetStellarPSFDEC(" ");
            star->ra = star->dec = -999.0;
        }

        // Show PSF plot if requested

        if (currentImageWindow->isPSFPlotChecked()) {
            DisplayPSF(PixList, fitFlux, fitFWHM);
        }
        break;
    case GUIDEIMAGEWINDOW:
        sprintf(buffer, "%5.1f", star->fwhm);
        //            GuideFrameWindow::FormPtr->SetFWHMTextBox(buffer);
        sprintf(buffer, "%7.2f", fitX);
        //            GuideFrameWindow::FormPtr->SetStarXTextBox(buffer);
        sprintf(buffer, "%7.2f", fitY);
        //            GuideFrameWindow::FormPtr->SetStarYTextBox(buffer);

        // Show PSF plot if requested

        //            if (GuideFrameWindow::FormPtr->PlotCheckBoxChecked()) {
        //                DisplayPSF(PixList, fitMax, fitFWHM);
        //            }
        //            GuideFrameWindow::FormPtr->MarkStar(starX, starY);
        break;
    case ASTROMETRYWINDOWIMAGE:
        sprintf(buffer, "%6.2f", star->fwhm);
        astrometryWindow->SetObjectFWHMLabel(buffer);
        sprintf(buffer, "%6.3f+/-%5.3f", star->mag, star->magErr);
        astrometryWindow->SetObjectMagLabel(buffer);

        // Show PSF plot if requested

        //        if (CurrentImageWindow::FormPtr->PlotCheckBoxChecked()) {
        //            DisplayPSF(PixList, fitMax, fitFWHM);
        //        }

        astrometryWindow->MarkStar(star);
        break;
    }

    freepix(PixList);

    return true;
}


bool FitPSF(PIXCELL *PixList, double *fitFlux, double *fitSigma, double *fitX, double *fitY, double *ChiSq) {

    int NumPoints, i;
    static double covar[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], parms[MAX_NUM_FIT_PARMS];
    static double chisq, ochisq, alambda;
    double x[2000], y[2000], val[2000], sig[2000], delx, dely;
    PIXCELL *pptr;
    bool Success;

    pptr = PixList;
    i = 0;
    while (pptr != nullptr) {
        delx = pptr->x - *fitX;
        dely = pptr->y - *fitY;
        if (delx*delx+dely*dely < 10.0) {
            x[i] = pptr->x;
            y[i] = pptr->y;
            val[i] = pptr->val;
            if (pptr->val > 1.0)
                sig[i] = sqrt(pptr->val);
            else
                sig[i] = 1.0;
            i++;
            if (i > 1999) break;
        }
        pptr = pptr->next;
    }
    NumPoints = i;
    parms[0] = *fitX;    // Starting x & y values to fit
    parms[1] = *fitY;
    parms[2] = *fitSigma;      // Starting sigma;
    parms[3] = *fitFlux;  // Starting content;

    alambda = -1.0;
    fitFunctionType = FIT_FUNCTION_GAUSSIAN2D;
    Success = mrqmin(x,y,val,sig,NumPoints,parms,covar,alpha,&chisq,&alambda, 4);
    if (! Success) {
        *ChiSq = -1.0;
        return false;
    }

    do {
        ochisq = chisq;
        Success = mrqmin(x,y,val,sig,NumPoints,parms,covar,alpha,&chisq,&alambda, 4);
        if (! Success) {
            *ChiSq = -2.0;
            return false;
        }
    } while (((chisq>=ochisq) || (fabs(ochisq-chisq)>1.0)) &&
             (fabs(log10(alambda)) < 30.0));

    alambda = 0.0;
    Success = mrqmin(x,y,val,sig,NumPoints,parms,covar,alpha,&chisq,&alambda, 4);
    if (! Success) {
        *ChiSq = -3.0;
        return false;
    }
    *fitFlux = parms[3];
    *fitSigma = parms[2];
    *fitX = parms[0];
    *fitY = parms[1];
    *ChiSq = chisq/NumPoints;

    return true;
}


void funcsGaussian2D(double x, double y, double a[4], double *zmod, double dzda[4]) {

    double argx, argy, expx, expy, argx2, argy2;

    argx = (x-a[0])/a[2];
    argx2 = argx*argx;
    argy = (y-a[1])/a[2];
    argy2 = argy*argy;
    if (fabs(argx) > 5.0)
        expx = 0.0;
    else
        expx = exp(-0.5*argx2);
    if (fabs(argy) > 5.0)
        expy = 0.0;
    else
        expy = exp(-0.5*argy2);
    *zmod = a[3]/(PI2*a[2]*a[2])*expx*expy;
    dzda[0] = argx/a[2] * *zmod;
    dzda[1] = argy/a[2] * *zmod;
    dzda[2] = *zmod/a[2]*(argx2 + argy2 - 2.0);
    dzda[3] = *zmod/a[3];
}


void funcsGaussian1D(double x, double a[4], double *zmod, double dzda[4]) {

    double argx, expx, argx2;

    argx = (x-a[0])/a[1];
    argx2 = argx*argx;
    if (fabs(argx) > 5.0)
        expx = 0.0;
    else
        expx = exp(-0.5*argx2);
    //    *zmod = a[2]*expx + a[3];
    *zmod = a[2]*expx;
    dzda[0] = *zmod * argx/a[1];
    //    dzda[1] = - *zmod*(a[1]*a[1]-x*x+2*a[0]*x - a[0]*a[0])/(a[1]*a[1]*a[1]);
    dzda[1] = *zmod * argx2/a[1];
    dzda[2] = *zmod/a[2];
    dzda[3] = 10.0;
}


void funcs(double x, double y, double a[4], double *zmod, double dzda[4]) {

    switch (fitFunctionType) {
    case FIT_FUNCTION_GAUSSIAN2D:
        funcsGaussian2D(x, y, a, zmod, dzda);
        break;
    case FIT_FUNCTION_GAUSSIAN1D:
        funcsGaussian1D(x, a, zmod, dzda);
        break;
    }
}

#define PI2  6.28318530718


bool mrqmin(double x[], double y[], double z[], double sig[], int ndata,
            double a[MAX_NUM_FIT_PARMS], double covar[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS],
            double alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS],
            double *chisq, double *alambda, int numParms) {

    /* Levenberg-Marquardt Method:  attempting to reduce the value of Chi-sq of a
fit between a set of data points x[1..ndata], y[1...ndata], and z[1..ndata]
with individual standard deviations sig[1..ndata], and a nonlinear function
dependent on ma coefficients a[1..ma].  The input array ia[1..ma] indicates
by non-zero entries those components of a that should be fitted for, and by
zero entries those components which should be held fixed at their input values.
The routine returns current best-fit values for the parameters a[1..ma], and
chisq.  The arrays covar[1..ma][1..ma], alpha[1..ma][1..ma] are used as
working space during most iterations.  Supply a routine
funcs(x,y,a,zfit,dzda,ma) that evaluates the fitting function, yfit, its
derivatives dyda[1..ma] with respect to the fitting parameters a at (x,y). On
the first call provide an initial guess for the parameters a, and set alamda
< 0 for initialization (which then sets alambda = 0.001).  If a step succeeds
chisq becomes smaller and alambda decreases by a factor of 10.  If a step
fails alambda grows by a factor of 10.  You must call this routine repeatedly
until convergence is achieved.  Then make one final call with alambda=0, so
that covar[1..ma][1..ma] returns the covariance matrix, and alpha the
curvature matrix.  (Parameters held fixed will return zero covariances)
NOTE: modified for only 4 parameters */

    void covsrt(double **covar, int ma, int ia[], int mfit);

    int j,k;
    static double ochisq, atry[MAX_NUM_FIT_PARMS], beta[MAX_NUM_FIT_PARMS],
        da[MAX_NUM_FIT_PARMS], oneda[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS];
    double temp;

    if (*alambda < 0.0) {            // Initialization
        *alambda = 1.0;
        mrqcof(x,y,z,sig,ndata,a,alpha,beta,chisq, numParms);
        ochisq = *chisq;
        for (j=0; j<numParms; j++)
            atry[j] = a[j];
        for (j=0; j<numParms; j++)
            for (k=0; k<numParms; k++) oneda[j][k] = 0.0;
    }
    temp = 1.0 + *alambda;
    for (j=0; j<numParms; j++) {
        for (k=0; k<numParms; k++) covar[j][k] = alpha[j][k];
        covar[j][j] *= temp;
        oneda[j][0] = beta[j];
    }
    if (! gaussj(covar,oneda, numParms)) {  // terminate fit
        return false;
    }
    da[0] = oneda[0][0];
    da[1] = oneda[1][0];
    da[2] = oneda[2][0];
    da[3] = oneda[3][0];
    if (*alambda == 0.0) {
        // covsrt(covar);
        return true;
    }
    atry[0] = a[0] + da[0];
    atry[1] = a[1] + da[1];
    atry[2] = fabs(a[2]+da[2]);
    atry[3] = a[3] + da[3];
    mrqcof(x,y,z,sig,ndata,atry,covar,da,chisq, numParms);
    if (*chisq < ochisq) {
        *alambda *= 0.1;
        ochisq = *chisq;
        for (j=0; j<4; j++) {
            for (k=0; k<4; k++) alpha[j][k] = covar[j][k];
            beta[j] = da[j];
        }
        a[0] = atry[0];
        a[1] = atry[1];
        a[2] = atry[2];
        a[3] = atry[3];
    } else {
        *alambda *= 10.0;
        *chisq = ochisq;
    }
    return true;
}

void mrqcof(double x[], double y[], double z[], double sig[], int ndata,
            double a[MAX_NUM_FIT_PARMS], double alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], double beta[MAX_NUM_FIT_PARMS], double *chisq, int numParms) {

    int i,j,k;
    double zmod,wt,sig2i,dz,dzda[4];

    for (j=0; j<numParms; j++) {
        for (k=0; k<=j; k++) alpha[j][k] = 0.0;
        beta[j] = 0.0;
    }
    *chisq = 0.0;
    for (i=0; i<ndata; i++) {
        funcs(x[i],y[i],a,&zmod,dzda);
        //    if ((zmod < 0.5) && (z[i]< 0.5)) continue;
        sig2i = sig[i];
        dz = z[i] - zmod;
        for (j=0; j<numParms; j++) {
            wt = dzda[j]*sig2i;
            for (k=0; k<=j; k++) alpha[j][k] += wt*dzda[k];
            beta[j] += dz*wt;
        }
        *chisq += dz*dz/(sig[i]*sig[i]);
    }
    for (j=1; j<numParms; j++)
        for (k=0; k<j; k++) alpha[k][j] = alpha[j][k];
}


#define SWAP(a,b) {temp=(a);(a)=(b);(b)=temp;}

bool gaussj(double a[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], double b[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], int size) {

    static int indxc[MAX_NUM_FIT_PARMS]={0}, indxr[MAX_NUM_FIT_PARMS]={0}, ipiv[MAX_NUM_FIT_PARMS]={0};
    static int i, icol, irow, j, k, l, ll;
    static double big, dum, pivinv, temp;

    ipiv[0] = 0;
    ipiv[1] = 0;
    ipiv[2] = 0;
    ipiv[3] = 0;

    for (i=0; i<size; i++) {
        big = 0.0;
        for (j=0; j<size; j++)
            if (ipiv[j] != 1)
                for (k=0; k<size; k++) {
                    if (ipiv[k] == 0) {
                        if (fabs(a[j][k]) > big) {
                            big = fabs(a[j][k]);
                            irow = j;
                            icol = k;
                        }
                    } else if (ipiv[k] > 1) {
                        //	    printf("\ngaussj: Singular Matrix-1");
                        return false;
                    }
                }
        ++(ipiv[icol]);
        if (irow != icol) {
            for (l=0; l<size; l++) SWAP(a[irow][l],a[icol][l])
            for (l=0; l<size; l++) SWAP(b[irow][l],b[icol][l])
        }
        indxr[i] = irow;
        indxc[i] = icol;
        if (a[icol][icol] == 0.0) {
            //      printf("\ngaussj: Singular Matrix-2");
            return false;
        }
        pivinv = 1.0/a[icol][icol];
        a[icol][icol] = 1.0;
        for (l=0; l<size; l++) a[icol][l] *= pivinv;
        for (l=0; l<size; l++) b[icol][l] *= pivinv;
        for (ll=0; ll<size; ll++)
            if (ll != icol) {
                dum = a[ll][icol];
                a[ll][icol] = 0.0;
                for (l=0; l<size; l++) a[ll][l] -= a[icol][l]*dum;
                for (l=0; l<size; l++) b[ll][l] -= b[icol][l]*dum;
            }
    }
    for (l=size-1; l>=0; l--) {
        if (indxr[l] != indxc[l])
            for (k=0; k<size; k++)
                SWAP(a[k][indxr[l]],a[k][indxc[l]])
    }
    return true;
}

void AutoBumpScope(STAR *starList) {

    char Message[160];
    STAR *sptr, *bptr, *ptr;
    int numStars;
    double delXSum, delYSum, DeltaRA, DeltaDEC, deltaX, deltaY;

    // If 1st time, define base star positions & exit (no bump 1st time)

    mainWindow->StatusPrint("*** DEBUG - Starting AutoBumpScope\n");
    if (baseStarList == nullptr) {
        mainWindow->StatusPrint("*** DEBUG - Saving base star list\n");
        sptr = starList;
        while (sptr != nullptr) {
            bptr = (STAR *) malloc(sizeof(STAR));
            if (bptr == nullptr) {
                mainWindow->StatusPrint("*** Warning - Can' allocate memory for star list,"
                                        "AutoBump scope is turned off\n");
                seriesSettings.AutoBumpScope = false;
                return;
            }
            memcpy(bptr, sptr, sizeof(STAR));
            bptr->next = nullptr;
            bptr->prev = nullptr;
            if (baseStarList == nullptr) {
                baseStarList = bptr;
            } else {
                ptr = baseStarList;
                while (ptr->next != nullptr) {
                    ptr = ptr->next;
                }
                ptr->next = bptr;
                bptr->prev = ptr;
            }
            sptr = sptr->next;
        }
        mainWindow->StatusPrint("*** DEBUG - Got AutoBumpScope\n");
    } else {

        // Computer average star offset in current frame

        bptr = baseStarList;
        sptr = starList;

        delXSum = 0.0;
        delYSum = 0.0;
        numStars = 0;
        mainWindow->StatusPrint("*** DEBUG - Computing average offset\n");
        while (sptr != nullptr) {
            delXSum += sptr->x - bptr->x;
            delYSum += bptr->y - sptr->y;
            numStars++;
            bptr = bptr->next;
            sptr = sptr->next;
        }

        // Average & Covert to arcsecs;

        if (numStars > 0) {
            deltaX = delXSum / numStars;
            deltaY = delYSum / numStars;
        } else {
            deltaX = 0.0;
            deltaY = 0.0;
        }
        sprintf(Message, "*** DEBUG - Offsets: %d %f %f\n",
                numStars, deltaX, deltaY);
        mainWindow->StatusPrint(Message);

        DeltaRA = (deltaX*GuidingSlitSettings.XScale)/cos(ScopeDEC*3.14159/180.0);
        DeltaDEC = (deltaY*GuidingSlitSettings.YScale);

        sprintf(Message, "*** DEBUG - Offsets(arcsec): %d %f %f\n",
                numStars, DeltaRA, DeltaDEC);
        mainWindow->StatusPrint(Message);

        // Move scope

        //    SendTCS200Step(DeltaRA, DeltaDEC);
        //    RunMainIteration(5.0);  // wait 5 secs
    }

    return;
}


void AddToPhotPlot(int starNum, STAR *sptr, char *UT, double HJD, char Filter) {

    static DIFFPHOT diffPhot;
    int hour, min, sec;
    double UTTime;
    char Message[500];

    if (photometryPlotWindow == nullptr) {
        photometryPlotWindow = new PhotometryPlotWindow();
        photometryPlotWindow->ShowTheWindow();
    }

    if ((HJD < 2450000.0) || (HJD > 2500000.0)) {
        sprintf(Message, "*** WARNING - Bad HJD for photometry point: %lf, point not plotted.", HJD);
        mainWindow->StatusPrint(Message);
        return;
    }

    if (starNum == 0) {  // Update plots
        diffPhot.Filter = Filter;
        sscanf(UT, "%2d:%2d:%2d", &hour, &min, &sec);
        UTTime = double(hour) + double(min)/60.0 + double(sec)/3600.0;
        diffPhot.UT = UTTime;
        diffPhot.HJD = HJD;
        diffPhot.next = nullptr;
        diffPhot.prev = nullptr;
        photometryPlotWindow->AddGraphPoint(&diffPhot, true);
        photometryPlotWindow->ShowTheWindow();
    } else {  // Save star mags & errs
        diffPhot.Mag[starNum-1] = sptr->mag;
        diffPhot.MagErr[starNum-1] = sptr->magErr;
    }
    return;
}


void flattenFrame(FRAME *light, FRAME *flat) {

    int ipix, npixels;

    npixels = flat->h*flat->w;

    // Flatten light frame

    for (ipix=0; ipix<npixels; ipix++) {
        light->frame[ipix] =  ushort(
            round(light->frame[ipix]/(double(flat->frame[ipix])/10000.0)));
    }

    // Remove "hot" pixels

    //    removeHotPixels(light);

    return;
}

bool updateListStars(IMAGE *Image, STAR *List) {

    char Message[300], AUID[20];
    STAR *sptr;
    FRAME *frame;
    double starX, starY, findRad, failFindPercent, mag;
    int xmin, xmax, ymin, ymax, iFilter;
    int starNum, numNotFound, numShifts, numStars;
    bool Found;
    double sumXShift, sumYShift, aveXShift, aveYShift;

    frame = &Image->light_frame;
    findRad = photometrySettings.findRadius;
    failFindPercent = photometrySettings.failFindPercent;

    sumXShift = sumYShift = 0.0;
    numShifts = 0;
    for (int iPass=0; iPass<2; iPass++) {
        numNotFound = numStars = 0;
        starNum = 1;
        sptr = List;
        while (sptr != nullptr) {

            sptr->found = false;
            numStars++;
            if (ccd->Image.wcsValid) {
                Equatorial2Pixel(sptr->ra, sptr->dec, &sptr->x, &sptr->y);
            }
            starX = sptr->x;
            starY = sptr->y;
            xmin = int(round(starX - findRad));
            xmax = int(round(starX + findRad));
            ymin = int(round(starY - findRad));
            ymax = int(round(starY + findRad));
            iFilter = 0;
            switch(ccd->Image.Filter[0]) {
            case 'B': iFilter = 0; break;
            case 'V': iFilter = 1; break;
            case 'R': iFilter = 2; break;
            case 'I': iFilter = 3; break;
            }
            if (sptr->standardStar != nullptr) {
                mag = sptr->standardStar->mags[iFilter];
                strncpy(AUID, sptr->standardStar->AUID, sizeof(AUID));
            } else {
                mag = sptr->mag;
                strncpy(AUID, "unknown", sizeof(AUID));
            }

            Found = FindStar(frame, xmin, ymin, xmax, ymax, sptr);
            if (! Found) {
                sprintf(Message, "*** WARNING - Can't find star #%d at (%7.2f,%7.2f) (%s, %6.2f) (pass=%d)",
                        starNum, starX, starY, AUID, mag, iPass);
                mainWindow->StatusPrint(Message);
                numNotFound++;
            } else if ((fabs(starX-sptr->x) > findRad) || (fabs(starY-sptr->y) > findRad)) {
                sprintf(Message, "*** WARNING - Star #%d at (%7.2f,%7.2f) shifted by: "
                                 " (%5.1f,%5.1f) (%s %6.2f) (pass=%d)",
                        starNum, starX, starY, (starX-sptr->x), (starY-sptr->y), AUID, mag, iPass);
                mainWindow->StatusPrint(Message);
                if (iPass == 0) {
                    sumXShift += (starX-sptr->x);
                    sumYShift += (starY-sptr->y);
                    numShifts++;
                } else {
                    sptr->found = false;
                    numNotFound++;
                }
            } else {
                sprintf(Message, "*** Info - Star #%d at (%7.2f,%7.2f) shifted by: (%7.2f,%7.2f) (%s %6.2f) (pass=%d)",
                        starNum, starX, starY, starX-sptr->x, starY-sptr->y, AUID, mag, iPass);
                mainWindow->StatusPrint(Message);
                starNum++;
                if (iPass == 1) {
                } else {
                    sumXShift += (starX-sptr->x);
                    sumYShift += (starY-sptr->y);
                    numShifts++;
                }
            }
            sptr = sptr->next;
        }
        if (iPass == 0) {
            if (numShifts > 0) {
                aveXShift = sumXShift/numShifts;
                aveYShift = sumYShift/numShifts;
            } else {
                aveXShift = 0.0;
                aveYShift = 0.0;
            }
            sprintf(Message, "*** Info - Average shifts: (%7.2f,%7.2f)", aveXShift, aveYShift);
            mainWindow->StatusPrint(Message);
            sptr = List;
            while (sptr != nullptr) {
                sptr->x -= aveXShift;
                sptr->y -= aveYShift;
                sptr = sptr->next;
            }
        }
    }

    mainWindow->StatusPrint("*** Info - Finished updating star list positions...\n");
    double percentFound = double(numStars - numNotFound)/double(numStars) * 100.0;
    sprintf(Message, "*** Info - Star find percentage: %4.0lf\n", percentFound);
    mainWindow->StatusPrint(Message);
    return (percentFound >= failFindPercent);
}


void DisplayPSF(PIXCELL *PixList, double fitFlux, double fitFWHM) {

    PIXCELL *pptr;
    double xData[2000], yData[2000], maxval, maxr, r;
    double xFit[200], yFit[200];
    int i, numDataPts, numFitPts;

    // Find max and min x & y

    pptr = PixList;
    maxval = -999.0;
    maxr = -999.0;
    i = 0;
    while (pptr != nullptr) {
        if (pptr->val > maxval) {
            maxval = pptr->val;
        }
        if (pptr->r > maxr) {
            maxr = pptr->r;
        }
        yData[i] = pptr->val;
        xData[i++] = pptr->r;
        pptr = pptr->next;
    }
    numDataPts = i;


    i = 0;
    for (r=0.0; r<maxr; r += maxr/100.0) {
        xFit[i] = r;
        yFit[i++] = gaussian2D(fitFlux, fitFWHM/2.34, r);
    }
    numFitPts = i;

    if (dataPlotWindow == nullptr)
        dataPlotWindow = new DataPlotWindow();

    dataPlotWindow->InitGraphs("Star Point Spread Function Plot", "Distance from Centroid (pixels)", "Pixel Value (ADC units)");
    for (i=0; i<numDataPts; i++)
        dataPlotWindow->AddDataPointData(xData[i], yData[i]);
    for (i=0; i<numFitPts; i++)
        dataPlotWindow->AddDataPointFit(xFit[i], yFit[i]);

    dataPlotWindow->ShowTheWindow();

    return;
}


double gaussian2D(double fitFlux, double sigma, double r) {
    double arg, norm;
    double g;

    arg = r / sigma;
    norm = PI*2.0*sigma*sigma;

    g = fitFlux/norm * exp(- 0.5 * arg*arg);

    return g;
}


double gaussian1D(double fitMax, double sigma, double mu, double x) {
    double arg;
    double g;

    arg = (x-mu) / sigma;
    g = fitMax * exp(- 0.5 * arg*arg);

    return g;
}


void ShowDefineListDialog(void) {

    STAR *save_sptr, *list_sptr, *sptr;

    // Create dialog if doesn't exist

    if (defineListDialog == nullptr)
        defineListDialog = new DefineListDialog();

    // Save "old" star list in case of "cancel"

    if (CurrentStarList != nullptr) {
        save_sptr = (STAR *) malloc(sizeof(STAR));
        if (save_sptr == nullptr) {
            mainWindow->StatusPrint("*** WARNING - Can't allocate memory for 'saved' star list...\n");
        } else {
            CurrentStarListSave = save_sptr;
            list_sptr = CurrentStarList;
            memcpy(save_sptr, list_sptr, sizeof(STAR));
            save_sptr->next = save_sptr->prev = nullptr;
            while (list_sptr->next != nullptr) {
                list_sptr = list_sptr->next;
                sptr = (STAR *) malloc(sizeof(STAR));
                if (sptr == nullptr) {
                    mainWindow->StatusPrint("*** WARNING - Can't allocate memory for 'saved' star list...\n");
                    break;
                }
                memcpy(sptr, list_sptr, sizeof(STAR));
                save_sptr->next = sptr;
                sptr->prev = save_sptr;
                sptr->next = nullptr;
                save_sptr = sptr;
            }
        }
    }

    defineListDialog->ShowTheDialog();
}


bool AddStar(STAR **starList, STAR *theStarPtr) {

    char buffer[160];
    STAR *sptr, *ptr;
    double min;

    // Allocate memory for new star

    sptr = (STAR *) malloc(sizeof(STAR));
    if (sptr == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't allocate memory for new star...\n");
        return false;
    }

    memcpy(sptr, theStarPtr, sizeof(STAR));

    // currentImageWindow->GetStellarPSFX(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->x);
    // currentImageWindow->GetStellarPSFY(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->y);
    // currentImageWindow->GetStellarPSFMax(buffer, sizeof(buffer));
    // sscanf(buffer, "%d", &sptr->max);
    // currentImageWindow->GetStellarPSFFWHM(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->fwhm);
    // currentImageWindow->GetPhotometryMag(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf -/+ %lf", &sptr->mag, &sptr->magErr);
    // currentImageWindow->GetStarFlux(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->flux);
    // currentImageWindow->GetSkyFlux(buffer, sizeof(buffer));
    // sscanf(buffer, "%lf", &sptr->skyFlux);
    // if (ccd->Image.plateSolution.status == 0) {

    // }

    // Check if star already in list (choose largest flux)

    ptr = *starList;
    min = photometrySettings.minSeparation;
    while (ptr != nullptr) {
        if ((fabs(ptr->x-sptr->x) < min) && (fabs(ptr->y-sptr->y) < min)) {
            if (ptr->flux < sptr->flux) {
                ptr->x = sptr->x;  ptr->y = sptr->y; ptr->max = sptr->max;
                ptr->fwhm = sptr->fwhm; ptr->mag = sptr->mag;
                ptr->magErr = sptr->magErr;
                ptr->flux = sptr->flux; ptr->skyFlux = sptr->skyFlux;
                sprintf(buffer, "*** INFO - Replacing star: (%7.2f,%7.2f), "
                                "max: %d, FWHM: %6.2f", sptr->x, sptr->y, sptr->max, sptr->fwhm);
                mainWindow->StatusPrint(buffer);
            }
            free(sptr);
            return false;
        }
        ptr = ptr->next;
    }

    // Add to list

    sptr->next = nullptr;
    sptr->prev = nullptr;

    if (*starList == nullptr) {
        *starList = sptr;
    } else {
        ptr = *starList;
        while (ptr->next != nullptr) {
            ptr = ptr->next;
        }
        ptr->next = sptr;
        sptr->prev = ptr;
    }

    sprintf(buffer, "*** INFO - Adding star: (%7.2f,%7.2f), max: %d, FWHM: %6.2f (%20s)",
            sptr->x, sptr->y, sptr->max, sptr->fwhm, sptr->starID);
    mainWindow->StatusPrint(buffer);

    return true;
}


void DeleteStar(STAR **starList) {

    char buffer[120];
    double starX, starY;
    STAR *sptr;

    // Get Current Star's parameters

    currentImageWindow->GetStellarPSFX(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &starX);
    currentImageWindow->GetStellarPSFY(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &starY);

    if (*starList == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't delete star, list is empty...\n");
        return;
    }

    sptr = *starList;
    while (sptr != nullptr) {
        if ((fabs(sptr->x-starX) < 3.0) && (fabs(sptr->y-starY) < 3.0)) {
            if (sptr == *starList) {
                *starList = sptr->next;
                (*starList)->prev = nullptr;
            } else {
                (sptr->prev)->next = sptr->next;
                if (sptr->next != nullptr)
                    (sptr->next)->prev = sptr->prev;
            }
            free(sptr);
            break;
        }
        sptr = sptr->next;
    }

    if (sptr == nullptr) {
        mainWindow->StatusPrint("*** Warning - Could find star in list, not deleted...\n");
    } else {
        sprintf(buffer, "*** INFO - Star at: (%5.1f,%5.1f) was deleted...\n",
                starX, starY);
        mainWindow->StatusPrint(buffer);
    }

    return;
}


void clearListStars(STAR **starList) {

    STAR *sptr, *next;

    sptr = *starList;

    while (sptr != nullptr) {
        next = sptr->next;
        free(sptr);
        sptr = next;
    }

    *starList = nullptr;
    defineListDialog->currentStarNum = 0;

    return;
}


void SetPhotometrySettingsDialogValues(void) {

    photometrySettingsDialog->SetAperatureRadiusSpinBox(photometrySettings.aperatureRadius);
    photometrySettingsDialog->SetAperatureRadiusFWHMSpinBox(photometrySettings.ApFWHMScale);
    photometrySettingsDialog->SetFWHMRadioButton(photometrySettings.AperatureScaledToFWHM);
    photometrySettingsDialog->SetZeroPointMagSpinBox(photometrySettings.zeroPoint);
    photometrySettingsDialog->SetFindRadiusSpinBox(photometrySettings.findRadius);
    photometrySettingsDialog->SetMinPeakSpinBox(int(photometrySettings.minPeak));
    photometrySettingsDialog->SetMaxPeakSpinBox(int(photometrySettings.maxPeak));
    photometrySettingsDialog->SetMinFWHMSpinBox(photometrySettings.minFWHM);
    photometrySettingsDialog->SetMaxFWHMSpinBox(photometrySettings.maxFWHM);
    photometrySettingsDialog->SetMinSeparationSpinBox(int(photometrySettings.minSeparation));
    photometrySettingsDialog->SetSkySigmaCut(photometrySettings.skySigmaCut);
    photometrySettingsDialog->SetSkyInnerRadiusSpinBox(photometrySettings.skyInnerRadius);
    photometrySettingsDialog->SetSkyOuterRadiusSpinBox(photometrySettings.skyOuterRadius);
    photometrySettingsDialog->SetLogDirTextEdit(photometrySettings.logDir);
    photometrySettingsDialog->SetLogFileBaseNameTextEdit(photometrySettings.logBaseName);
    photometrySettingsDialog->SetCCDAutoFormatCheckBox(photometrySettings.logCCDAutoFormat);
    photometrySettingsDialog->SetAAVSOFormatCheckBox(photometrySettings.logAAVSOFormat);

    photometrySettingsDialog->SetPlotResultsCheckBox(photometrySettings.plotResults);
    photometrySettingsDialog->SetAutoFindCheckBox(photometrySettings.autoFind);
    photometrySettingsDialog->SetOffsetSkyCheckBox(photometrySettings.offsetSky);
    photometrySettingsDialog->SetCalibrateCheckBox(photometrySettings.CalibrateImages);
    photometrySettingsDialog->SetInteractiveCheckBox(photometrySettings.Interactive);
}


void GetPhotometrySettingsDialogValues(void) {

    char Message[500];
    char Dir[MAX_DIR_CHARS], BaseName[MAX_OBJECT_NAME_CHARS], NewLogFileName[300], LogFileName[MAX_FILENAME_CHARS];
    int answer;
    FILE *fptr;

    photometrySettings.aperatureRadius = photometrySettingsDialog->GetAperatureRadiusSpinBox();
    photometrySettings.ApFWHMScale = photometrySettingsDialog->GetAperatureRadiusFWHMSpinBox();
    photometrySettings.AperatureScaledToFWHM = photometrySettingsDialog->GetFWHMRadioButton();
    photometrySettings.zeroPoint = photometrySettingsDialog->GetZeroPointMagSpinBox();
    photometrySettings.findRadius = photometrySettingsDialog->GetFindRadiusSpinBox();
    photometrySettings.minPeak = photometrySettingsDialog->GetMinPeakSpinBox();
    photometrySettings.maxPeak = photometrySettingsDialog->GetMaxPeakSpinBox();
    photometrySettings.minFWHM = photometrySettingsDialog->GetMinFWHMSpinBox();
    photometrySettings.maxFWHM = photometrySettingsDialog->GetMaxFWHMSpinBox();
    photometrySettings.minSeparation = photometrySettingsDialog->GetMinSeparationSpinBox();
    photometrySettings.skyInnerRadius = photometrySettingsDialog->GetSkyInnerRadiusSpinBox();
    photometrySettings.skyOuterRadius = photometrySettingsDialog->GetSkyOuterRadiusSpinBox();
    photometrySettings.skySigmaCut = photometrySettingsDialog->GetSkySigmaCut();
    photometrySettings.plotResults = photometrySettingsDialog->GetPlotResultsCheckBox();
    photometrySettings.autoFind = photometrySettingsDialog->GetAutoFindCheckBox();
    photometrySettings.offsetSky = photometrySettingsDialog->GetOffsetSkyCheckBox();
    photometrySettingsDialog->GetLogFileBaseNameTextEdit(&BaseName[0], sizeof(BaseName));
    photometrySettingsDialog->GetLogDirTextEdit(&Dir[0], sizeof(Dir));
    photometrySettings.logCCDAutoFormat = photometrySettingsDialog->GetCCDAutoFormatCheckBox();
    photometrySettings.logAAVSOFormat = photometrySettingsDialog->GetAAVSOFormatCheckBox();
    photometrySettings.CalibrateImages = photometrySettingsDialog->GetCalibrateCheckBox();
    photometrySettings.Interactive = photometrySettingsDialog->GetInteractiveCheckBox();
    photometrySettings.failFindPercent = photometrySettingsDialog->GetFailFindPercent();

    // If not checked, stop logging if logging & close file if open

    strncpy(NewLogFileName, Dir, sizeof(NewLogFileName)-1);
    strncat(NewLogFileName, "/", sizeof(NewLogFileName)-strlen(NewLogFileName)-1);
    strncat(NewLogFileName, BaseName, sizeof(NewLogFileName)-strlen(NewLogFileName)-1);

    strncpy(LogFileName, photometrySettings.logDir, sizeof(LogFileName)-1);
    strncat(LogFileName, "/", sizeof(LogFileName)-strlen(LogFileName)-1);
    strncat(LogFileName, photometrySettings.logBaseName, sizeof(LogFileName)-strlen(LogFileName)-1);

    // Open/Close CCDAuto log file

    if (! photometrySettings.logCCDAutoFormat) {    // CCDAuto Format log file
        if (photometrySettings.logCCDAutoFilePtr != nullptr) {
            fclose(photometrySettings.logCCDAutoFilePtr);
            photometrySettings.logCCDAutoFilePtr = nullptr;
            sprintf(Message, "*** Info - Closed photometry log file: %s\n",
                    photometrySettings.logCCDAutoFileName);
            mainWindow->StatusPrint(Message);
        }

        //  If checked, check for different log file name

    } else {

        if (strcmp(NewLogFileName, LogFileName) != 0) { // If different log file name
            if (photometrySettings.logCCDAutoFilePtr != nullptr) {  // close old log file
                fclose(photometrySettings.logCCDAutoFilePtr);
                photometrySettings.logCCDAutoFilePtr = nullptr;
                sprintf(Message, "*** Info - Closed photometry log file: %s (CCDAuto format)",
                        LogFileName);
                mainWindow->StatusPrint(Message);
            }
        }
        strncpy(photometrySettings.logBaseName, BaseName, sizeof(photometrySettings.logBaseName));
        strncpy(photometrySettings.logDir, Dir, sizeof(photometrySettings.logDir));
        strncpy(LogFileName, photometrySettings.logDir, sizeof(LogFileName));
        strncat(LogFileName, "/", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, photometrySettings.logBaseName, sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, "CCDAuto.log", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncpy(photometrySettings.logCCDAutoFileName, LogFileName, sizeof(photometrySettings.logCCDAutoFileName));
        if (photometrySettings.logCCDAutoFilePtr == nullptr) {
            fptr = fopen(LogFileName, "r"); // check if log file exists
            if (fptr != nullptr) {
                fclose(fptr);
                sprintf(Message, "Photometry Log File: %s exists, want to append to it?", LogFileName);
                answer = MessageBox(Message, YESNO, true);
                if (answer != YES) {
                    answer = MessageBox("Want to overwrite it?", YESNO, true);
                    if (answer != YES) {
                        MessageBox("Then change log file name and try again", OKAY, true);
                        mainWindow->StatusPrint("*** Info - Photometry logging remains off\n");
                        photometrySettings.logCCDAutoFormat = false;
                        photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
                    } else {
                        mainWindow->StatusPrint("*** Info - Overwriting log file...\n");
                        fptr = fopen(LogFileName, "w");
                        if (fptr == nullptr) {
                            sprintf(Message, "*** WARNING - Can't create log file: %s\n", LogFileName);
                            mainWindow->StatusPrint(Message);
                            photometrySettings.logCCDAutoFormat = false;
                            photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
                        } else {
                            sprintf(Message, "*** Info - Photometry log file %s is open (overwrite)\n",
                                    LogFileName);
                            mainWindow->StatusPrint(Message);
                            photometrySettings.logCCDAutoFilePtr = fptr;
                            fprintf(fptr, "Format: %d\n", CURRENT_PHOTOMETRY_FORMAT);
                        }
                    }
                } else {
                    fptr = fopen(LogFileName, "a");
                    if (fptr == nullptr) {
                        sprintf(Message, "*** WARNING - Can't open log file %s for appending...\n",
                                LogFileName);
                        mainWindow->StatusPrint(Message);
                        photometrySettings.logCCDAutoFormat = false;
                        photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
                    } else {
                        sprintf(Message, "*** Info - Photometry log file %s is open (append)\n",
                                LogFileName);
                        mainWindow->StatusPrint(Message);
                        photometrySettings.logCCDAutoFilePtr = fptr;
                    }
                }
            } else {
                fptr = fopen(LogFileName, "w");
                if (fptr == nullptr) {
                    sprintf(Message, "*** WARNING - Can't open log file %s for overwriting...\n",
                            LogFileName);
                    mainWindow->StatusPrint(Message);
                    photometrySettings.logCCDAutoFormat = false;
                    photometrySettingsDialog->SetCCDAutoFormatCheckBox(false);
                } else {
                    sprintf(Message, "*** INFO - Photometry log file %s is open (new)\n", LogFileName);
                    mainWindow->StatusPrint(Message);
                    photometrySettings.logCCDAutoFilePtr = fptr;
                    fprintf(fptr, "Format: %d\n", CURRENT_PHOTOMETRY_FORMAT);
                }
            }
        }
    }

    // Open/Close AAVSO log file

    if (! photometrySettings.logAAVSOFormat) {    // AAVSO Format log file
        if (photometrySettings.logAAVSOFilePtr != nullptr) {
            fclose(photometrySettings.logAAVSOFilePtr);
            photometrySettings.logAAVSOFilePtr = nullptr;
            sprintf(Message, "*** Info - Closed photometry log file: %s\n",
                    photometrySettings.logAAVSOFileName);
            mainWindow->StatusPrint(Message);
        }

        //  If checked, check for different log file name

    } else {

        if (strcmp(NewLogFileName, LogFileName) != 0) { // If different log file name
            if (photometrySettings.logAAVSOFilePtr != nullptr) {  // close old log file
                fclose(photometrySettings.logAAVSOFilePtr);
                photometrySettings.logAAVSOFilePtr = nullptr;
                sprintf(Message, "*** Info - Closed photometry log file: %s (AAVSO format)\n",
                        LogFileName);
                mainWindow->StatusPrint(Message);
            }
        }
        strncpy(photometrySettings.logBaseName, BaseName, sizeof(photometrySettings.logBaseName)-1);
        strncpy(photometrySettings.logDir, Dir, sizeof(photometrySettings.logDir)-1);
        strncpy(LogFileName, photometrySettings.logDir, sizeof(LogFileName)-1);
        strncat(LogFileName, "/", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, photometrySettings.logBaseName, sizeof(LogFileName)-strlen(LogFileName)-1);
        strncat(LogFileName, "AAVSO.log", sizeof(LogFileName)-strlen(LogFileName)-1);
        strncpy(photometrySettings.logAAVSOFileName, LogFileName, sizeof(photometrySettings.logAAVSOFileName)-1);
        if (photometrySettings.logAAVSOFilePtr == nullptr) {
            fptr = fopen(LogFileName, "r"); // check if log file exists
            if (fptr != nullptr) {
                fclose(fptr);
                sprintf(Message, "Photometry Log File: %s exists, want to append to it?", LogFileName);
                answer = MessageBox(Message, YESNO, true);
                if (answer != YES) {
                    answer = MessageBox("Want to overwrite it?", YESNO, true);
                    if (answer != YES) {
                        MessageBox("Then change log file name and try again", OKAY, true);
                        mainWindow->StatusPrint("*** Info - Photometry logging remains off\n");
                        photometrySettings.logAAVSOFormat = false;
                        photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
                    } else {
                        mainWindow->StatusPrint("*** Info - Overwriting log file...\n");
                        fptr = fopen(LogFileName, "w");
                        if (fptr == nullptr) {
                            sprintf(Message, "*** WARNING - Can't create log file: %s\n", LogFileName);
                            mainWindow->StatusPrint(Message);
                            photometrySettings.logAAVSOFormat = false;
                            photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
                        } else {
                            sprintf(Message, "*** Info - Photometry log file %s is open (overwrite)\n",
                                    LogFileName);
                            mainWindow->StatusPrint(Message);
                            photometrySettings.logAAVSOFilePtr = fptr;
                            photometrySettings.AAVSOPrintHeading = true;
                        }
                    }
                } else {
                    fptr = fopen(LogFileName, "a");
                    if (fptr == nullptr) {
                        sprintf(Message, "*** WARNING - Can't open log file %s for appending...\n",
                                LogFileName);
                        mainWindow->StatusPrint(Message);
                        photometrySettings.logAAVSOFormat = false;
                        photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
                    } else {
                        sprintf(Message, "*** Info - Photometry log file %s is open (append)\n",
                                LogFileName);
                        mainWindow->StatusPrint(Message);
                        photometrySettings.logAAVSOFilePtr = fptr;
                        photometrySettings.AAVSOPrintHeading =false;
                    }
                }
            } else {
                fptr = fopen(LogFileName, "w");
                if (fptr == nullptr) {
                    sprintf(Message, "*** WARNING - Can't open log file %s for overwriting...\n",
                            LogFileName);
                    mainWindow->StatusPrint(Message);
                    photometrySettings.logAAVSOFormat = false;
                    photometrySettingsDialog->SetAAVSOFormatCheckBox(false);
                } else {
                    sprintf(Message, "*** INFO - Photometry log file %s is open (new)\n", LogFileName);
                    mainWindow->StatusPrint(Message);
                    photometrySettings.logAAVSOFilePtr = fptr;
                    photometrySettings.AAVSOPrintHeading = true;
                }
            }
        }
    }
    if (photometrySettings.AAVSOPrintHeading) {
        if (aavsoPhotoDialog == nullptr) {
            aavsoPhotoDialog = new AAVSOPhotoDialog();
            if (! aavsoPhotoDialog->ShowTheDialog())
                return;
        }

    }
}

void ShowPhotometrySettingsDialog(void) {

    if (photometrySettingsDialog == nullptr) {
        photometrySettingsDialog = new PhotometrySettingsDialog();
    }

    SetPhotometrySettingsDialogValues();
    photometrySettingsDialog->ShowTheDialog();
}


void ShowObjectListDialog(void) {

    char buffer[80];
    OBJECT obj;
    OBJNODE *optr;

    if (objectListDialog == nullptr) {
        objectListDialog = new ObjectListDialog();
    }

    // Read in object list from file in case changed

    InitObjectList(objectListFileName);

    // update the dialog components

    // Combo box

    objectListDialog->ClearObjectListComboBox();
    optr = ObjectListHead;
    while (optr != nullptr) {
        objectListDialog->AddObjectNameToList(optr->obj.name);
        optr = optr->next;
    }

    objectListDialog->SetEditCheckBox(false);

    // select object from combo box

    obj = ObjectListHead->obj;
    objectListDialog->SetComboBoxSelectedText(obj.name);

    // Display object's info

    objectListDialog->SetNameTextEdit(obj.name);
    objectListDialog->SetTypeTextEdit(obj.objectType);
    objectListDialog->SetSpectralTypeTextEdit(obj.specType);
    objectListDialog->SetVarTypeTextEdit(obj.varType);
    objectListDialog->SetRATextEdit(obj.ra);
    objectListDialog->SetDECTextEdit(obj.dec);
    sprintf(buffer, "%6.3f", obj.Mags[0]);
    objectListDialog->SetBTextEdit(buffer);
    sprintf(buffer, "%6.3f", obj.Mags[1]);
    objectListDialog->SetVTextEdit(buffer);
    sprintf(buffer, "%6.3f", obj.Mags[2]);
    objectListDialog->SetRTextEdit(buffer);
    sprintf(buffer, "%6.3f", obj.Mags[3]);
    objectListDialog->SetITextEdit(buffer);
    sprintf(buffer, "%15.10lf", obj.Period);
    objectListDialog->SetPeriodTextEdit(buffer);
    sprintf(buffer, "%15.7lf", obj.Epoch);
    objectListDialog->SetEpochTextEdit(buffer);

    ObjectListEditable = false;
    objectListDialog->ShowTheDialog();
}


void RefreshCurrentImageWindow(void) {
    currentImageWindow->repaint();
}


void RefreshPhotometryPlotWindow(void) {

    photometryPlotWindow->repaint();
}


void RefreshPhotometySettingsDialog(void) {

    photometrySettingsDialog->repaint();
}


void DoMainEvents(void) {

    QCoreApplication::processEvents();
}


void DoDarkFrameSeries(void) {

    int i, iframe, sumd, pixval;
    int d[MAXNUMDARKS], m;
    int numFrames, nrows, ncols, npixels, nbytes;
    IMAGE darkFrames[MAXNUMDARKS], *iptr;
    //   unsigned short *DFptr;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    char Message[500], FileName[300];
    //   unsigned short *savePtr;
    bool gotBias, biasNeeded, success;
    double ccd_temp, bias_temp;

    // Check if linked to camera

    if (! ccd->Linked) {
        sprintf(Message, "Can't start dark frames, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return;
    }

    /* Init controls */

    StopSeries = false;
    PauseSeries = false;

    /* Init frames */

    numFrames = darkFrameSettings.numFrames;
    nrows = darkFrameSettings.h;
    ncols = darkFrameSettings.w;
    npixels = nrows*ncols;
    nbytes = npixels * int(sizeof(unsigned short));
    for (iframe=0; iframe<numFrames; iframe++) {
        iptr = &darkFrames[iframe];
        strncpy(iptr->Filter, "C", sizeof(iptr->Filter));
        strncpy(iptr->FileName, "", sizeof(iptr->Filter));
        strncpy(iptr->ObjectName, DARK_FRAME_OBJECT_NAME, sizeof(iptr->ObjectName)-1);
        iptr->dark_frame.whichCCD = darkFrameSettings.whichCCD;
        iptr->dark_frame.binning = darkFrameSettings.binning;
        iptr->dark_frame.x = darkFrameSettings.x;
        iptr->dark_frame.y = darkFrameSettings.y;
        iptr->dark_frame.h = darkFrameSettings.h;
        iptr->dark_frame.w = darkFrameSettings.w;
        iptr->dark_frame.active = false;
        iptr->light_frame.active = false;
        iptr->saved = false;
        iptr->DoFrame[BIAS_INDEX] = false;
        iptr->DoFrame[DARK_INDEX] = true;
        iptr->DoFrame[LIGHT_INDEX] = false;
        iptr->dark_frame.CCDTemp = 999.0;
        iptr->dark_frame.exposure = darkFrameSettings.exposureTime;
        iptr->bias_frame.exposure = biasFrameSettings.exposureTime;
        iptr->dark_frame.time = time_t(0.0);
        iptr->dark_frame.frame = (ushort *) realloc(nullptr, size_t(nbytes));
        iptr->bias_frame.frame = (ushort *) realloc(nullptr, size_t(nbytes));
        iptr->light_frame.frame = iptr->dark_frame.frame;
    }

    // Set the bias frame settings

    gotBias = false;
    switch (darkFrameSettings.biasOption) {
    case CAL_OPTION_AUTOMATIC:
        break;
    case CAL_OPTION_FORCE:
        gotBias = true;
        ccd->Image.DoFrame[BIAS_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        if (darkFrameSettings.darkMethod == DARK_FRAME_METHODS::RATE) {
            sprintf(Message, "*** Fatal - Can't do dark frame rate method without a bias frame.\n");
            mainWindow->StatusPrint(Message);
            return;
        }
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    }

    /* Init expose/readout data */

    expose.ccd = ushort(darkFrameSettings.whichCCD);
    expose.abgState = 0;
    expose.exposureTime = ulong(100.0 * darkFrameSettings.exposureTime);
    expose.readoutMode = ushort(darkFrameSettings.binning);
    expose.left = ushort(darkFrameSettings.x);
    expose.top = ushort(darkFrameSettings.y);
    expose.width = ushort(darkFrameSettings.w);
    expose.height = ushort(darkFrameSettings.h);
    readout.ccd = expose.ccd;
    readout.readoutMode = ushort(darkFrameSettings.binning);
    readout.left = ushort(darkFrameSettings.x);
    readout.top = ushort(darkFrameSettings.y);
    readout.width = ushort(darkFrameSettings.w);
    readout.height = ushort(darkFrameSettings.h);

    /* Loop over exposing dark frames */

    ccd->Image.light_frame.w = darkFrameSettings.w;
    ccd->Image.light_frame.h = darkFrameSettings.h;
    if (ccd == &ImagingCCD) {
        //        DFptr = ImagingDarkFrame;
    } else if (ccd == &SpectroCCD) {
        //        DFptr = SpectroDarkFrame;
    } else {
        //        DFptr = TrackingDarkFrame;
    }
    SeriesStarted = true;
    for (iframe=0; iframe<numFrames; iframe++) {

        /* Expose dark */

        sprintf(Message, "%d", iframe+1);
        mainWindow->SetExposureNumberLabel(Message);

        iptr = &darkFrames[iframe];
        sprintf(Message, "Exposing dark frame #%d, %f sec.\n",
                iframe, darkFrameSettings.exposureTime);
        mainWindow->StatusPrint(Message);

        // Get current ccd temp

        success = GetCCDTemperature(ccd, &ccd_temp);
        if (!success) {
            mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure...\n");
            SeriesStarted = false;
            return;
        }
        iptr->dark_frame.CCDTemp = ccd_temp;

        /* Check if bias frame needed */

        if (darkFrameSettings.biasOption == CAL_OPTION_AUTOMATIC) {
            bias_temp = ccd->Image.bias_frame.CCDTemp;
            biasNeeded = ((fabs(bias_temp - ccd_temp) > MAXTEMPDIFF) ||
                          (!ccd->Image.bias_frame.active) ||
                          (darkFrameSettings.binning != ccd->Image.bias_frame.binning) ||
                          (darkFrameSettings.whichCCD != ccd->Image.bias_frame.whichCCD) ||
                          (darkFrameSettings.x != ccd->Image.bias_frame.x) ||
                          (darkFrameSettings.y != ccd->Image.bias_frame.y) ||
                          (darkFrameSettings.w != ccd->Image.bias_frame.w) ||
                          (darkFrameSettings.h != ccd->Image.bias_frame.h));
            if (biasNeeded) {
                iptr->DoFrame[BIAS_INDEX] = true;
            } else {
                iptr->DoFrame[BIAS_INDEX] = false;
            }
            gotBias = true;
        } else if (darkFrameSettings.biasOption == CAL_OPTION_FROMFILE) {
            gotBias = readBias(darkFrameSettings.BiasDir, iptr, DARK_INDEX);
            if (!gotBias) {
                sprintf(Message, "*** Warning - Couldn't find compatible bias frame\n"
                                 " in directory: %s, forcing bias frame\n", darkFrameSettings.BiasDir);
                mainWindow->StatusPrint(Message);
                iptr->DoFrame[BIAS_INDEX] = true;
                gotBias = true;
            } else {
                iptr->DoFrame[BIAS_INDEX] = false;
            }
        }
        else if (darkFrameSettings.biasOption == CAL_OPTION_FORCE) {
            gotBias = true;
            iptr->DoFrame[BIAS_INDEX] = true;
        }

        CancelCurrentAcquire = false;
        //        savePtr = iptr->dark_frame.frame;
        //        iptr->dark_frame.frame = DFptr;
        snapImaging(ccd, &expose, &readout, iptr);
        //        iptr->dark_frame.frame = savePtr;
        //        memcpy(iptr->dark_frame.frame, DFptr, size_t(nbytes));
        if (progressDialog->CancelRequested || StopSeries) {

            // Free up dark frame memory

            for (iframe=0; iframe<numFrames; iframe++) {
                free(darkFrames[iframe].dark_frame.frame);
                free(darkFrames[iframe].bias_frame.frame);
            }
            StopSeries = false;
            SeriesStarted = false;
            return;
        }

        /* subtract out the bias, and adjust the image if required */

        if (gotBias) {
            for (i = readout.width*readout.height; --i >= 0; ) {
                pixval = iptr->dark_frame.frame[i] - iptr->bias_frame.frame[i];
                if (pixval < 0)
                    pixval = 0;
                else if (pixval > 65535)
                    pixval = 65535;
                iptr->dark_frame.frame[i] = ushort(pixval);
            }
        }

        /* Display dark */

        memcpy(ccd->Image.light_frame.frame, iptr->dark_frame.frame, size_t(nbytes));
        loadImageImaging(iptr->dark_frame.frame, iptr->dark_frame.w, iptr->dark_frame.h);


        /* update frame parms */

        iptr->dark_frame.active = true;
        iptr->light_frame.active = true;
        iptr->saved = false;
        if (ccd->filterPosition <= 0) {
            iptr->Filter[0] = 'C';
        }
        else {
            iptr->Filter[0] = filterSet[ccd->filterPosition];
        }
        iptr->Filter[1] = '\000';

        /* Save dark frame if required */

        if (darkFrameSettings.saveEachFrame) {
            if (darkFrameSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
                if (darkFrameSettings.exposureTime >= 10.0) {
                    sprintf(FileName, "%s/Dark%s_%d_%03d.fits",
                            darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
                            int(darkFrameSettings.exposureTime), iframe);
                } else {
                    sprintf(FileName, "%s/Dark%s_%dms_%03d.fits",
                            darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
                            int(darkFrameSettings.exposureTime*1000), iframe);
                }
            } else {
                sprintf(FileName, "%s/Dark%s_%03d.fits", darkFrameSettings.imageDir,
                        binningString[iptr->dark_frame.binning], iframe);
            }
            strncpy(iptr->dark_frame.UT, "", sizeof(iptr->dark_frame.UT)-1);
            strncpy(iptr->dark_frame.UTDATE, "", sizeof(iptr->dark_frame.UTDATE)-1);
            writeFITS(iptr, DARK_INDEX, FileName, iptr->ObjectName);
        }
    }

    /* Combine dark frames */

    for (i=npixels; --i>=0; ) {
        sumd = 0;
        for (iframe=0; iframe<numFrames; iframe++) {
            iptr = &darkFrames[iframe];
            d[iframe] = iptr->dark_frame.frame[i];
            sumd += d[iframe];
        }
        if (darkFrameSettings.combineMethod == 1) {
            m = imedian(d, numFrames);
        } else {
            m = int(double(sumd)/numFrames);
        }
        ccd->Image.dark_frame.frame[i] = ushort(m);
    }
    ccd->Image.dark_frame.active = true;
    ccd->Image.dark_frame.whichCCD = darkFrameSettings.whichCCD;
    ccd->Image.dark_frame.binning = darkFrameSettings.binning;
    ccd->Image.dark_frame.x = darkFrameSettings.x;
    ccd->Image.dark_frame.y = darkFrameSettings.y;
    ccd->Image.dark_frame.w = darkFrameSettings.w;
    ccd->Image.dark_frame.h = darkFrameSettings.h;
    ccd->Image.dark_frame.exposure = darkFrameSettings.exposureTime;
    ccd->Image.dark_frame.CCDTemp = darkFrames[numFrames/2].dark_frame.CCDTemp;
    ccd->Image.dark_frame.AirTemp = darkFrames[numFrames/2].dark_frame.AirTemp;
    ccd->Image.dark_frame.focusPosition = darkFrames[numFrames/2].dark_frame.focusPosition;
    if (ccd->filterPosition <= 0) {
        ccd->Image.Filter[0] = 'C';
    } else {
        ccd->Image.Filter[0] = filterSet[ccd->filterPosition];
    }
    ccd->Image.Filter[1] = '\000';

    /* Write out combined dark frame */

    iptr = &ccd->Image;
    if (darkFrameSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
        if (darkFrameSettings.exposureTime >= 10.0) {
            sprintf(FileName, "%s/Dark%s_%d.fits",
                    darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
                    int(darkFrameSettings.exposureTime));
        } else {
            sprintf(FileName, "%s/Dark%s_%dms.fits",
                    darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning],
                    int(darkFrameSettings.exposureTime*1000));
        }
    } else {
        sprintf(FileName, "%s/Dark%s.fits", darkFrameSettings.imageDir, binningString[iptr->dark_frame.binning]);
    }
    strncpy(iptr->dark_frame.UT, "", sizeof(ccd->Image.dark_frame.UT)-1);
    strncpy(iptr->dark_frame.UTDATE, "", sizeof(ccd->Image.dark_frame.UTDATE)-1);
    strncpy(ccd->Image.ObjectName, DARK_FRAME_OBJECT_NAME, sizeof(ccd->Image.ObjectName)-1);
    iptr->dark_frame.time = darkFrames[0].dark_frame.time;
    writeFITS(&ccd->Image, DARK_INDEX, FileName, ccd->Image.ObjectName);

    // Display combined dark frame

    memcpy(iptr->light_frame.frame, iptr->dark_frame.frame, size_t(nbytes));
    loadImageImaging(iptr->dark_frame.frame, iptr->dark_frame.w, iptr->dark_frame.h);

    // Free up dark frame memory

    for (iframe=0; iframe<numFrames; iframe++) {
        free(darkFrames[iframe].dark_frame.frame);
        free(darkFrames[iframe].bias_frame.frame);
    }
    SeriesStarted = false;

    return;
}


void DoBiasFrameSeries(void) {

    int iframe, sumd, i;
    int b[MAXNUMBIASES], m;
    int numFrames;
    size_t nrows, ncols;
    size_t npixels, nbytes;
    IMAGE biasFrames[MAXNUMBIASES], *iptr;
//    unsigned short *BFptr;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    char Message[160], FileName[300];
//    unsigned short *savePtr;

    // Check if linked to camera

    if (!ccd->Linked) {
        sprintf(Message, "Can't start bias frames, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return;
    }

    /* Init controls */

    StopSeries = false;
    PauseSeries = false;

    /* Init frames */

    numFrames = biasFrameSettings.numFrames;
    nrows = size_t(biasFrameSettings.h);
    ncols = size_t(biasFrameSettings.w);
    npixels = nrows*ncols;
    nbytes = npixels * sizeof(unsigned short);
    for (iframe = 0; iframe<numFrames; iframe++) {
        iptr = &biasFrames[iframe];
        strncpy(iptr->Filter, "C", sizeof(iptr->Filter));
        strncpy(iptr->FileName, "", sizeof(iptr->Filter));
        strncpy(iptr->ObjectName, BIAS_FRAME_OBJECT_NAME, sizeof(iptr->ObjectName)-1);
        iptr->bias_frame.whichCCD = biasFrameSettings.whichCCD;
        iptr->bias_frame.binning = biasFrameSettings.binning;
        iptr->bias_frame.x = biasFrameSettings.x;
        iptr->bias_frame.y = biasFrameSettings.y;
        iptr->bias_frame.h = biasFrameSettings.h;
        iptr->bias_frame.w = biasFrameSettings.w;
        iptr->bias_frame.active = false;
        iptr->dark_frame.active = false;
        iptr->light_frame.active = false;
        iptr->saved = false;
        iptr->DoFrame[BIAS_INDEX] = true;
        iptr->DoFrame[DARK_INDEX] = false;
        iptr->DoFrame[LIGHT_INDEX] = false;
        iptr->bias_frame.CCDTemp = 999.0;
        iptr->bias_frame.exposure = biasFrameSettings.exposureTime;
        iptr->bias_frame.time = time_t(0.0);
        iptr->bias_frame.frame = (ushort *) realloc(nullptr, nbytes);
        iptr->light_frame.frame = iptr->dark_frame.frame = iptr->bias_frame.frame;
    }

    /* Init expose/readout data */

    expose.ccd = ushort(biasFrameSettings.whichCCD);
    expose.abgState = 0;
    expose.exposureTime = ushort(100.0 * biasFrameSettings.exposureTime);
    expose.readoutMode = ushort(biasFrameSettings.binning);
    expose.left = ushort(biasFrameSettings.x);
    expose.top = ushort(biasFrameSettings.y);
    expose.width = ushort(biasFrameSettings.w);
    expose.height = ushort(biasFrameSettings.h);
    readout.ccd = expose.ccd;
    readout.readoutMode = ushort(biasFrameSettings.binning);
    readout.left = ushort(biasFrameSettings.x);
    readout.top = ushort(biasFrameSettings.y);
    readout.width = ushort(biasFrameSettings.w);
    readout.height = ushort(biasFrameSettings.h);

    /* Loop over exposing bias frames */

    ccd->Image.light_frame.w = biasFrameSettings.w;
    ccd->Image.light_frame.h = biasFrameSettings.h;
    if (ccd == &ImagingCCD) {
//        BFptr = ImagingBiasFrame;
    } else if (ccd == &SpectroCCD) {
//        BFptr = SpectroBiasFrame;
    } else {
//        BFptr = TrackingDarkFrame;
    }
    SeriesStarted = true;
    iptr = nullptr;
    for (iframe = 0; iframe<numFrames; iframe++) {

        /* Expose bias */

        sprintf(Message, "%d", iframe + 1);
        mainWindow->SetExposureNumberLabel(Message);

        iptr = &biasFrames[iframe];
        sprintf(Message, "Exposing bias frame #%d, %f sec.\n",
            iframe, biasFrameSettings.exposureTime);
        mainWindow->StatusPrint(Message);
        CancelCurrentAcquire = false;
//        savePtr = iptr->bias_frame.frame;
//        iptr->bias_frame.frame = BFptr;
        snapImaging(ccd, &expose, &readout, iptr);
//        iptr->bias_frame.frame = savePtr;
//        memcpy(iptr->bias_frame.frame, BFptr, nbytes);
        if (progressDialog->CancelRequested || StopSeries) {

            // Free up bias frame memory

            for (iframe = 0; iframe<numFrames; iframe++) {
                free(biasFrames[iframe].bias_frame.frame);
            }
            StopSeries = false;
            SeriesStarted = false;
            return;
        }

        /* Display bias */

        memcpy(ccd->Image.light_frame.frame, iptr->bias_frame.frame, nbytes);
        loadImageImaging(iptr->bias_frame.frame, iptr->bias_frame.w, iptr->bias_frame.h);

        /* update frame parms */

        iptr->bias_frame.active = true;
        iptr->bias_frame.active = true;
        iptr->saved = false;
        if (ccd->filterPosition <= 0) {
            iptr->Filter[0] = 'C';
        } else {
            iptr->Filter[0] = filterSet[ccd->filterPosition];
        }
        iptr->Filter[1] = '\000';

        /* Save bias frame if required */

        if (biasFrameSettings.saveEachFrame) {
            sprintf(FileName, "%s/Bias%s_%03d.fits",
                    biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning], iframe);
//            if (biasFrameSettings.exposureTime >= 10.0) {
//                sprintf(FileName, "%s/Bias%s_%d_%03d.fits",
//                    biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//                    int(biasFrameSettings.exposureTime), iframe);
//            } else {
//                sprintf(FileName, "%s/Bias%s_%dms_%03d.fits",
//                    biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//                    int(biasFrameSettings.exposureTime * 1000), iframe);
//            }
            strncpy(iptr->bias_frame.UT, "", sizeof(iptr->bias_frame.UT)-1);
            strncpy(iptr->bias_frame.UTDATE, "", sizeof(iptr->bias_frame.UTDATE)-1);
            iptr->bias_frame.active = true;
            writeFITS(iptr, BIAS_INDEX, FileName, iptr->ObjectName);
        }
    }

    /* Combine bias frames */

    for (i = int(npixels); --i >= 0; ) {
        sumd = 0;
        for (iframe = 0; iframe<numFrames; iframe++) {
            iptr = &biasFrames[iframe];
            b[iframe] = iptr->bias_frame.frame[i];
            sumd += b[iframe];
        }
        if (biasFrameSettings.combineMethod == 1) {
            m = imedian(b, numFrames);
        }
        else {
            m = int(double(sumd) / numFrames);
        }
        ccd->Image.bias_frame.frame[i] = ushort(m);
    }
    ccd->Image.bias_frame.active = true;
    ccd->Image.bias_frame.whichCCD = biasFrameSettings.whichCCD;
    ccd->Image.bias_frame.binning = biasFrameSettings.binning;
    ccd->Image.bias_frame.x = biasFrameSettings.x;
    ccd->Image.bias_frame.y = biasFrameSettings.y;
    ccd->Image.bias_frame.w = biasFrameSettings.w;
    ccd->Image.bias_frame.h = biasFrameSettings.h;
    ccd->Image.bias_frame.exposure = biasFrameSettings.exposureTime;
    ccd->Image.bias_frame.CCDTemp = biasFrames[numFrames / 2].bias_frame.CCDTemp;
    ccd->Image.bias_frame.AirTemp = biasFrames[numFrames / 2].bias_frame.AirTemp;
    ccd->Image.bias_frame.focusPosition = biasFrames[numFrames / 2].bias_frame.focusPosition;

    /* Write out combined bias frame */

    iptr = &ccd->Image;
    sprintf(FileName, "%s/Bias%s.fits",
            biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning]);
//    if (biasFrameSettings.exposureTime >= 10.0) {
//        sprintf(FileName, "%s/Bias%s_%d.fits",
//            biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//            int(biasFrameSettings.exposureTime));
//    } else {
//        sprintf(FileName, "%s/Bias%s_%dms.fits",
//            biasFrameSettings.imageDir, binningString[iptr->bias_frame.binning],
//            int(biasFrameSettings.exposureTime * 1000));
//    }
    strncpy(ccd->Image.bias_frame.UT, "", sizeof(iptr->bias_frame.UT)-1);
    strncpy(ccd->Image.bias_frame.UTDATE, "", sizeof(iptr->bias_frame.UTDATE)-1);
    strncpy(ccd->Image.ObjectName, BIAS_FRAME_OBJECT_NAME, sizeof(ccd->Image.ObjectName)-1);
    iptr->bias_frame.time = biasFrames[0].bias_frame.time;
    iptr->bias_frame.active = true;
    writeFITS(&ccd->Image, BIAS_INDEX, FileName, ccd->Image.ObjectName);

    // Display combined bias frame

    memcpy(iptr->light_frame.frame, iptr->bias_frame.frame, nbytes);
    loadImageImaging(iptr->bias_frame.frame, iptr->bias_frame.w, iptr->bias_frame.h);

    // Free up bias frame memory

    for (iframe = 0; iframe<numFrames; iframe++) {
        free(biasFrames[iframe].dark_frame.frame);
    }
    SeriesStarted = false;

    return;

}


int imedian(int *data, int num) {

    int max, i, j, jmax;
    int list[100], temp[100];

    memcpy(temp, data, ulong(num)*sizeof(int));
    jmax = 0;
    for (i=0; i<num; i++) {
        max = 0;
        for (j=0; j<num; j++) {
            if (temp[j] > max) {
                jmax = j;
                max = temp[j];
            }
        }
        list[i] = max;
        temp[jmax] = 0;
    }
    return list[num/2];
}

/*
bool GetAFolder(const char *description, char *folder) {

    QString buffer, InitFolder;

    buffer = QString(description);
    InitFolder = QString(folder);

    QString dirPath = QFileDialog::getExistingDirectory(nullptr, buffer, InitFolder);

    return true;
}
*/

void DoFlatFrameSeries(void) {

    unsigned short *saveptr;
    bool darkNeeded, biasNeeded, gotDark, gotBias, success;
    int iframe, sumd, ifilter, status;
    int pixval;
    int numFrames, nrows, ncols;
    size_t npixels, nbytes;
    double sumpixval;
    int d[MAXNUMFLATS], m, darkPix;
    double eTime, meanpixval, normpixval;
    FLATNODE *ffptr, *next;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    char Message[500], FileName[300];
    double ccd_temp=0, dark_temp=0, bias_temp=0;

    /* Check if linked to camera */

    if (!ccd->Linked) {
        sprintf(Message, "Can't start flat frames, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return;
    }

    // Init control flags

    PauseSeries = false;
    StopSeries = false;

    // Set general settings

    ccd->FlatImage.DoFrame[DARK_INDEX] = true;
    ccd->FlatImage.DoFrame[LIGHT_INDEX] = true;
    ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
    ccd->FlatImage.light_frame.binning = flatFrameSettings.binning;
    ccd->FlatImage.light_frame.whichCCD = flatFrameSettings.whichCCD;
    ccd->FlatImage.light_frame.x = ccd->Image.light_frame.x = flatFrameSettings.x;
    ccd->FlatImage.light_frame.y = ccd->Image.light_frame.y = flatFrameSettings.y;
    ccd->FlatImage.light_frame.w = ccd->Image.light_frame.w = flatFrameSettings.w;
    ccd->FlatImage.light_frame.h = ccd->Image.light_frame.h = flatFrameSettings.h;
    strncpy(ccd->FlatImage.ObjectName, FLAT_FRAME_OBJECT_NAME, sizeof(ccd->FlatImage.ObjectName)-1);

    // Set the bias frame settings

    gotBias = false;
    switch (flatFrameSettings.biasOption) {
        case CAL_OPTION_AUTOMATIC:
            break;
        case CAL_OPTION_FORCE:
            gotBias = true;
            ccd->FlatImage.DoFrame[BIAS_INDEX] = true;
            break;
        case CAL_OPTION_FROMFILE:
            ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
            break;
        case CAL_OPTION_DONTDO:
            if (singleSettings.darkMethod == DARK_FRAME_METHODS::RATE) {
                sprintf(Message, "*** Fatal - Can't do dark frame rate method without a bias frame.\n");
                mainWindow->StatusPrint(Message);
                return;
            }
            gotBias = false;
            ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
            break;
    }

    // Set the dark frame settings

    gotDark = false;
    switch (flatFrameSettings.darkOption) {
    case CAL_OPTION_AUTOMATIC:
        break;
    case CAL_OPTION_FORCE:
        gotDark = true;
        ccd->FlatImage.DoFrame[DARK_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->FlatImage.DoFrame[DARK_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        gotDark = false;
        ccd->FlatImage.DoFrame[DARK_INDEX] = false;
        break;
    }

    /* Init frames */

    numFrames = flatFrameSettings.numFrames;
    nrows = flatFrameSettings.h;
    ncols = flatFrameSettings.w;
    npixels = size_t(nrows*ncols);
    nbytes = npixels * sizeof(unsigned short);

    /* If reusing dark frame, copy it from Image frame if active */

    if ((flatFrameSettings.darkOption == CAL_OPTION_AUTOMATIC) && (ccd->Image.dark_frame.active)) {
        saveptr = ccd->FlatImage.dark_frame.frame;
        memcpy(&ccd->FlatImage.dark_frame, &ccd->Image.dark_frame, sizeof(FRAME));
        ccd->FlatImage.dark_frame.frame = saveptr;
        memcpy(ccd->FlatImage.dark_frame.frame, ccd->Image.dark_frame.frame, nbytes);
    }

    /* Init expose/readout data */

    expose.ccd = ushort(flatFrameSettings.whichCCD);
    expose.abgState = 0;
    expose.readoutMode = ushort(flatFrameSettings.binning);
    expose.left = ushort(flatFrameSettings.x);
    expose.top = ushort(flatFrameSettings.y);
    expose.width = ushort(flatFrameSettings.w);
    expose.height = ushort(flatFrameSettings.h);
    readout.ccd = expose.ccd;
    readout.readoutMode = ushort(flatFrameSettings.binning);
    readout.left = ushort(flatFrameSettings.x);
    readout.top = ushort(flatFrameSettings.y);
    readout.width = ushort(flatFrameSettings.w);
    readout.height = ushort(flatFrameSettings.h);

    /* Loop over exposing flat frames */

    SeriesStarted = true;
    for (ifilter=0; ifilter<NUMFILTERS; ifilter++) {

        /* If filter not required, skip it */

        if (! flatFrameSettings.filterSeq.Use[ifilter])
            continue;

        sprintf(Message, "*** Info - Doing filter: %c, exposures: %7.2f sec\n",
            filterSet[ifilter], flatFrameSettings.filterSeq.exposures[ifilter]);
        mainWindow->StatusPrint(Message);
        sprintf(Message, "Running Flats: %c", filterSet[ifilter]);
        mainWindow->SetCurrentSeriesStatusLabel(Message);

        /* Set the filter position */

        int position = ifilter+1;
        doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
        usleep(1000000);

        for (iframe=0; iframe<numFrames; iframe++) {

            sprintf(Message, "%d", iframe+1);
            mainWindow->SetExposureNumberLabel(Message);

            // Get current ccd temp

            ccd_temp = 0;
            success = GetCCDTemperature(ccd, &ccd_temp);
            if (!success) {
                mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure...\n");
                SeriesStarted = false;
                return;
            }
            ccd->FlatImage.light_frame.CCDTemp = ccd_temp;

            // Get current air temp

            double airTemp;
            success = doFocuserGetTemperature(&airTemp);
            if (!success) {
                mainWindow->StatusPrint("*** WARNING - Can't get air temperature from focuser.\n");
                airTemp = -999.0;
            }
            ccd->FlatImage.light_frame.AirTemp = airTemp;

            // Get current focus position

            int focusPosition;
            success = doFocuserGetPosition(&focusPosition);
            if (!success) {
                mainWindow->StatusPrint("*** WARNING - Can't get focuser position.\n");
                focusPosition = -9999.0;
            }
            ccd->FlatImage.light_frame.focusPosition = focusPosition;

            /* Check if bias frame needed */

            eTime = flatFrameSettings.filterSeq.exposures[ifilter];
            if (flatFrameSettings.biasOption == CAL_OPTION_AUTOMATIC) {
                bias_temp = ccd->FlatImage.bias_frame.CCDTemp;
                biasNeeded = ((fabs(bias_temp-ccd_temp) > MAXTEMPDIFF) ||
                              (! ccd->FlatImage.bias_frame.active) ||
                              (flatFrameSettings.binning != ccd->FlatImage.bias_frame.binning) ||
                              (flatFrameSettings.whichCCD != ccd->FlatImage.bias_frame.whichCCD) ||
                              (flatFrameSettings.x != ccd->FlatImage.bias_frame.x) ||
                              (flatFrameSettings.y != ccd->FlatImage.bias_frame.y) ||
                              (flatFrameSettings.w != ccd->FlatImage.bias_frame.w) ||
                              (flatFrameSettings.h != ccd->FlatImage.bias_frame.h));
                if (biasNeeded) {
                    ccd->FlatImage.DoFrame[BIAS_INDEX] = true;
                } else {
                    ccd->FlatImage.DoFrame[BIAS_INDEX] = false;
                }
                gotBias = true;
            } else if (flatFrameSettings.biasOption == CAL_OPTION_FROMFILE) {
                ccd->FlatImage.light_frame.exposure = eTime;
                ccd->FlatImage.bias_frame.exposure = biasFrameSettings.exposureTime;
                gotBias = readBias(flatFrameSettings.BiasDir, &ccd->FlatImage, LIGHT_INDEX);
                if (! gotBias) {
                    sprintf(Message, "*** Warning - Couldn't find compatible bias frame\n"
                        " in directory: %s, aborting\n", flatFrameSettings.BiasDir);
                    mainWindow->StatusPrint(Message);
                    FlatFrameHead = nullptr;
                    SeriesStarted = false;
                    return;
                 } else {
                    ccd->Image.DoFrame[BIAS_INDEX] = false;
                }
            }

            /* Check if dark frame needed */

            if (flatFrameSettings.darkOption == CAL_OPTION_AUTOMATIC) {
                dark_temp = ccd->FlatImage.dark_frame.CCDTemp;
                darkNeeded = ((fabs(dark_temp - ccd_temp) > MAXTEMPDIFF) ||
                    (!ccd->FlatImage.dark_frame.active) ||
                    (abs(ccd->FlatImage.dark_frame.exposure-eTime) < 0.01) ||
                    (flatFrameSettings.binning != ccd->FlatImage.dark_frame.binning) ||
                    (flatFrameSettings.whichCCD != ccd->FlatImage.dark_frame.whichCCD) ||
                    (flatFrameSettings.x != ccd->FlatImage.dark_frame.x) ||
                    (flatFrameSettings.y != ccd->FlatImage.dark_frame.y) ||
                    (flatFrameSettings.w != ccd->FlatImage.dark_frame.w) ||
                    (flatFrameSettings.h != ccd->FlatImage.dark_frame.h));
                if (darkNeeded) {
                    ccd->FlatImage.DoFrame[DARK_INDEX] = true;
                } else {
                    ccd->FlatImage.DoFrame[DARK_INDEX] = false;
                }
                gotDark = true;
            } else if (flatFrameSettings.darkOption == CAL_OPTION_FROMFILE) {
                ccd->FlatImage.light_frame.exposure = eTime;
                gotDark = readDark(flatFrameSettings.DarkDir, flatFrameSettings.darkMethod, &ccd->FlatImage);
                if (!gotDark) {
                    sprintf(Message, "*** Warning - Couldn't find compatible dark frame\n"
                        " in directory: %s, aborting\n", flatFrameSettings.DarkDir);
                    mainWindow->StatusPrint(Message);
                    FlatFrameHead = nullptr;
                    SeriesStarted = false;
                    return;
                } else {
                    ccd->Image.DoFrame[DARK_INDEX] = false;
                }
            }

            /* Expose flat */

            expose.exposureTime = ushort(100.0 * eTime);
            CancelCurrentAcquire = false;
            progressDialog->CancelRequested = false;
            snapImaging(ccd, &expose, &readout, &ccd->FlatImage);
            if (progressDialog->CancelRequested || StopSeries) {
                ffptr = FlatFrameHead;    /* Free flat frame memory */
                while (ffptr != nullptr) {
                    next = ffptr->next;
                    if (ffptr->Image.light_frame.frame != nullptr) {
                        free(ffptr->Image.light_frame.frame);
                    }
                    if (ffptr->Image.dark_frame.frame != nullptr) {
                        free(ffptr->Image.dark_frame.frame);
                    }
                    free(ffptr);
                    ffptr = next;
                }
                FlatFrameHead = nullptr;
                SeriesStarted = false;
                return;
            }

            /* subtract out the bias, and adjust the image if required */

            if (gotBias) {
                for (long i = readout.width*readout.height; --i >= 0; ) {
                    pixval = ccd->FlatImage.light_frame.frame[i] - ccd->FlatImage.bias_frame.frame[i];
                    if (pixval < 0)
                        pixval = 0;
                    else if (pixval > 65535)
                        pixval = 65535;
                    ccd->FlatImage.light_frame.frame[i] = ushort(pixval);
                }
            }

            /* subtract out the dark, and adjust the image if required */

            if (gotDark) {
                for (long i = readout.width*readout.height; --i >= 0; ) {
                    if (flatFrameSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
                        darkPix = ccd->FlatImage.dark_frame.frame[i];
                    } else {
                        darkPix = ccd->FlatImage.dark_frame.frame[i] * ccd->FlatImage.light_frame.exposure/ccd->FlatImage.dark_frame.exposure;
                    }
                    pixval = ccd->FlatImage.light_frame.frame[i] - darkPix;
                    if (pixval < 0)
                        pixval = 0;
                    else if (pixval > 65535)
                        pixval = 65535;
                    ccd->FlatImage.light_frame.frame[i] = ushort(pixval);
                }
            }

            /* Save current flat in memory */

            if (FlatFrameHead == nullptr) {
                FlatFrameHead = (FLATNODE *) malloc(sizeof(FLATNODE));
                ffptr = FlatFrameHead;
                ffptr->next = nullptr;
            } else {
                ffptr = FlatFrameHead;
                while (ffptr->next != nullptr)
                    ffptr = ffptr->next;
                ffptr->next = (FLATNODE *) malloc(sizeof(FLATNODE));
                ffptr = ffptr->next;
                ffptr->next = nullptr;
            }
            memcpy(&ffptr->Image, &ccd->FlatImage, sizeof(IMAGE));
            ffptr->Image.light_frame.frame = (ushort *) malloc(nbytes);
            memcpy(ffptr->Image.light_frame.frame, ccd->FlatImage.light_frame.frame, nbytes);
            ffptr->Image.dark_frame.frame = (ushort *) malloc(nbytes);
            memcpy(ffptr->Image.dark_frame.frame, ccd->FlatImage.dark_frame.frame, nbytes);
            ffptr->Image.saved = false;
            ffptr->Image.Filter[0] = filterSet[ifilter];
            ffptr->Image.Filter[1] = '\000';

            /* Normalize flat using mean */

            sumpixval = 0.0;
            for (long i = readout.width*readout.height; --i >= 0; ) {
                sumpixval += ffptr->Image.light_frame.frame[i];
            }
            meanpixval = double(sumpixval) / (readout.width*readout.height);

            int numDeviants = 0;
            for (long i = readout.width*readout.height; --i >= 0; ) {
                normpixval = double(ffptr->Image.light_frame.frame[i]) / meanpixval;
                if (normpixval > 6.0) {
                    numDeviants++;
                    if (numDeviants < 5)
                        mainWindow->StatusPrint("*** WARNING - Got > 6.0 while normalizing flat\n");
                    normpixval = 6.0;
                }
                ffptr->Image.light_frame.frame[i] = ushort(normpixval * 10000.0);
            }

            /* Display flat */

            loadImageImaging(ffptr->Image.light_frame.frame, ffptr->Image.light_frame.w,
                             ffptr->Image.light_frame.h);

            /* Save flat frame if required */

            if (flatFrameSettings.saveEachFrame) {
                sprintf(FileName, "%s/Flat%s%03d%c.fits", flatFrameSettings.imageDir,
                        binningString[ffptr->Image.light_frame.binning],
                        iframe, filterSet[ifilter]);
                ffptr->Image.light_frame.UT[0] = '\0';
                ffptr->Image.light_frame.UTDATE[0] = '\0';
                writeFITS(&ffptr->Image, LIGHT_INDEX, FileName, ffptr->Image.ObjectName);
            }

            /* Save dark frame if required */

            if ((flatFrameSettings.saveEachDark) && (flatFrameSettings.darkOption != 4)) {
                sprintf(FileName, "%s/Dark%s%03d%c.fits", flatFrameSettings.imageDir,
                        binningString[ffptr->Image.dark_frame.binning],
                        iframe, filterSet[ifilter]);
                ffptr->Image.dark_frame.UT[0] = '\0';
                ffptr->Image.dark_frame.UTDATE[0] = '\0';
                writeFITS(&ffptr->Image, DARK_INDEX, FileName, DARK_FRAME_OBJECT_NAME);
            }
        }

        /* Combine flat frames */

        for (long i=long(npixels); --i>=0; ) {
            sumd = 0;
            ffptr = FlatFrameHead;
            iframe = 0;
            while (ffptr != nullptr) {
                d[iframe] = ffptr->Image.light_frame.frame[i];
                sumd += d[iframe++];
                ffptr = ffptr->next;
            }
            m = 0;
            if (flatFrameSettings.combineMethod == 1) {
                m = imedian(d, numFrames);
            } else if (flatFrameSettings.combineMethod == 2) {
                m = int(double(sumd)/numFrames);
            } else if (flatFrameSettings.combineMethod == 3) {
                m = int(sumd);
            }
            ccd->FlatImage.light_frame.frame[i] = ushort(m);
        }

        /* Update current flat frame in memory */

        ccd->FlatImage.light_frame.whichCCD = flatFrameSettings.whichCCD;
        ccd->FlatImage.light_frame.binning = flatFrameSettings.binning;
        ccd->FlatImage.light_frame.x = flatFrameSettings.x;
        ccd->FlatImage.light_frame.y = flatFrameSettings.y;
        ccd->FlatImage.light_frame.w = flatFrameSettings.w;
        ccd->FlatImage.light_frame.h = flatFrameSettings.h;
        ccd->FlatImage.light_frame.active = true;
        ccd->FlatImage.Filter[0] = filterSet[ifilter];
        ccd->FlatImage.Filter[1] = 0;

        /* Write out combined flat frame */

        sprintf(FileName, "%s/Flat%s%c.fits", flatFrameSettings.imageDir,
                binningString[flatFrameSettings.binning], filterSet[ifilter]);
        ccd->FlatImage.light_frame.UT[0] = '\0';
        ccd->FlatImage.light_frame.UTDATE[0] = '\0';
        writeFITS(&ccd->FlatImage, LIGHT_INDEX, FileName, ccd->FlatImage.ObjectName);

        /* Free flat frame memory */

        ffptr = FlatFrameHead;
        while (ffptr != nullptr) {
            next = ffptr->next;
            if (ffptr->Image.light_frame.frame != nullptr) {
                free(ffptr->Image.light_frame.frame);
            }
            if (ffptr->Image.dark_frame.frame != nullptr) {
                free(ffptr->Image.dark_frame.frame);
            }
            free(ffptr);
            ffptr = next;
        }
        FlatFrameHead = nullptr;
    }

    /* Save last dark frame, it might be useful */

    if (ccd->FlatImage.dark_frame.active) {
//		ccd->Image.dark_frame.frame = (unsigned short *) realloc(ccd->Image.dark_frame.frame, nbytes);
        saveptr = ccd->Image.dark_frame.frame;
        memcpy(&ccd->Image.dark_frame,&ccd->FlatImage.dark_frame, sizeof(FRAME));
        ccd->Image.dark_frame.frame = saveptr;
        memcpy(ccd->Image.dark_frame.frame,ccd->FlatImage.dark_frame.frame, nbytes);
    }

    /* Display combined flat */

    loadImageImaging(ccd->Image.light_frame.frame, ccd->FlatImage.light_frame.w, ccd->Image.light_frame.h);
    SeriesStarted = false;

    return;
}


/*=======================================================================}
{*  Procedure julian_day                                                *}
{*  Calling Parameters: None                                            *}
{*  Return Parameters: jd                                               *}
{*  Reference: "Astronomical Algorithms"  Page 59                       *}
{*  Description: JULIAN_DAY returns the julian day for the current      *}
{*    system calendar date and time.                                    *}
{*======================================================================*/

void JulianDay(int year, int month, int day, int hour, int minute,
           int second, int sec100, double *jd) {

    int A, B, m, y;
    double d;

    DecimalDay(day,hour,minute,second,sec100,&d);
    month++;  // correct for 0-11 instead of 1-12
    if (month > 2) {
        y = year;
        m = month;
    } else {
        y = year-1;  // was y = year - 1
        m = month+12;  // was m = month + 12;
    }

    A = y / 100;

    if ((year <= 1582) ||
            ((year == 1582) &&
             ((month <= 10) ||
              ((month == 10) && (day <= 4)))))
        B = 0;
    else
        B = 2 - A + A / 4;

    *jd = floor(365.25 * (y + 4716)) +
            floor(30.6001 * (m + 1)) + d + B - 1524.5;
}


/*=======================================================================}
{*  Procedure decimal_day                                               *}
{*  Calling Parameters: none                                            *}
{*  Return Parameters: dec_day                                          *}
{*  Reference: David Genet                                              *}
{*  Description: DECIMAL_DAY returns the day and the fractional part    *}
{*     of a day for the current system date and time.                   *}
{*======================================================================*/

void DecimalDay(int day, int hour, int minute, int second, int sec100,
        double *DecDay) {

    double FracDay;
    long int TempHour;

    TempHour = long(hour);    //for the muliplication by 3600 to prevent overflow
    FracDay  = (TempHour*3600.0+minute*60.0+second+sec100/100.0)/86400.0;
    *DecDay = day+FracDay;
}


/*=======================================================================}
{*  Procedure LMST                                                      *}
{*  Calling Parameters: None                                            *}
{*  Return Parameters: lst                                              *}
{*  Reference: "Astronomical Algorithms"  Page 83 Formulas 11.1 & 11.4  *}
{*  Description: LMST returns the current mean sidereal time for the    *}
{*    location specified by the global variable site_longitude and the  *}
{*    passed julian date.                                               *}
{*======================================================================*/

void lmst(double julian_date, double *lst) {

#define num1 280.46061837

    double t; // number of Julian centuries since j2000
    double Theta, Theta1; // IAU convention for mean sidereal time at Greenwhich at 0h UT
    double num2, num3, num4, gmst;
    long x;

    t = (julian_date-2451545.0)/36525.0;
    num2 = 360.98564736629*(julian_date-2451545.0);
    num3 = t*t*0.000387933;
    num4 = -(t*t*t)/38710000.0;
    Theta1 = num1+num2+num3+num4;

    Theta = 0;
    if (Theta1 < 0) {
        x = long(-floor(Theta1/360.0) - 1);
        Theta = ((x+1)*360)+Theta1;
    }

    if (Theta1 >= 360.0) {
        x = long(floor(Theta1/360.0));
        Theta = Theta1 - (x*360);
    }

    gmst = Theta/15.0;
    *lst  = gmst-(ObsSettings.longitude/15.0);

    // convert from Greenwich mean sidereal time to local mean sidereal
    // time and also convert from degrees to hours

    if (*lst<0) *lst = *lst+24.0;
    if (*lst>=24.0) *lst = *lst-24.0;
}


void ShowAstrometryWindow(void) {

    char Message[160], buffer[80];
    int hours, mins, degs;
    double secs;

    mainWindow->StatusPrint("*** Info - Loading image into astrometry window.\n");
    usleep(500000);
    loadImageAstrometry(ccd->Image.light_frame.frame, ccd->Image.light_frame.x,
         ccd->Image.light_frame.y, ccd->Image.light_frame.w,
         ccd->Image.light_frame.h, ccd->Image.light_frame.binning);
    astrometryWindow->ClearImageFlippedCheckBoxes();

    if (plateSolution.status == 0) {
        astrometryWindow->SetSolutionStatusLabel("Okay");
        sprintf(buffer, "%f", plateSolution.coeffs[0]);
        astrometryWindow->SetALabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[1]);
        astrometryWindow->SetBLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[2]);
        astrometryWindow->SetCLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[3]);
        astrometryWindow->SetDLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[4]);
        astrometryWindow->SetELabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[5]);
        astrometryWindow->SetFLabel(buffer);
        plateSolution.PixelScale = (plateSolution.coeffs[1]*15.0*3600.0*cos(plateSolution.coeffs[3]*DEG2RAD)
            - plateSolution.coeffs[5]*3600.0)/2.0;
        sprintf(buffer, "%f \"/pixel", plateSolution.PixelScale);
        astrometryWindow->SetScaleLabel(buffer);
        Pixel2Equatorial(ccd->Image.light_frame.w/2.0, ccd->Image.light_frame.h/2.0,
            &plateSolution.FieldCenterRA, &plateSolution.FieldCenterDEC);
        ConvertRAtoHMS(plateSolution.FieldCenterRA, &hours, &mins, &secs);
        sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
        astrometryWindow->SetImageCurrentPositionRALabel(buffer);
        ConvertDECtoDMS(plateSolution.FieldCenterDEC, &degs, &mins, &secs);
        sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
        astrometryWindow->SetImageCurrentPositionDECLabel(buffer);
    } else {
        plateStars.numStars = 0;
        refStars.numStars = 0;
    }
    mainWindow->StatusPrint("*** Info - Searching stellar database for stars in image field.\n");
    usleep(500000);
    loadRefChartAstrometry(&ccd->Image);
    sprintf(Message, "*** Info - Found %d reference stars\n", refStars.numStars);
    mainWindow->StatusPrint(Message);
    astrometryWindow->SetStarChartImage(astrometryWindow->StarChartImage);

    astrometryWindow->ShowThisWindow();
}


void ShowInitializeAstrometryDialog(void) {

    char buffer[80], Message[300];
    int degs, arcmins, hours, mins;
    double arcsecs, secs, RA, DEC, pixScale;

    if (initializeAstrometryDialog == nullptr) {
        initializeAstrometryDialog = new InitializeAstrometryDialog();
    }

    if (ccd->Image.plateSolution.status == 0) {
        ConvertDECtoDMS(ccd->Image.plateSolution.FieldCenterDEC, &degs, &arcmins, &arcsecs);
        ConvertRAtoHMS(ccd->Image.plateSolution.FieldCenterRA, &hours, &mins, &secs);
    } else {
        ConvertDECtoDMS(ccd->Image.plateSolution.InitFieldCenterDEC, &degs, &arcmins, &arcsecs);
        ConvertRAtoHMS(ccd->Image.plateSolution.InitFieldCenterRA, &hours, &mins, &secs);
    }
    sprintf(buffer, "%+02d:%02d:%02d", degs, arcmins, int(arcsecs));
    initializeAstrometryDialog->SetDECTextEdit(buffer);
    sprintf(buffer, "%+02d:%02d:%04.2lf", degs, arcmins, secs);
    initializeAstrometryDialog->SetRATextEdit(buffer);
    sprintf(buffer, "%6.3f", ccd->Image.plateSolution.PixelScale);
    initializeAstrometryDialog->SetScaleTextEdit(buffer);

    if (initializeAstrometryDialog->ShowTheDialog()) {
        initializeAstrometryDialog->GetRATextEdit(buffer, sizeof(buffer));
        sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &RA);
        if ((RA < 0.0) || (RA >= 24.0)) {
            sprintf(Message, "*** Warning - Bad RA for initial RA center: %s"
                             " (ShowInitializeAstrometryDialog).", buffer);
            mainWindow->StatusPrint(Message);
            return;
        } else {
            ccd->Image.plateSolution.InitFieldCenterRA = RA;
        }
        initializeAstrometryDialog->GetDECTextEdit(buffer, sizeof(buffer));
        sscanf(buffer, "%d:%d:%lf", &degs, &arcmins, &arcsecs);
        ConvertHMStoRA(degs, arcmins, arcsecs, &DEC);
        if ((DEC < -90.0) || (DEC > 90.0)) {
            sprintf(Message, "*** Warning - Bad DEC for initial DEC center: %s"
                             " (ShowInitializeAstrometryDialog).", buffer);
            mainWindow->StatusPrint(Message);
            return;
        } else {
            ccd->Image.plateSolution.InitFieldCenterDEC = DEC;
        }
        initializeAstrometryDialog->GetScaleTextEdit(buffer, sizeof(buffer));
        sscanf(buffer, "%lf", &pixScale);
        if ((pixScale < 0.1) || (pixScale > 120.0)) {
            sprintf(Message, "*** Warning - Bad pixel scale value: %lf (ShowInitializeAstrometryDialog).", pixScale);
            mainWindow->StatusPrint(Message);
            return;
        } else {
            ccd->Image.plateSolution.PixelScale = pixScale;
        }
    }
}

bool loadRefChartAstrometry(IMAGE *image) {

    char objectName[80], Message[400];
    int degs, arcmins, hours, mins;
    double arcsecs, secs;
    OBJECT objectInfo;
    double CenterRA, CenterDEC, PixelScale;
    double MinRA, MaxRA, MinDEC, MaxDEC, FieldWidthHours, FieldHeightDegs, ra, dec;
    int fullw, fullh, pictboxfullw, pictboxfullh, i, imageYear, delYear;

    // Get "rough" RA & DEC of image center

    strncpy(objectName, ccd->Image.ObjectName, sizeof(objectName)-1);

    if (plateSolution.status == 0) {
        CenterRA = image->plateSolution.FieldCenterRA;
        CenterDEC = image->plateSolution.FieldCenterDEC;
        PixelScale = image->plateSolution.PixelScale;
        mainWindow->StatusPrint("*** Info - Using previous plate solution as starting point");
        sprintf(Message, "   CenterRA: %lf hours, CenterDEC: %lf degs, Pixel Scale: %lf ""/pixel",
                CenterRA, CenterDEC, PixelScale);
        mainWindow->StatusPrint(Message);
    } else if (GetObjectInfo(objectName, &objectInfo)) {
        sscanf(objectInfo.ra, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &CenterRA);
        sscanf(objectInfo.dec, "%d:%d:%lf", &degs, &arcmins, &arcsecs);
        ConvertDMStoDEC(degs, arcmins, arcsecs, &CenterDEC);
        PixelScale = image->plateSolution.PixelScale*(image->light_frame.binning+1);
        mainWindow->StatusPrint("*** Info - Using object position as starting point");
        sprintf(Message, "   CenterRA: %lf hours, CenterDEC: %lf degs, Pixel Scale: %lf ""/pixel",
                CenterRA, CenterDEC, PixelScale);
        mainWindow->StatusPrint(Message);
    } else {
        CenterRA = image->plateSolution.InitFieldCenterRA;
        CenterDEC = image->plateSolution.InitFieldCenterDEC;
        PixelScale = image->plateSolution.PixelScale*(image->light_frame.binning+1);
        mainWindow->StatusPrint("*** Info - No info given, using 'default' as starting point");
        sprintf(Message, "   CenterRA: %lf hours, CenterDEC: %lf degs, Pixel Scale: %lf ""/pixel",
                CenterRA, CenterDEC, PixelScale);
        mainWindow->StatusPrint(Message);
    }
    fullw = image->light_frame.w;
    fullh = image->light_frame.h;
    FieldWidthHours = PixelScale*fullw/(3600.0*15.0*cos(CenterDEC*DEG2RAD));
    FieldHeightDegs = PixelScale*fullh/3600.0;
    MinRA = CenterRA - FieldWidthHours/2.0;
    if (MinRA < 0.0) MinRA += 24.0;
    if (MinRA > 24.0) MinRA -= 24.0;
    MaxRA = MinRA + FieldWidthHours;
    if (MaxRA > 24.0) MaxRA -= 24.0;
    MinDEC = CenterDEC - FieldHeightDegs/2.0;
    if (MinDEC < -90.0) MinDEC = -90.0;
    if (MinDEC > 90.0) MinDEC = 90.0;
    MaxDEC = MinDEC + FieldHeightDegs;
    if (MaxDEC > 90.0) MaxDEC = 90.0;
    if (MinDEC >= MaxDEC) MinDEC = MaxDEC - FieldHeightDegs;

    // Go get list of Ref. stars in this field

        // If RA range spans RA boundary (at 23.99999 -> 0.00001) must break
        // into to ranges, MinRA -> 23.9999999 and 0.0 -> MaxRA

    if (MinRA > MaxRA) {
        REFSTARS refStarList[2];
        GetRefStarsFromUSNOB1(MinRA, 23.9999999, MinDEC, MaxDEC, MAX_MAG_REF_STARS, &refStarList[0]);
        GetRefStarsFromUSNOB1(0.0, MaxRA, MinDEC, MaxDEC, MAX_MAG_REF_STARS, &refStarList[1]);
        int numRefStars = 0;
        for (int i=0; i<2; i++) {
            for (int j=0; j<refStarList[i].numStars; j++) {
                refStars.RA[numRefStars] = refStarList[i].RA[j];
                refStars.DEC[numRefStars] = refStarList[i].DEC[j];
                refStars.Mag[numRefStars] = refStarList[i].Mag[j];
                refStars.ProperMotionRA[numRefStars] = refStarList[i].ProperMotionRA[j];
                refStars.ProperMotionDEC[numRefStars] = refStarList[i].ProperMotionDEC[j];
                numRefStars++;
                if (numRefStars > MAXNUMREFSTARS) break;
            }
        }
        refStars.numStars = numRefStars;
    } else {
        GetRefStarsFromUSNOB1(MinRA, MaxRA, MinDEC, MaxDEC, MAX_MAG_REF_STARS, &refStars);
    }

    pictboxfullw = astrometryWindow->GetChartWidth();
    pictboxfullh = astrometryWindow->GetChartHeight();
    refStars.ChartXScale = FieldWidthHours/pictboxfullw;
    refStars.ChartYScale = FieldHeightDegs/pictboxfullh;
    refStars.ChartMinRA = MinRA;
    refStars.ChartMinDEC = MinDEC;
    sscanf(image->light_frame.UTDATE, "%4d", &imageYear);
    delYear = imageYear - 2000;
    for (i = 0; i < refStars.numStars; i++) {
        refStars.Marked[i] = false;
        ra = refStars.RA[i] + (refStars.ProperMotionRA[i]*delYear) / 3600.0 * 24.0/360.0;
        dec = refStars.DEC[i] + (refStars.ProperMotionDEC[i]*delYear)/3600.0;
        refStars.x[i] = pictboxfullw - int((ra - refStars.ChartMinRA) / refStars.ChartXScale);
        refStars.y[i] = pictboxfullh - int((dec - refStars.ChartMinDEC) / refStars.ChartYScale);
    }

    return true;

}


bool GetRefStarsFromUSNOB1(double MinRA, double MaxRA, double MinDEC, double MaxDEC, double MaxMag, REFSTARS *refStars) {

    // Local defines

#define RAIndex 0
#define SPDIndex 4
#define PMIndex 8
#define BMagIndex 20
#define RMagIndex 24

    // Local variables

//	int SPDMin, SPDMax;					// South Pole Distance (degrees)
    int SPDMinInTenths, SPDMaxInTenths;
    int SPD, Tenths;
    int nRecordsRead, value;
//	int StellarProb;
    char FileName[160];					// USNOB file name covering region minimum dec
    char message[320];
    unsigned char record[80];			// read buffer for each star record
    double RA_arcsecs, RA_hours;
    double DEC_deg;
    double RMag;
    FILE *fptr;

    // Convert DEC into south pole distance in degrees & tenths

//    SPDMin = int(MinDEC + 90.0);
    SPDMinInTenths = int(10.0*(MinDEC+90.0));
//    SPDMax = int(MaxDEC + 90.0);
    SPDMaxInTenths = int(10.0*(MaxDEC+90.0));

    // Loop through all USNOB files covering this region

    refStars->numStars = 0;
    for (Tenths = SPDMinInTenths; Tenths <= SPDMaxInTenths; Tenths++) {
        SPD = (Tenths / 10);
        if (refStars->numStars >= MAXNUMREFSTARS)
            break;
        sprintf(FileName, "%s%03i/b%04i.cat", USNOB_CATALOG_PATH, SPD, Tenths);
        fptr = fopen(FileName, "rb");
        if (fptr == nullptr) {
            sprintf(message, "*** Warning - Can't open USNOB file: %s (GetRefStarsFromUSNOB)\n",
                FileName);
            mainWindow->StatusPrint(message);
            return false;
        }
        while (true) {
            nRecordsRead = int(fread(record, sizeof(record), 1, fptr));
            if (nRecordsRead != 1) {
                fclose(fptr);
                break;
            }
            memcpy(&value, &record[RAIndex], sizeof(value));
            RA_arcsecs = double(value / 100.0);
            RA_hours = double(RA_arcsecs*0.0000185185);		//  0.0000185185 = 24.0/360.0 / 3600.0
            if ((RA_hours < MinRA) || (RA_hours > MaxRA))
                continue;
            memcpy(&value, &record[SPDIndex], sizeof(value));
            DEC_deg = double(value * 0.00000277778 - 90.0); // 0.00000277778 = 1.0/100 / 3600.0
            if ((DEC_deg < MinDEC) || (DEC_deg > MaxDEC))
                continue;
            memcpy(&value, &record[RMagIndex], sizeof(value));
            RMag = (value % 10000) / 100.0;
//            StellarProb = int(value / 1.0e8);
            if ((RMag > MaxMag) || (RMag <= 0.0))
                continue;
//			if (StellarProb < 3)
//				continue;
            memcpy(&value, &record[PMIndex], sizeof(value));
            refStars->ProperMotionRA[refStars->numStars]= (value % 10000) * 0.002 * cos(DEC_deg*3.14159/180.0); // pm in "/yr
            refStars->ProperMotionDEC[refStars->numStars] = int(value / 10000) / 10000 * 0.002;           // pm in "/yr
            refStars->RA[refStars->numStars] = RA_hours;
            refStars->DEC[refStars->numStars] = DEC_deg;
            refStars->Mag[refStars->numStars++] = RMag;
            if (refStars->numStars >= MAXNUMREFSTARS) {
                sprintf(message, "*** Warning - Too many reference stars (%d), truncated to %d\n",
                    refStars->numStars, MAXNUMREFSTARS);
                MessageBox(message, OKAY, true);
                break;
            }
        }
    }

    return true;
}


bool Pixel2Equatorial(double x, double y, double *ra, double *dec) {

    if (! mainWindow->UsingAstrometryNet) {
        double *coeffs;

        if (ccd->Image.plateSolution.status != 0)
            return false;

        coeffs = ccd->Image.plateSolution.coeffs;

        if ((ccd->Image.NorthDir == ORIENTATION_UP) || (ccd->Image.NorthDir == ORIENTATION_DOWN)) {
            *ra = coeffs[0] + coeffs[1]*x + coeffs[2]*y;
            *dec = coeffs[3] + coeffs[4]*x + coeffs[5]*y;
        } else {
            *ra = coeffs[0] + coeffs[1]*y + coeffs[2]*x;
            *dec = coeffs[3] + coeffs[4]*y + coeffs[5]*x;
        }
    } else {
        int status;
        double pix_coords[2], img_coords[2], world_coords[2], phi, theta;
        pix_coords[0] = x;
        pix_coords[1] = y;
        wcsp2s(&ccd->Image.wcs, 1, 2, pix_coords, img_coords, &phi, &theta, world_coords, &status);
        if (status != 0) {
            // Handle error
            *ra = -999;
            *dec = -999;
            return false;
        }
        *ra = world_coords[0] * 24.0/360.0;
        *dec = world_coords[1];
    }

//    *ra = *dec = 0.0;
    if (*ra >= 24.0) *ra -= 24.0;
    if (*ra < 0.0) *ra += 24.0;

    return true;
}


bool Equatorial2Pixel(double ra, double dec, double *x, double *y) {

    if (!mainWindow->UsingAstrometryNet) {
        double a, b, c, *coeffs, denom1;
        double c0, c1, c2, c3, c4, c5;

        if (ccd->Image.plateSolution.status != 0)
            return false;

        coeffs = ccd->Image.plateSolution.coeffs;
        c0 = coeffs[0]; c1 = coeffs[1]; c2 = coeffs[2];
        c3 = coeffs[3]; c4 = coeffs[4]; c5 = coeffs[5];

        denom1 = c5*c1 - c2*c4;
        a = (c2*c3-c5*c0)/denom1;
        b = c5/denom1;
        c = - c2/denom1;
        if ((ccd->Image.NorthDir == ORIENTATION_UP) || (ccd->Image.NorthDir == ORIENTATION_DOWN)) {
            *x = a + b*ra + c*dec;
            *y = (dec - c4*(*x)-c3)/c5;
        } else {
            *y = a + b*ra + c*dec;
            *x = (dec - c4*(*x)-c3)/c5;
        }
    } else {
        int status;
        double pix_coords[2], img_coords[2], world_coords[2], phi, theta;
        world_coords[0] = ra * 360.0/24.0;
        world_coords[1] = dec;
        wcss2p(&ccd->Image.wcs, 1, 2, world_coords, &phi, &theta, img_coords, pix_coords, &status);
        if (status != 0) {
            // Handle error
            *x = -999;
            *y = -999;
            return false;
        }
        *x = pix_coords[0];
        *y = pix_coords[1];
    }
    return true;
}

double convertRAString(char *string) {

    double secs;
    int hours, mins;

    sscanf(string, "%d:%d:%lf", &hours, &mins, &secs);
    return double(hours + mins/60.0 + secs/3600.0);
}

double convertDECString(char *string) {

    double secs;
    int degs, mins;

    sscanf(string, "%d:%d:%lf", &degs, &mins, &secs);
    return double(degs + mins/60.0 + secs/3600.0);
}


void ConvertRAtoHMS(double ra, int *hours, int *mins, double *secs) {

    *hours = int(ra);
    *mins = int((ra - *hours)*60.0);
    *secs = double((ra - *hours - *mins/60.0)*3600.0);
    return;
}


void ConvertDECtoDMS(double dec, int *degs, int *mins, double *secs){

    *degs = int(dec);
    *mins = int(fabs(dec-*degs)*60.0);
    *secs = double((fabs(dec-*degs) - *mins/60.0)*3600.0);
    return;
}


void ConvertDMStoDEC(int degs, int mins, double secs, double *dec) {

    *dec = double(abs(degs) + mins/60.0 + secs/3600.0);
    if (degs < 0) *dec = - *dec;
}


void ConvertHMStoRA(int hours, int mins, double secs, double *ra) {

    *ra = double(hours + mins/60.0 + secs/3600.0);
    return;
}


void ConvertHMStoUT(int hours, int mins, double secs, double *ut) {

    *ut = double(hours + mins/60.0 + secs/3600.0);
    return;
}


bool UpdatePlateSolution(CCD *ccd, double *meanErr) {

    STAR *sptr;
    int i, nPts;
//	bool found;
    double delx, dely, sumdelx, sumdely, dist, ra, dec;
    double deltas[200];
    char Message[200];

    // Check if we have plates stars  (was plate solution done during this session?)

    if (plateStars.numStars <= 0) {
        mainWindow->StatusPrint("*** Warning - Can't update plate solution for new image, no plate stars");
        return false;
    }

    // Loop over stars to find shift in x & y

    sptr = CurrentStarList;
    nPts = 0;
    sumdelx = sumdely = 0.0;
    ra = dec = 0.0;
    for (i=0; i<plateStars.numStars; i++) {
        Pixel2Equatorial(double(sptr->x), double(sptr->y), &ra, &dec);
        sumdelx += (ra - plateStars.RA[i]);
        sumdely += (dec - plateStars.DEC[i]);
        nPts++;
        sptr = sptr->next;
        if (sptr == nullptr) break;
    }

    // Update image center coords

    if (nPts > 0) {
        delx = sumdelx/nPts;
        dely = sumdely/nPts;
        ccd->Image.plateSolution.coeffs[0] -= delx;
        ccd->Image.plateSolution.coeffs[3] -= dely;
    }

    // Check how well the currents stars fit

    sptr = CurrentStarList;
    for (i=0; i<plateStars.numStars; i++) {
        Pixel2Equatorial(double(sptr->x), double(sptr->y), &ra, &dec);
        delx = (ra - plateStars.RA[i])*cos(dec*DEG2RAD)*15.0;
        dely = dec - plateStars.DEC[i];
        dist = delx*delx + dely*dely;
        if (dist > 0.0) dist = sqrt(dist);
        deltas[i] = dist*3600.0;
        sptr = sptr->next;
        if (sptr == nullptr) break;
    }
    double distMean = gsl_stats_mean(deltas, 1, i+1);
    sprintf(Message, "*** Info - mean position error over %d stars is %lf arcsec (UpdatePlateSolution)", i+1, distMean);
    mainWindow->StatusPrint(Message);
    *meanErr = distMean;

    // Update plate stars with new pixel positions

    for (i=0; i<plateStars.numStars; i++) {
        Equatorial2Pixel(plateStars.RA[i], plateStars.DEC[i], &plateStars.pixelX[i], &plateStars.pixelY[i]);
    }

    return true;
}


bool DoCalibrations(char *BiasDir, int BiasOption, char *DarkDir, int DarkOption,
                    char *FlatDir, int FlatOption, CCD *ccd) {


    char Message[300];
    int i, d, darkPix;
    bool gotBias, gotFlat, gotDark, Success;

    // Bias frame

    gotBias = false;
    Success = false;
    switch (BiasOption) {
        case CAL_OPTION_AUTOMATIC:
            MessageBox("*** Info - Can't do automatic bias on existing images", OKAY, true);
            break;
        case CAL_OPTION_FORCE:
            MessageBox("*** Info - Can't do force bias on existing images", OKAY, true);
            break;
        case CAL_OPTION_FROMFILE:
            gotBias = readBias(BiasDir, &ccd->Image, LIGHT_INDEX);
            if (!gotBias) {
                sprintf(Message, "*** Warning - Couldn't find compatible bias frame"
                                 "in directory: %s aborting\n", singleSettings.BiasDir);
                mainWindow->StatusPrint(Message);
            } else {
                Success = true;
                ccd->Image.DoFrame[BIAS_INDEX] = false;
            }
            break;
        case CAL_OPTION_DONTDO:
            if (singleSettings.darkMethod == DARK_FRAME_METHODS::RATE) {
                MessageBox("*** Info - Can't do dark frame rate method without a bias.\n", OKAY, true);
            } else {
                gotBias = false;
                Success = true;
            }
            break;
    }
    if (! Success) return false;

    if (gotBias) {
        for (i = ccd->Image.light_frame.h*ccd->Image.light_frame.w; --i >= 0; ) {
            d = ccd->Image.light_frame.frame[i] - ccd->Image.bias_frame.frame[i];
            if (d < 0)
                d = 0;
            else if (d > 65535)
                d = 65535;
            ccd->Image.light_frame.frame[i] = ushort(d);
        }
        ccd->Image.saved = false;
    }

    // Dark frame

    gotDark = false;
    Success = false;
    switch (DarkOption) {
        case 0:  // auto dark
            MessageBox("*** Info - Can't do automatic darks on existing images", OKAY, true);
            break;
        case 1:  // force dark
            MessageBox("*** Info - Can't do force dark on existing images", OKAY, true);
            break;
        case 2:  // dark frame from file
            gotDark = readDark(DarkDir, singleSettings.darkMethod, &ccd->Image);
            if (! gotDark) {
                sprintf(Message, "*** Warning - Couldn't find compatible dark frame"
                    "in directory: %s aborting\n", DarkDir);
                mainWindow->StatusPrint(Message);
            } else {
                Success = true;
            }
            break;
        case 3:  // no dark
            Success = true;
            break;
    }
    if (! Success) return false;

    if (gotDark) {
        for (i = ccd->Image.light_frame.h*ccd->Image.light_frame.w; --i >= 0; ) {
            if (singleSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
                darkPix = ccd->Image.dark_frame.frame[i];
            } else {
                darkPix = ccd->Image.dark_frame.frame[i] * ccd->Image.light_frame.exposure / ccd->Image.dark_frame.exposure;
            }
            d = ccd->Image.light_frame.frame[i] - darkPix;
            if (d < 0)
                d = 0;
            else if (d > 65535)
                d = 65535;
            ccd->Image.light_frame.frame[i] = ushort(d);
        }
        ccd->Image.saved = false;
    }

    // Flat frame

    gotFlat = false;
    Success = true;
    switch (FlatOption) {
        case 0:  // don't do flat
            break;
        case 1:  // reuse flat
            MessageBox("*** Info - Can't reuse flat frame with existing image", OKAY, true);
            break;
        case 2:  // use flat from file
            gotFlat = readFlat(FlatDir, ccd);
            if (! gotFlat) {
                sprintf(Message, "*** Warning - couldn't find compatible flat"
                    " frame in directory: %s, aborting\n", FlatDir);
                mainWindow->StatusPrint(Message);
                Success = false;
            }
            break;
    }
    if (! Success) return false;

    if (gotFlat) {
        flattenFrame(&ccd->Image.light_frame, &ccd->FlatImage.light_frame);
        ccd->Image.saved = false;
    }

    return Success;
}


bool ComputePlateSolution() {

    double  XYE[2][100], XYM[2][100], ra, dec, delra, deldec, sumdev;
    int i, hours, degs, mins;
    double secs;
    char buffer[80];
    bool success;

    // Check to see if we have enough matched ref. stars & objects

    if (plateStars.numStars < 3) {
        MessageBox("*** Info - Haven't matched enough stars, need at least 3", OKAY, true);
        return false;
    }

    // Put data into arrays for fitxy

    for (i=0; i<plateStars.numStars; i++) {
        if ((ccd->Image.NorthDir == ORIENTATION_UP) || (ccd->Image.NorthDir == ORIENTATION_DOWN)) {
            XYM[0][i] = plateStars.pixelX[i];
            XYM[1][i] = plateStars.pixelY[i];
        } else {
            XYM[0][i] = plateStars.pixelY[i];
            XYM[1][i] = plateStars.pixelX[i];
        }
        XYE[0][i] = plateStars.RA[i];
        XYE[1][i] = plateStars.DEC[i];
    }
    sla_FITXY(6, plateStars.numStars, XYE, XYM, plateSolution.coeffs, &plateSolution.status);
    sprintf(buffer, "%d", plateSolution.status);
    astrometryWindow->SetSolutionStatusLabel(buffer);
    if (plateSolution.status == 0) {
        astrometryWindow->SetSolutionStatusLabel("Okay");
        sprintf(buffer, "%f", plateSolution.coeffs[0]);
        astrometryWindow->SetALabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[1]);
        astrometryWindow->SetBLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[2]);
        astrometryWindow->SetCLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[3]);
        astrometryWindow->SetDLabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[4]);
        astrometryWindow->SetELabel(buffer);
        sprintf(buffer, "%f", plateSolution.coeffs[5]);
        astrometryWindow->SetFLabel(buffer);
        plateSolution.PixelScale = (abs(plateSolution.coeffs[1])*15.0*3600.0*
            cos(abs(plateSolution.coeffs[3])*DEG2RAD)
            + abs(plateSolution.coeffs[5])*3600.0)/2.0;
        sprintf(buffer, "%f \"/pixel", plateSolution.PixelScale);
        astrometryWindow->SetScaleLabel(buffer);
        memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(ccd->Image.plateSolution));
        Pixel2Equatorial(ccd->Image.light_frame.w/2.0, ccd->Image.light_frame.h/2.0,
            &plateSolution.FieldCenterRA, &plateSolution.FieldCenterDEC);
        ConvertRAtoHMS(plateSolution.FieldCenterRA, &hours, &mins, &secs);
        sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
        astrometryWindow->SetImageCurrentPositionRALabel(buffer);
        ConvertDECtoDMS(plateSolution.FieldCenterDEC, &degs, &mins, &secs);
        sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
        astrometryWindow->SetImageCurrentPositionDECLabel(buffer);
        sumdev = 0.0;
        for (i=0; i<plateStars.numStars; i++) {
            Pixel2Equatorial(plateStars.pixelX[i], plateStars.pixelY[i], &ra, &dec);
            delra = (ra - plateStars.RA[i])*cos(plateStars.DEC[i]*DEG2RAD)*15.0;
            deldec = dec - plateStars.DEC[i];
            sumdev += delra*delra + deldec*deldec;
        }
        sumdev /= plateStars.numStars;
        sumdev = sqrt(sumdev)*3600.0;
        sprintf(buffer, "%lf \"", sumdev);
        astrometryWindow->SetCurrentSolutionErrEstLabel(buffer);
        plateSolution.ErrorEst = sumdev;
        memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(ccd->Image.plateSolution));
        mainWindow->StatusPrint("*** Info - Searching for reference stars...\n");
        usleep(200000);
        loadRefChartAstrometry(&ccd->Image);
        success = true;
    } else if (plateSolution.status == -1) {
        MessageBox("*** Warning - Internal error - Illegal ITYPE in sla_FITXY, no solution computed", OKAY, true);
        success = false;
    } else if (plateSolution.status == -2) {
        MessageBox("*** Warning - Internal error - Insufficent data in sla_FITXY, no solution computed", OKAY, true);
        success = false;
    } else if (plateSolution.status == -3) {
        MessageBox("*** Warning - Singular solution in sla_FITXY, no solution computed", OKAY, true);
        success = false;
    } else {
        MessageBox("*** Warning - Unknown error in Plate Solution.", OKAY, true);
        success = false;
    }

    return success;
}

bool AcquireGuideFrame(CCD *ccd, SINGLESETTINGS *Settings) {

    Q_UNUSED(ccd);
    Q_UNUSED(Settings);
    return true;
}

bool autoGuider(void) {
    return false;
}

bool CalcAveStdDev(double *data, int numPts, double *ave, double *stddev) {

    int i;
    double sum;

    *ave = 0.0;
    *stddev = 0.0;

    if (numPts <= 0) return false;

    // Compute average first

    sum = 0.0;
    for (i = 0; i < numPts; i++) {
        sum += data[i];
    }
    *ave = sum / numPts;

    // Now can compute standard deviation

    sum = 0.0;
    for (i = 0; i < numPts; i++) {
        sum += (data[i] - *ave)*(data[i] - *ave);
    }
    *stddev = sqrt(sum / numPts);

    return true;
}


bool MeasureFocusingHFD(FRAME *light, double *hfd, double *starX, double *starY, double *peak, int whichProcess) {

    int h, w, x, y, ipix, pixval, rawval, numPixels;
//	int imageMinX, imageMaxX, imageMinY, imageMaxY;
    int imageMaxX, imageMaxY;
    double sumx, sumy, sumpix, aveX, aveY, r, skyMedian, flux, fullFlux;
    double halfFluxDiameter;
    PIXCELL *pixList, *pptr, *pixListByR;

    Q_UNUSED(whichProcess);

    // Set "fail" values

    *hfd = -999.0;
    *starX = *starY = *peak = -999.0;

    // Get needed image parameters

    h = light->h;
    w = light->w;
//	imageMinX = light->x;
    imageMaxX = light->x + w;
//	imageMinY = light->y;
    imageMaxY = light->y + h;

    // Find the intial estimate of pixel value weighted average position

    sumx = sumy = sumpix = 0.0;
    for (x = 0; x < imageMaxX; x++) {
        for (y = 0; y < imageMaxY; y++) {
            ipix = XYtoPixel(light, x, y);
            pixval = light->frame[ipix];
            sumx += pixval*x;
            sumy += pixval*y;
            sumpix += pixval;
        }
    }
    if (sumpix > 0.0) {
        aveX = sumx / sumpix;
        aveY = sumy / sumpix;
    } else {
        return false;
    }

    // Create list of pixels, sorted by pixel value to find median background
    // & compute "r" from flux center

    numPixels = 0;
    *peak = 0.0;
    pixList = nullptr;
    for (x = 0; x < imageMaxX; x++) {
        for (y = 0; y < imageMaxY; y++) {
            ipix = XYtoPixel(light, x, y);
            pixval = light->frame[ipix];
            if (pixval > *peak) *peak = pixval;
            rawval = 0;
            r = (aveX - x)*(aveX - x) + (aveY - y)*(aveY - y);
            if (r > 0.0) r = sqrt(r);
            putpixval(double(pixval), double(rawval), double(x), double(y), double(r), &pixList);
            numPixels++;
        }
    }
    if (numPixels <= 0) {
        mainWindow->StatusPrint("*** WARNING - No pixels in focus frame...\n");
        return false;
    } else {
        pptr = pixList;
        if (pixList != nullptr) {
            for (ipix = 0; ipix<(numPixels / 2); ipix++) {
                pptr = pptr->next;
            }
            skyMedian = pptr->val;
        }
    }

    // Now compute total "star" flux

    fullFlux = 0.0;
    pptr = pixList;
    while (pptr != nullptr) {
        pixval = int(pptr->val - skyMedian);
        if (pixval > 0.0) fullFlux += pixval;
        pptr = pptr->next;
    }

    // Make new list of pixels sorted by "r"

    pixListByR = nullptr;
    pptr = pixList;
    while (pptr != nullptr) {
        putpixval(pptr->r, pptr->rawval, pptr->x, pptr->y, pptr->val, &pixListByR);
        pptr = pptr->next;
    }

    // Plot current "cross section" of star image
/*
    switch (whichProcess) {
        case 1: // auto focusing
            AutoFocusDialog::FormPtr->PlotStarPSF(pixList);
            break;
        case 2: // calibration run
            AutoFocusDialog::FormPtr->PlotCalStarPSF(pixList);
            break;
    }
*/
    // Sum up pixvals until get half the flux

    pptr = pixListByR;
    flux = 0.0;
    while (pptr != nullptr) {
        pixval = int(pptr->r - skyMedian);  // remember, swapped pixval & r
        if (pixval > 0.0) flux += pixval;
        if (flux >= (fullFlux/2.0)) break;
        pptr = pptr->next;
    }

    if (pptr != nullptr) {
        halfFluxDiameter = pptr->val*2.0;   // remember val is r & r is val
    } else {
        halfFluxDiameter = -999.0;
    }

    freepix(pixList);
    freepix(pixListByR);

    *hfd = halfFluxDiameter;
    *starX = aveX;
    *starY = aveY;

    return true;
}


bool AutoDefineStarList(IMAGE *image, STAR *starList, PHOTOMETRYSETTINGS *settings) {

    char buffer[80];
    FRAME *frame;
    int x0, y0, x, y, Found, numStars, findRad;
    double rad;
//    QBitArray *DontUse;
    STAR star;

    /* Start with empty star list */

    clearListStars(&CurrentStarList);

    frame = &image->light_frame;
//    npixels = frame->h * frame->w;
//    DontUse = new QBitArray(npixels, true);
//    if (DontUse->at(0) == 0) x0 = 0;
    x0 = frame->x;
    y0 = frame->y;

    numStars = 0;
    defineListDialog->currentStarNum = 0;
    rad = settings->aperatureRadius;
    findRad = int(settings->findRadius);
    for (y=y0+findRad; y<y0+frame->h-findRad; y+=2*findRad) {
        for (x=x0+findRad; x<x0+frame->w-findRad; x+=2*findRad) {
            if (x > 0) {
                Found = FindStar(frame, x-findRad, y-findRad, x+findRad, y+findRad, &star);
                if (Found) {
                    if (doHalfFluxDiameter(&ccd->Image, &star)) {
                        sprintf(buffer, "%d", star.max);
                        currentImageWindow->SetStellarPSFMax(buffer);
                        if (doPhotometry(&ccd->Image, CURRENTIMAGEWINDOW, false, &star)) {
                            if ((star.fwhm > settings->minFWHM) &&
                                (star.fwhm < settings->maxFWHM) && (star.x-rad > 0.0) &&
                                (star.x+rad < x0+frame->w) && (star.y-rad > 0.0) &&
                                (star.y+rad < y0+frame->h)) {
                                char buf[100];
                                if (strlen(ccd->Image.ObjectName) > 0) {
                                    sprintf(buf, "%s-%03i", ccd->Image.ObjectName, defineListDialog->currentStarNum);
                                } else {
                                    sprintf(buf, "unknown-%03i", defineListDialog->currentStarNum);
                                }
                                strncpy(star.starID, buf, sizeof(star.starID));
                                if (! AddStar(&starList, &star))
                                    continue;
                                defineListDialog->currentStarNum++;
                                numStars++;
                            }
                        }
                   }
                }
            }
        }
    }
    return (numStars > 0);
}


bool readBias(char *Dir, IMAGE *Image, int forFrame) {

  char Comment[160], Message[160];
  char fileName[160], frameName[20];
  int anynull, status, nfound;
  float nullval;
  long naxes[2], fpixel, npixels;
  fitsfile *fptr;
  FRAME *frame, *biasFrame;

  switch (forFrame) {
    case DARK_INDEX:
      frame = &Image->dark_frame;
      strncpy(frameName, "Dark", sizeof(frameName)-1);
      break;
    case LIGHT_INDEX:
      frame = &Image->light_frame;
      strncpy(frameName, "Light", sizeof(frameName)-1);
      break;
    default:
      mainWindow->StatusPrint("*** Warning - Invalid 'forFrame' in readBias\n");
      return false;
  }
  biasFrame = &Image->bias_frame;
  biasFrame->active = false;

  /* Form compatible file name and open it */

  sprintf(fileName, "%s/Bias%s.fits",
          Dir, binningString[frame->binning]);
//  if (Image->bias_frame.exposure >= 10.0) {
//      sprintf(fileName, "%s/Bias%s_%d.fits",
//          Dir, binningString[frame->binning],
//          int(Image->bias_frame.exposure));
//  } else {
//      sprintf(fileName, "%s/Bias%s_%dms.fits", Dir, binningString[frame->binning],
//          int(Image->bias_frame.exposure*1000));
//  }

  /* Open fits file for reading */

  status = 0;
  if (ffopen(&fptr, fileName, READONLY, &status)) {
      ShowFitsError();
      return false;
  }

  /* get image keywords */

  if (fits_read_keys_lng(fptr, "NAXIS", 1, 2, naxes, &nfound, &status)) {
      ShowFitsError();
      return false;
  }
  npixels = naxes[0]*naxes[1];
  biasFrame->w = int(naxes[0]);
  biasFrame->h = int(naxes[1]);

  if ((biasFrame->w != frame->w) ||
      (biasFrame->h != frame->h)) {
    sprintf(Message, "*** Warning - %s (%d,%d) & Bias (%d,%d) sizes"
        " not compatible, aborting...\n", frameName,
        frame->w, frame->h, biasFrame->w, biasFrame->h);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TDOUBLE, "EXPOSURE", &biasFrame->exposure, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (fits_read_key(fptr, TDOUBLE, "CCDTEMP", &biasFrame->CCDTemp, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (fabs(biasFrame->CCDTemp-frame->CCDTemp) > MAXTEMPDIFF) {
    sprintf(Message, "*** Warning - Temp diff between light and bias frames"
        " too big: %f %f\n", frame->CCDTemp, biasFrame->CCDTemp);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TDOUBLE, "AIRTEMP", &biasFrame->AirTemp, Comment, &status)) {
      ShowFitsError();
      biasFrame->AirTemp = -999.0;
      mainWindow->StatusPrint("*** Warning bias fits has no AIRTEMP keyword.");
  }

  status = 0;
  if (fits_read_key(fptr, TINT, "STARTX", &biasFrame->x, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }
  if (fits_read_key(fptr, TINT, "STARTY", &biasFrame->y, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if ((biasFrame->x != frame->x) ||
      (biasFrame->y != frame->y)) {
    sprintf(Message, "*** Warning - Light (%d,%d) & Bias (%d,%d) start"
        " positions not compatible, aborting...\n",
        frame->x, frame->y, biasFrame->x, biasFrame->y);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TINT, "BINNING", &biasFrame->binning, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (biasFrame->binning != frame->binning) {
    sprintf(Message, "*** Warning - Light (%d) & Bias (%d) binning"
        " not the same, aborting...\n",
        frame->binning, biasFrame->binning);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  if (fits_read_key(fptr, TINT, "WHICHCCD", &biasFrame->whichCCD, Comment, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  if (biasFrame->whichCCD != frame->whichCCD) {
    sprintf(Message, "*** Warning - Light (%d) & Bias (%d) whichCCD"
        " not the same, aborting...\n",
        frame->whichCCD, biasFrame->whichCCD);
    mainWindow->StatusPrint(Message);
    fits_close_file(fptr, &status);
    return false;
  }

  // Allocate memory for image

  if (biasFrame->frame == nullptr)
      biasFrame->frame = (ushort *) malloc(size_t(npixels)*sizeof(ushort));

  /* read in image */

  fpixel = 1;
  nullval = 0;
  if (fits_read_img(fptr, TUSHORT, fpixel, npixels, &nullval,
            biasFrame->frame, &anynull, &status)) {
      ShowFitsError();
      fits_close_file(fptr, &status);
      return false;
  }

  fits_close_file(fptr, &status);
  biasFrame->active = true;

  return true;
}


void EndCCDExposure(CCD *ccd, StartExposureParams2 *expose) {

    EndExposureParams  end_exposure_params;

    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            end_exposure_params.ccd = expose->ccd;
            pCam_EndExposure(&end_exposure_params);
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            mainWindow->asiCamera->StopExposure();
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            mainWindow->asiCamera->StopExposure();
            break;
    }

    return;
}


void pCam_GetStatusString(char *text)
{
//  return pCam->GetErrorString();
    strncpy(text, "Error Not Available", 80);
    return;
}


bool StartExposure(CCD *ccd, StartExposureParams2 *expose, StartReadoutParams *readout) {

    int ret;
    bool success=false;

//    if (readout == nullptr) ret = 0; // Just to get rid of compiler warning

    ret = success = false;
    switch (ccd->make) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            ret = pCam_StartExposure(expose);
            success = (ret == CE_NO_ERROR);
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            if (! mainWindow->sxpress->StartExposure(expose, readout)) {
                mainWindow->StatusPrint("*** WARNING - Can't start exposure (StartExposure)\n");
                success = false;
            } else
                success = true;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            success = mainWindow->asiCamera->StartExposure(expose, readout);
            if (! success) {
                mainWindow->StatusPrint("*** WARNING - Can't start exposure (StartExposure)\n");
            }
            break;
    }

    return success;
}


double doPolyFit(double *xData, double *yData, double *yErr, int numPts, double *parms, int order) {

    gsl_matrix *X, *cov;
    gsl_vector *y, *w, *c;
    double chiSq;

    X = gsl_matrix_alloc (numPts, order+1);
    y = gsl_vector_alloc (numPts);
    w = gsl_vector_alloc (numPts);

    c = gsl_vector_alloc (order+1);
    cov = gsl_matrix_alloc (order+1, order+1);

    for (int i=0; i<numPts; i++) {

        double xi = xData[i];
        double yi = yData[i];
        double ei = yErr[i];
        for (int j=0; j<=order; j++) {
            gsl_matrix_set (X, i, j, pow(xi,j));
//        gsl_matrix_set (X, i, 1, xi);
//        gsl_matrix_set (X, i, 2, xi*xi);
        }

        gsl_vector_set (y, i, yi);
        gsl_vector_set (w, i, 1.0/(ei*ei));
    }

    gsl_multifit_linear_workspace * work = gsl_multifit_linear_alloc (numPts, order+1);
    int status = gsl_multifit_wlinear (X, w, y, c, cov, &chiSq, work);
    if (status == 0) {
    }
    gsl_multifit_linear_free (work);

#define C(i) (gsl_vector_get(c,(i)))
#define COV(i,j) (gsl_matrix_get(cov,(i),(j)))

        for (int i=0; i<=order; i++) {
            parms[i] = C(i);
        }

//        char Message[200];
//        sprintf (Message, "# best fit: Y = %g + %g X + %g X^2\n",
//                C(0), C(1), C(2));
//        mainWindow->StatusPrint(Message);

//        printf ("# covariance matrix:\n");
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "[ %+.5e, %+.5e, %+.5e  \n",
//                   COV(0,0), COV(0,1), COV(0,2));
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "  %+.5e, %+.5e, %+.5e  \n",
//                   COV(1,0), COV(1,1), COV(1,2));
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "  %+.5e, %+.5e, %+.5e ]\n",
//                   COV(2,0), COV(2,1), COV(2,2));
//        mainWindow->StatusPrint(Message);
//        sprintf (Message, "# chisq = %g\n", chiSq);
//        mainWindow->StatusPrint(Message);

        gsl_matrix_free (X);
    gsl_vector_free (y);
    gsl_vector_free (w);
    gsl_vector_free (c);
    gsl_matrix_free (cov);

    return chiSq;
}

double doSplineFit(double *xData, double *yData, double *yErr, int numPts, double *ySmooth) {

#define NCOEFFS 12
#define NBREAK   (NCOEFFS - 2)

    const size_t n = numPts;
    const size_t ncoeffs = NCOEFFS;
    const size_t nbreak = NBREAK;
    size_t i, j;
    gsl_bspline_workspace *bw;
    gsl_vector *B;
    gsl_rng *r;
    gsl_vector *c, *w;
    gsl_vector *x, *y;
    gsl_matrix *X, *cov;
    gsl_multifit_linear_workspace *mw;
    double chisq, xMin, xMax;

    gsl_rng_env_setup();
    r = gsl_rng_alloc(gsl_rng_default);

    /* allocate a cubic bspline workspace (k = 4) */

    bw = gsl_bspline_alloc(4, nbreak);
    B = gsl_vector_alloc(ncoeffs);

    x = gsl_vector_alloc(n);
    y = gsl_vector_alloc(n);
    X = gsl_matrix_alloc(n, ncoeffs);
    c = gsl_vector_alloc(ncoeffs);
    w = gsl_vector_alloc(n);
    cov = gsl_matrix_alloc(ncoeffs, ncoeffs);
    mw = gsl_multifit_linear_alloc(n, ncoeffs);

    /* this is the data to be fitted */

    xMin = 1.0e10;
    xMax = -1.0e10;
    for (i = 0; i < n; ++i) {
        if (xData[i] < xMin) xMin = xData[i];
        if (xData[i] > xMax) xMax = xData[i];
        gsl_vector_set(x, i, xData[i]);
        gsl_vector_set(y, i, yData[i]);
        gsl_vector_set(w, i, 1.0 / (yErr[i] * yErr[i]));
    }

    /* use uniform breakpoints on [xMin, xMax] */

    gsl_bspline_knots_uniform(xMin, xMax, bw);

    /* construct the fit matrix X */

    for (i = 0; i < n; ++i)
    {
        double xi = gsl_vector_get(x, i);

        /* compute B_j(xi) for all j */

        gsl_bspline_eval(xi, B, bw);

        /* fill in row i of X */

        for (j = 0; j < ncoeffs; ++j)
        {
            double Bj = gsl_vector_get(B, j);
            gsl_matrix_set(X, i, j, Bj);
        }
    }

    /* do the fit */

    gsl_multifit_wlinear(X, w, y, c, cov, &chisq, mw);

    double dof = n - ncoeffs;
    double tss = gsl_stats_wtss(w->data, 1, y->data, 1, y->size);
    double Rsq = 1.0 - chisq / tss;

    fprintf(stderr, "chisq/dof = %e, Rsq = %f\n",
            chisq / dof, Rsq);

    printf("\n\n");

    /* output the smoothed curve */
    {
        double xi, yi, yerr;

        for (int i=0; i<numPts; i++) {
            xi = xData[i];
            gsl_bspline_eval(xi, B, bw);
            gsl_multifit_linear_est(B, c, cov, &yi, &yerr);
            ySmooth[i] = yi;
//            printf("%f %f\n", xi, yi);
        }
    }

    gsl_rng_free(r);
    gsl_bspline_free(bw);
    gsl_vector_free(B);
    gsl_vector_free(x);
    gsl_vector_free(y);
    gsl_matrix_free(X);
    gsl_vector_free(c);
    gsl_vector_free(w);
    gsl_matrix_free(cov);
    gsl_multifit_linear_free(mw);

    return chisq;
}



void doCenterStar() {


}


bool doCopyStarList(STAR **newList, STAR *oldList) {

    STAR *endPtr, *curPtr, *newPtr;

    *newList = endPtr = nullptr;
    curPtr = oldList;
    while (curPtr != nullptr) {
        newPtr = (STAR *) malloc(sizeof(STAR));
        if (newPtr == nullptr) {
            mainWindow->StatusPrint("*** Fatal - Can't allocate memory for new Star list (doCopyStarList)");
            return false;
        }
        memcpy(newPtr, curPtr, sizeof(STAR));
        newPtr->next = newPtr->prev = nullptr;
        if (*newList == nullptr) {
            *newList = newPtr;
            endPtr = newPtr;
        } else {
            endPtr->next = newPtr;
            newPtr->prev = endPtr;
            endPtr = newPtr;
        }
        curPtr = curPtr->next;
    }

    return true;
}


bool AdjustListStars(IMAGE *Image, STAR **starList, bool *retry, int whichWindow) {

    char buffer[300];
    int answer;
    STAR *sPtr;
    bool Continue;

    answer = yesNoDialog->ShowTheDialog("Want to adjust star list (Yes=adjust, "
        "No=skip this image, Cancel=Abort)?");

    if (answer == CANCEL)  // Abort
        Continue = false;

    else if (answer == YES) {  // Adjust list star positions: either redefine or just shift

        answer = yesNoDialog->ShowTheDialog("Want to clear/redefine list or just shift (Yes=redefine, "
                                            "No=shift, Cancel=Abort)?");
        if (answer == YES) {
            loadImageImaging(Image->light_frame.frame, Image->light_frame.w, Image->light_frame.h);
            clearListStars(starList);
            ShowDefineListDialog();
            CurrentStarListDefined = false;
            while (! CurrentStarListDefined) {
                RunMainIteration(0.1);
            }
            *retry = true;
            Continue = true;

        } else if (answer == NO) {  // Adjust list star positions based on shift of 1st star in list

            int starX=0, starY=0, offsetX, offsetY;
            answer = okayDialog->ShowTheDialog("Right click on first star on list, then click Okay");
            if (answer == CANCEL) return false;
            sPtr = *starList;
            if (whichWindow == CURRENTIMAGEWINDOW) {
                currentImageWindow->GetStellarPSFX(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starX);
                currentImageWindow->GetStellarPSFY(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starY);
            } else if (whichWindow == CURRENTFOCUSIMAGEWINDOW) {
                autoFocusCalDialog->GetStellarPSFX(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starX);
                autoFocusCalDialog->GetStellarPSFY(buffer, sizeof(buffer));
                sscanf(buffer, "%d", &starY);
            }
            offsetX = starX - sPtr->x;
            offsetY = starY - sPtr->y;
            while (sPtr != nullptr) {
                sPtr->x += offsetX;
                sPtr->y += offsetY;
                sPtr = sPtr->next;
            }
            *retry = true;
            Continue = true;

        } else {  // Cancel
            Continue = false;
        }

    } else { /* NO */
        *retry = false;
        Continue = true;
    }

    return Continue;
}


STANDARDSTAR *loadAAVSOFieldStarsByName(char *fieldName, int fieldType) {

    STANDARDFIELD *sptr, standField;
    bool found, Accepted;
    int result;
    char buffer[200], Message[500];

    strncpy(buffer, STANDARD_FIELDS_FILENAME, sizeof(buffer));
    if (! SetupStandardFields(buffer))
        return nullptr;

    // Find field in standard field list if standard field

    if (fieldType == STAR_FIELD_TYPES::STANDARD_PHOT_FIELD) {
        sptr = standardFieldHead;
        found = false;
        while (sptr != nullptr) {
            result = strcmp(sptr->name, fieldName);
            if (result == 0) {
                found = true;
                break;
            } else if (result > 0) {
                break;
            }
            sptr = sptr->next;
        }

        if (! found) {
            sprintf(Message, "*** Warning - Can't find standard field: %s in list (on_LoadStandardsButton_clicked)", fieldName);
            mainWindow->StatusPrint(Message);
            return nullptr;
        }

        // Allow user to modify parms

        if (standardFieldParmsDialog == nullptr)
            standardFieldParmsDialog = new StandardFieldParmsDialog();

        memcpy(&standField, sptr, sizeof(standField));
        Accepted = standardFieldParmsDialog->ShowTheDialog(&standField);
        if (! Accepted) return nullptr;

        // Get stars in field

        strncpy(standField.special, "std_field", sizeof(standField.special));
        return mainWindow->loadAAVSOFieldStars(standField.ra, standField.dec, standField.FOV, standField.magLimit, standField.format, standField.special);
    } else if (fieldType == STAR_FIELD_TYPES::TARGET_STAR_FIELD) {
        strncpy(standField.name, fieldName, sizeof(standField.name));
        OBJECT objInfo;
        if (! GetObjectInfo(ccd->Image.ObjectName, &objInfo)) {
            sprintf(Message, "*** Warning - Can't find object %s in Object List\n", ccd->Image.ObjectName);
            mainWindow->StatusPrint(Message);
            return nullptr;
        }
        standField.ra = convertRAString(objInfo.ra);
        standField.dec = convertDECString(objInfo.dec);
        standField.FOV = 30;
        strncpy(standField.format, "json", sizeof(standField.format));
        standField.magLimit = 16.5;
        standField.special[0] = 0;
        return mainWindow->loadAAVSOFieldStars(standField.ra, standField.dec, standField.FOV, standField.magLimit, standField.format, standField.special);
    }
    return nullptr;
}


bool SetupStandardFields(const char *fileName) {

    FILE *fptr;
    char Message[200], buffer[200], fieldName[80], format[80];
    char *cptr;
    STANDARDFIELD *sptr, *next, *newsptr;
    double ra, dec, magLimit;
    int fov, nItems;

    // Clear any previous field definitions

    sptr = standardFieldHead;
    while (sptr != nullptr) {
        next = sptr->next;
        free(sptr);
        sptr = next;
    }
    standardFieldHead = nullptr;

    // Get info on standard fields

        // Open file if there

    fptr = fopen(fileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't find Standard Fields file: %s (SetupStandardFields)", fileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

        // Skip header line

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
        sprintf(Message, "*** Warning - Got premature EOF on file: %s (SetupStandardFields)", fileName);
        mainWindow->StatusPrint(Message);
        fclose(fptr);
        return false;
    }

    // loop to get each field info

    int nFields = 0;
    do {

        // Read next line

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
             break;
        }

        // Get field name

        cptr = strstr(buffer, ",");
        if (cptr == nullptr) {
            sprintf(Message, "*** Warning - Bad format in Standard Field file: %s (SetupStandardFields)", fileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }
        strncpy(fieldName, buffer, size_t(cptr-buffer));
        fieldName[cptr-buffer] = 0;
        cptr++;

        // Get field ra, dec, fov, magnitude limit

        nItems = sscanf(cptr, "%lf , %lf , %i , %lf,%s", &ra, &dec, &fov, &magLimit, format);
        if (nItems != 5) {
            sprintf(Message, "*** Warning - Bad format in Standard Field file: %s (SetupStandardFields)", fileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        // Check Validity of values

        if ((ra < 0.0) || (ra > 24.0) || (dec < -90.0) || (dec > 90.0) || (fov < 0) || (fov > 9000.0) || (magLimit < 0.0) || (magLimit > 20.0)) {
            sprintf(Message, "*** Warning - Bad Standard Field value in file: %s (SetupStandardFields)", fileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        // Put into linked list of possible fields

        newsptr = (STANDARDFIELD *) (malloc(sizeof(STANDARDFIELD)));
        if (newsptr == nullptr) {
            mainWindow->StatusPrint("*** Warning - Can't allocate memory for standard field. (SetupStandardFields)");
            fclose(fptr);
            return false;
        }
        strncpy(newsptr->name, fieldName, 80);
        strncpy(newsptr->format, format, sizeof(newsptr->format));
        newsptr->ra = ra;
        newsptr->dec = dec;
        newsptr->FOV = fov;
        newsptr->magLimit = magLimit;
        newsptr->next = newsptr->prev = nullptr;

        if (standardFieldHead == nullptr) {
            standardFieldHead = newsptr;
        } else if (strcmp(newsptr->name, standardFieldHead->name) <= 0) {
            newsptr->next = standardFieldHead;
            standardFieldHead->prev = newsptr;
            standardFieldHead = newsptr;
        } else {
           sptr = standardFieldHead;
           while (sptr != nullptr) {
               if (strcmp(newsptr->name, sptr->name) <= 0) {
                   if (sptr->prev != nullptr) {
                       sptr->prev->next = newsptr;
                       newsptr->prev = sptr->prev;
                       newsptr->next = sptr;
                       sptr->prev = newsptr;
                   }
               }
            }
        }
        nFields++;
    } while (! feof(fptr));
    fclose(fptr);

    if (nFields <= 0) {
        sprintf(Message, "*** Warning - Read in 0 fields from file %s (SetupStandardFields)", fileName);
        mainWindow->StatusPrint(Message);
        return false;
    } else {
        sprintf(Message, "*** Info - Read in %i fields from file %s (SetupStandardFields)", nFields, fileName);
        mainWindow->StatusPrint(Message);
    }

    return true;
}

bool loadPlateSolution(char *fileName) {

    char Message[500];
    FILE *fptr;
    if (fileName == nullptr)
        return false;

    sprintf(Message, "*** Info - Loading astrometry solution from file: %s.", fileName);
    mainWindow->StatusPrint(Message);

    // Load astrometry solution from file

    fptr = fopen(fileName, "rb");
    if (fptr == nullptr) return false;

    if (fread(&plateSolution, sizeof(plateSolution), 1, fptr) <= 0) {
        fclose(fptr);
        return false;
    }
    if (fread(&refStars, sizeof(refStars), 1, fptr) <= 0) {
        fclose(fptr);
        return false;
    }
    if (fread(&plateStars, sizeof(plateStars), 1, fptr) <= 0) {
        fclose(fptr);
        return false;
    }
    fclose(fptr);

    // fclose(fptr);

    // Let user know what was read in

    PLATESOLU *sPtr = &plateSolution;
    sprintf(Message, "\n\nSoln status: %i\n"
                    "Coef: %lf %lf %lf %lf %lf %lf\n"
                    "PixelScale: %lf\n"
                    "ErrorEst: %lf\n"
                    "FieldCenter: %lf %lf\n"
                    "InitFieldCenter: %lf %lf\n",
            sPtr->status,
            sPtr->coeffs[0], sPtr->coeffs[1], sPtr->coeffs[2],
            sPtr->coeffs[3], sPtr->coeffs[4], sPtr->coeffs[5],
            sPtr->PixelScale, sPtr->ErrorEst,
            sPtr->FieldCenterRA, sPtr->FieldCenterDEC,
            sPtr->InitFieldCenterRA, sPtr->InitFieldCenterDEC);
    mainWindow->StatusPrint(Message);
    return true;
}

void doUpdatePlateSolution() {

    char Message[200];
    STAR star;

    if (plateSolution.status == 0) {
        if (refStars.numStars > 0) {
            if (plateStars.numStars > 0) {
                int numUpdated = 0;
                double findRad = photometrySettings.findRadius;
                for (int i=0; i<plateStars.numStars; i++) {
                    double starX = double(plateStars.pixelX[i]);
                    double starY = double(plateStars.pixelY[i]);
                    double xmin = int(round(starX - findRad));
                    double xmax = int(round(starX + findRad));
                    double ymin = int(round(starY - findRad));
                    double ymax = int(round(starY + findRad));
                    bool Found = FindStar(&ccd->Image.light_frame, xmin, ymin, xmax, ymax, &star);
                    if (! Found) {
                        sprintf(Message, "*** WARNING - Can't find star #%d at (%7.2f,%7.2f)\n",
                            i, starX, starY);
                        mainWindow->StatusPrint(Message);
                    } else if ((fabs(starX-star.x) > findRad) || (fabs(starY-star.y) > findRad)) {
                        sprintf(Message, "*** WARNING - Star #%d at (%7.2f,%7.2f) shifted by: (%5.1f,%5.1f)\n",
                            i, starX, starY, (starX-star.x), (starY-star.y));
                        mainWindow->StatusPrint(Message);
                    } else {
                        sprintf(Message, "*** INFO - Updated position for star #%d is: (%7.2f,%7.2f) was (%7.2f,%7.2f)\n", i, star.x, star.y, starX, starY);
                        mainWindow->StatusPrint(Message);
                        plateStars.pixelX[i] = star.x;
                        plateStars.pixelY[i] = star.y;
                        numUpdated++;
                    }
                }
                if (numUpdated < 1) {
                    MessageBox("*** Warning - can't find at least 1 star to compute shifts.\n"
                        "              Plate Solution taken AS IS!\n", OKAY, true);
                } else {
                    ComputePlateSolution();
                }
            }
        }
    } else {
        MessageBox("Don't have a solution to assign.", OKAY, true);
    }

}


int StandardStarsToStarList(STANDARDSTAR *standardList, STAR **starList) {

    STANDARDSTAR *sStarptr;
    STAR *sptr, *endPtr;
    int numStars;
    bool success;
    double x, y;

    clearListStars(starList);
    *starList = nullptr;

    sStarptr = standardList;
    numStars = 0;
    endPtr = nullptr;
    while (sStarptr != nullptr) {
       x = y = 0.0;
       success = Equatorial2Pixel(sStarptr->ra, sStarptr->dec, &x, &y);
       if ((x < ccd->Image.light_frame.w) && (x >= 0) &&
           (y < ccd->Image.light_frame.h) && (y >= 0) && success) {
           sptr = (STAR *) malloc(sizeof(STAR));
           if (sptr == nullptr) {
               mainWindow->StatusPrint("*** FATAL - Can't allocate memory for star list star");
               return 0;
           }
           sptr->dec = sStarptr->dec;
           sptr->ra = sStarptr->ra;
           sptr->x = x;
           sptr->y = y;
           sptr->flux = 0.0;
           sptr->fwhm = 0.0;
           sptr->found = false;
           sptr->mag = 0.0;
           sptr->magErr = 0.0;
           sptr->max = 0;
           sptr->measured = false;
           sptr->next = sptr->prev= nullptr;
           sptr->skyFlux = 0.0;
           sptr->standardStar = sStarptr;

           if (*starList == nullptr) {
               *starList = sptr;
               endPtr = sptr;
           } else {
               endPtr->next = sptr;
               sptr->prev = endPtr;
               endPtr = sptr;
           }
           numStars++;
       }
       sStarptr = sStarptr->next;
    }

    return numStars;

}


bool loadInstrumentMags(INSTRUMENTSTAR **instrumentStarHead) {

    FILE *fptr;
    char Message[1000], buffer[200], filter, *cptr1, *cptr2, ImageFileName[80], AUID[20];
    int starNum, UTHours, UTMins, UTSecs, starFlux, skyFlux, nRecords, nStars, seqNum, photVersion;
    int nItems;
    double ra, dec, hjd, ut, mag, magErr, fwhm, airmass, peak;
    INSTRUMENTSTAR *newsptr, *sptr;
    PHOTOMETRYPOINT *pptr;

    // Ask user for photometry file name & open it

    QFileDialog dialog(mainWindow, "Open photometry File");
    QString fileName = QFileDialog::getOpenFileName(mainWindow, "Open Photometry File", BASE_PATH, "All Files (*.*)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open photometry data file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Read in photometry format version

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
        sprintf(Message, "*** FATAL - Can't read from photometry file: %s", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    nItems = sscanf(buffer, "Format: %d", &photVersion);
    if ((nItems != 1) || (photVersion < OLDEST_PHOTOMETRY_FORMAT) || (photVersion > CURRENT_PHOTOMETRY_FORMAT)) {
        sprintf(Message, "*** FATAL - Bad photometry format version: %s", buffer);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Read in photometry data and assign to instrument stars

    nRecords = 0;
    nStars = 0;
    do {
        // Read in a record

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) break;

        peak = -1;
        switch (photVersion) {

            case CURRENT_PHOTOMETRY_FORMAT:
                nItems = sscanf(buffer, "%11s %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf %lf  %c",
                                    AUID, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &peak, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 15) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    return false;
                }
                break;
            case 1:
                nItems = sscanf(buffer, "%d %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf  %c",
                                    &starNum, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 14) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    return false;
                }
                break;
            default:
                sprintf(Message, "*** FATAL - Bad photometry format version: %d", photVersion);
                mainWindow->StatusPrint(Message);
                return false;
        }


        ImageFileName[0] = 0;
        seqNum = -1;
        cptr1 = strstr(buffer, ".fits");
        if (cptr1 != nullptr) {
            cptr2 = strrchr(buffer, ' ');
            if (cptr2 != nullptr) {
                strncpy(ImageFileName, cptr2, sizeof(ImageFileName));
                cptr1 -= 7;
                seqNum = atoi(cptr1);
            }
        }

        if (peak > 60000) {
            sprintf(Message, "*** Warning - Skipping photometry of star #%d at time: %d:%d:%d due to saturation, peak: %lf", starNum, UTHours, UTMins, UTSecs, peak);
            mainWindow->StatusPrint(Message);
            nRecords++;
            continue;
        }

        // Make photometry point

        pptr = (PHOTOMETRYPOINT *) malloc(sizeof(PHOTOMETRYPOINT));
        if (pptr == nullptr) {
            mainWindow->StatusPrint("*** Warning - Can't allocate memory for photometry point");
            return false;
        }
        pptr->airMass = airmass;
        pptr->mag = mag;
        pptr->magErr = magErr;
        pptr->next = nullptr;
        pptr->prev = nullptr;
        pptr->filter = filter;
        pptr->seqNum = seqNum;
        pptr->HJD = hjd;
        ConvertHMStoUT(UTHours, UTMins, UTSecs, &ut);
        pptr->UT = ut;
        pptr->skyFlux = skyFlux;
        pptr->starFlux = starFlux;
        strncpy(pptr->ImageFileName, ImageFileName, sizeof(pptr->ImageFileName));

        // Search instrument star list for star with same AUID

        sptr = *instrumentStarHead;
        while (sptr != nullptr) {
            if (strncmp(sptr->AUID, AUID, sizeof(AUID)) == 0) break;
            sptr = sptr->next;
        }

        // Check if we have a match

        if (sptr == nullptr) {  // If no match found, make a new instrument star & put in list

            newsptr = (INSTRUMENTSTAR *) malloc(sizeof(INSTRUMENTSTAR));
            if (newsptr == nullptr) {
                mainWindow->StatusPrint("*** Warning - Can't allocate memory for instrument star");
                free(pptr);
                return false;
            }

            // Put this star into list, sorted by star AUID

            strncpy(newsptr->AUID, AUID, sizeof(newsptr->AUID));
            newsptr->dec = dec;
            newsptr->ra = ra;
            newsptr->head = newsptr->tail = pptr;
            newsptr->matchPtr = nullptr;
            newsptr->prev = newsptr->next = nullptr;
            newsptr->Use = true;
            sptr = *instrumentStarHead;
            INSTRUMENTSTAR *savePtr;
            while (sptr != nullptr) {
                if (strncmp(AUID, sptr->AUID, sizeof(AUID)) < 0) {  // This is where to put star
                    newsptr->next = sptr;
                    newsptr->prev = sptr->prev;
                    if (sptr->prev != nullptr) {
                        sptr->prev->next = newsptr;
                    } else {
                        *instrumentStarHead = newsptr;
                        sptr->prev = newsptr;
                    }
                    break;
                } else {
                    savePtr = sptr;
                    sptr = sptr->next;
                }
            }
            if (sptr == nullptr) { // either have null list or at the end of list
                if (*instrumentStarHead == nullptr) {
                    *instrumentStarHead = newsptr;     // null list
                } else {
                    savePtr->next = newsptr;   // put new star at end of list
                    newsptr->prev = savePtr;
                }
            }
            nStars++;

        } else { // Star found, put in photometry point

            sptr->tail->next = pptr;
            pptr->prev = sptr->tail;
            sptr->tail = pptr;
        }
        nRecords++;
    } while (! feof(fptr));
    fclose(fptr);

    sprintf(Message, "*** Info - Read %d photometry records from file %s and put into %d stars",
            nRecords, FileName, nStars);
    mainWindow->StatusPrint(Message);

    // Report to user results

    sptr = *instrumentStarHead;
    int numPhots;
    while (sptr != nullptr) {
        numPhots = 0;
        sprintf(Message, "\nStar %11s  RA: %8.5lf  DEC: %8.5lf", sptr->AUID, sptr->ra, sptr->dec);
        mainWindow->StatusPrint(Message);
        pptr = sptr->head;
        while (pptr != nullptr) {
            sprintf(buffer, "%7.3lf %c %6.3lf +/- %5.3lf  ", pptr->airMass, pptr->filter, pptr->mag, pptr->magErr);
            mainWindow->StatusPrint(buffer);
            pptr = pptr->next;
            numPhots++;
        }
        sprintf(buffer, "Star %11s had %d photometry points", sptr->AUID, numPhots);
        mainWindow->StatusPrint(buffer);
        sptr = sptr->next;
    }

    return true;
}


bool loadTransforms(TRANSCOEFF *transCoeff, AIRMASS *airMassCoeffs) {

    FILE *fptr;
    char Message[1000], buffer[200], filterName;
    int valid, nItems, iFilter;
    double K, KErr, Kp, KpErr;
    double TColor, TColorErr, ZColor, ZColorErr, ZPColor, ZPColorErr, ZP, ZPErr;

    // Ask user for name of transform coefficent file

    QFileDialog dialog(mainWindow, "Open Transform Coefficients File");
    QString fileName = QFileDialog::getOpenFileName(mainWindow, "Open Transform File", BASE_PATH, "Transform Files (*.trn)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open Transform Coefficients file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }


    // Read in transform coefficients & save them in passed structure.

        // Read in air mass coefficents header

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
            sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        if (strncmp(buffer, TRANSFORM_AIRMASS_COEFF_HEADER, sizeof(buffer)) != 0) {
            sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

            // Read in air mass coefficients for each filter

        for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }

            nItems = sscanf(buffer, "Filter: %c, Valid: %d, K: %lf +/- %lf, K':%lf +/- %lf\n",
                   &filterName, &valid, &K, &KErr, &Kp, &KpErr);
            if (nItems != 6) {
                sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }
            iFilter = MapFilterToIndex[filterName-'A'];
            airMassCoeffs->Valid[iFilter] = valid;
            airMassCoeffs->K[iFilter] = K;
            airMassCoeffs->KErr[iFilter] = KErr;
            airMassCoeffs->Kp[iFilter] = Kp;
            airMassCoeffs->KpErr[iFilter] = KpErr;
        }

            // Read in transform coefficents header

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
            sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        if (strncmp(buffer, TRANSFORM_COEFF_HEADER, sizeof(buffer)) != 0) {
            sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
            mainWindow->StatusPrint(Message);
            fclose(fptr);
            return false;
        }

        // Read in transform coefficients for each filter

        for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                sprintf(Message, "*** FATAL - Premature end to Transform Coefficients File: %s", FileName);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }
            nItems = sscanf(buffer, "Filter: %c, Valid: %d, TColor: %lf +/- %lf, ZColor: %lf +/- %lf, ZPColor: %lf +/- %lf, ZP: %lf +/- %lf\n",
                            &filterName, &valid, &TColor, &TColorErr, &ZColor, &ZColorErr, &ZPColor, &ZPColorErr, &ZP, &ZPErr);

            if (nItems != 10) {
                sprintf(Message, "*** FATAL - Bad format in Transform Coefficients File: %s", buffer);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }
            iFilter = MapFilterToIndex[filterName-'A'];
            transCoeff->valid[iFilter] = valid;
            transCoeff->TColor = TColor;
            transCoeff->TColorErr = TColorErr;
            transCoeff->ZColor = ZColor;
            transCoeff->ZColorErr = ZColorErr;
            transCoeff->ZPColor[iFilter] = ZPColor;
            transCoeff->ZPColorErr[iFilter] = ZPColorErr;
            transCoeff->ZP[iFilter] = ZP;
            transCoeff->ZPErr[i] = ZPErr;
        }

        return true;
}


bool TransformToStandard(INSTRUMENTSTAR *instrumentStarHead, AIRMASS *airMass, TRANSCOEFF *transCoeffs) {

    INSTRUMENTSTAR *sptr;
    int iFilter;

    // Check that we have stars

    if (instrumentStarHead == nullptr) {
        mainWindow->StatusPrint("*** Info - Instrument star list is empty, nothing to do.");
        return false;
    }

    // Compute zero airmass magnitudes

    if (! ComputeZeroAirmassMags(instrumentStarHead, airMass)) {
        mainWindow->StatusPrint("*** FATAL - Transformations to standard mags failed in computing zero airmass mags");
        return false;
    }

    // Loop over stars converting to magnitude standard

    sptr = instrumentStarHead;
    while (sptr != nullptr) {

        // Loop over filters

        for (iFilter=0; iFilter<MAXNUMPHOTFILTERS; iFilter++) {
            double color = sptr->zeroAMMag[0] - sptr->zeroAMMag[1];
            color = transCoeffs->TColor*color + transCoeffs->ZColor;
            sptr->correctedMag[iFilter] = sptr->zeroAMMag[iFilter] + (transCoeffs->ZPColor[iFilter] * color + transCoeffs->ZP[iFilter]);
            double magErr = sptr->zeroAMMagErr[iFilter];
            double ZPErr = transCoeffs->ZPErr[iFilter];
            double ZPColorErr = transCoeffs->ZPColorErr[iFilter] * color;
            sptr->correctedMagErr[iFilter] = sqrt(magErr*magErr + ZPErr*ZPErr + ZPColorErr*ZPColorErr);
        }

        sptr = sptr->next;
    }

    return false;
}

bool loadDiffInstrumentMags(DIFFPHOTSET *setPtr) {

    FILE *fptr;
    char Message[1000], buffer[200], filter, *cptr1, *cptr2, ImageFileName[80], AUID[20];
    int starNum, UTHours, UTMins, UTSecs, starFlux, skyFlux, nRecords, seqNum, photVersion;
    int nItems, iStar;
    double ra, dec, hjd, ut, mag, magErr, fwhm, airmass, peak;
    DIFFPHOT *dpPtr;
    bool newDP;

    // Ask user for photometry file name & open it

    QFileDialog dialog(mainWindow, "Open differential photometry File");
    QString fileName = QFileDialog::getOpenFileName(mainWindow, "Open Photometry File", BASE_PATH, "All Files (*.*)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open differential photometry data file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Have a file, so init set

    setPtr->head = setPtr->tail = nullptr;
    setPtr->numStars = 0;

    // Read in photometry format version

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
        sprintf(Message, "*** FATAL - Can't read from photometry file: %s", FileName);
        mainWindow->StatusPrint(Message);
        fclose(fptr);
        return false;
    }
    nItems = sscanf(buffer, "Format: %d", &photVersion);
    if ((nItems != 1) || (photVersion < OLDEST_PHOTOMETRY_FORMAT) || (photVersion > CURRENT_PHOTOMETRY_FORMAT)) {
        sprintf(Message, "*** FATAL - Bad photometry format version: %s", buffer);
        mainWindow->StatusPrint(Message);
        fclose(fptr);
        return false;
    }

    // Read in photometry data, collecting up stars and phot data

    nRecords = 0;
    dpPtr = nullptr;
    do {
        // Read in a record

        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) break;

        peak = -1;
        switch (photVersion) {

            case CURRENT_PHOTOMETRY_FORMAT:
                nItems = sscanf(buffer, "%11s %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf %lf  %c",
                                    AUID, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &peak, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 15) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    fclose(fptr);
                    return false;
                }
                break;
            case 1:
                nItems = sscanf(buffer, "%d %d:%d:%d %lf %lf %lf %d %d %lf %lf %lf %lf  %c",
                                    &starNum, &UTHours, &UTMins, &UTSecs, &hjd, &ra, &dec, &starFlux, &skyFlux, &fwhm, &mag, &magErr, &airmass, &filter);

                if (nItems != 14) {
                    sprintf(Message, "*** Warning - Bad format in photometry data file: %s\n", FileName);
                    mainWindow->StatusPrint(Message);
                    fclose(fptr);
                    return false;
                }
                break;
            default:
                sprintf(Message, "*** FATAL - Bad photometry format version: %d", photVersion);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
        }


        ImageFileName[0] = 0;
        seqNum = -1;
        cptr1 = strstr(buffer, ".fits");
        if (cptr1 != nullptr) {
            cptr2 = strrchr(buffer, ' ');
            if (cptr2 != nullptr) {
                strncpy(ImageFileName, ++cptr2, sizeof(ImageFileName));
                cptr1 = strrchr(ImageFileName, '\n');
                *cptr1 = 0;
                cptr1 = strchr(ImageFileName,filter)+1;
                seqNum = atoi(cptr1);
            }
        }

        if (peak > PEAK_AT_SATURATION) {
            sprintf(Message, "*** Warning - Skipping photometry of star %19s at time: %d:%d:%d due to saturation, peak: %lf", AUID, UTHours, UTMins, UTSecs, peak);
            mainWindow->StatusPrint(Message);
            nRecords++;
            continue;
        }

        // Make photometry point

            // Find star for this record

        iStar = -1;
        for (int i=0; i<setPtr->numStars; i++) {
            if (strncmp(setPtr->stars[i].AUID, AUID, sizeof(AUID)) == 0) {
                iStar = i;
                break;
            }
        }
        if (iStar < 0) {
            DIFFSTAR *sPtr;
            iStar = setPtr->numStars++;
            if (setPtr->numStars > MAXNUMDIFFSTARS) {
                sprintf(Message, "*** Fatal - Too many differential stars: %d, max is: %d", setPtr->numStars, MAXNUMDIFFSTARS);
                mainWindow->StatusPrint(Message);
                fclose(fptr);
                return false;
            }
            sPtr = &setPtr->stars[iStar];
            strncpy(sPtr->AUID, AUID, sizeof(sPtr->AUID));
            sPtr->dec = dec;
            sPtr->ra = ra;
            sPtr->Use = true;
            for (int i=0; i<MAXNUMPHOTFILTERS; i++)
                sPtr->standardMag[i] = sPtr->standardMagErr[i] = -999.0;
            if (setPtr->numStars == 1)
                sPtr->type = DIFF_STAR_TYPES::VAR;
            else if (setPtr->numStars == 2)
                sPtr->type = DIFF_STAR_TYPES::COMP;
            else
                sPtr->type = DIFF_STAR_TYPES::CHECK;
        }

        if (dpPtr != nullptr) {
            newDP = (dpPtr->seqNum != seqNum) || (dpPtr->Filter != filter);
        } else {
            newDP = true;
        }
        if (newDP) {
            dpPtr = (DIFFPHOT *) malloc(sizeof(DIFFPHOT));
            if (dpPtr == nullptr) {
                mainWindow->StatusPrint("*** Warning - Can't allocate memory for photometry point");
                fclose(fptr);
                return false;
            }
            dpPtr->airMass = airmass;
            dpPtr->next = nullptr;
            dpPtr->prev = nullptr;
            dpPtr->Filter = filter;
            dpPtr->seqNum = seqNum;
            dpPtr->HJD = hjd;
            ConvertHMStoUT(UTHours, UTMins, UTSecs, &ut);
            dpPtr->UT = ut;
            strncpy(dpPtr->imageFileName, ImageFileName, sizeof(dpPtr->imageFileName));
            for (int i=0; i<MAXNUMDIFFSTARS; i++) {
                dpPtr->Mag[i] = dpPtr->MagErr[i] = -999.0;
            }
        }
        dpPtr->Mag[iStar] = mag;
        dpPtr->MagErr[iStar] = magErr;
        dpPtr->Colors[iStar] = -999.0;
        dpPtr->ColorErrs[iStar] = -999.0;
        dpPtr->transformedMags[iStar] = -999.0;
        dpPtr->transformedMagErrs[iStar] = -999.0;

        if (newDP) {
            if (setPtr->head == nullptr) {
                setPtr->head = setPtr->tail = dpPtr;
            } else {
                setPtr->tail->next = dpPtr;
                dpPtr->prev = setPtr->tail;
                setPtr->tail = dpPtr;
            }
        }

        nRecords++;
    } while (! feof(fptr));
    fclose(fptr);

    sprintf(Message, "*** Info - Read %d photometry records from file %s and put into %d stars",
            nRecords, FileName, setPtr->numStars);
    mainWindow->StatusPrint(Message);

    // Report to user results

    return true;
}

bool ComputeZeroAirmassMagsDiff(DIFFPHOTSET *setPtr, AIRMASS *airMassCoeffs) {

    DIFFSTAR *sPtr;
    DIFFPHOT *dpPtr;
    double err;

    // Compute zero airmass magnitudes of the photometry of these stars

    mainWindow->StatusPrint("*** Info - Computing zero air mass mags (ComputeAirMassCoeffDiff)");

    for (int iStar=0; iStar<setPtr->numStars; iStar++) {

        sPtr = &setPtr->stars[iStar];
        if (! sPtr->Use)
            continue;

        // Compute zero airmass mags for this diff phot

        dpPtr = setPtr->head;
        int iFilter=0;
        while (dpPtr != NULL) {
            switch(dpPtr->Filter) {
            case 'B':
                iFilter = 0;
                break;
            case 'V':
                iFilter = 1;
                break;
            case 'R':
                iFilter = 2;
                break;
            case 'I':
                iFilter = 3;
                break;
            }
            if (airMassCoeffs->Valid[iFilter]) {
                if (dpPtr->Mag[iStar] >= 0.0) {
                    dpPtr->zeroAMMags[iStar] = dpPtr->Mag[iStar] - airMassCoeffs->K[iFilter]*dpPtr->airMass;
                    err = airMassCoeffs->KErr[iFilter] * dpPtr->airMass;
                    err = dpPtr->MagErr[iStar]*dpPtr->MagErr[iStar] + err*err;
                    if (err >= 0.0)
                        err = sqrt(err);
                    else
                        err = dpPtr->MagErr[iStar];
                    dpPtr->zeroAMMagErrs[iStar] = err;
                } else {
                    dpPtr->zeroAMMags[iStar] = dpPtr->zeroAMMagErrs[iStar] = -999.0;
                }
            }
            dpPtr = dpPtr->next;
        }
    }

    mainWindow->StatusPrint("*** Info - Finished computing zero air mass mags (ComputeAirMassCoeffDiff)");

    return true;
}


bool ComputeZeroAirmassMags(INSTRUMENTSTAR *instrumentStarHead, AIRMASS *airMassCoeffs) {

    INSTRUMENTSTAR *sptr;
    PHOTOMETRYPOINT *pptr;
    int nPhots[MAXNUMPHOTFILTERS], i, j;
    double mags[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS], magErrs[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
    double airMass[MAXNUMPHOTFILTERS][MAXNUMPHOTMAGS];
    double K[MAXNUMPHOTFILTERS];
    double sumzamMag, sumwgt, zamMag, wgt;

    // Compute zero airmass magnitudes of the photometry of these "standard" stars

    mainWindow->StatusPrint("*** Info - Computing zero air mass mags (ComputeAirMassCoeff)");

    sptr = instrumentStarHead;
    while (sptr != NULL) {

        if (! sptr->Use) {
            sptr = sptr->next;
            continue;
        }

        // Collect up all photometry entries

        pptr = sptr->head;
        for (i=0; i<4; i++) nPhots[i] = 0;
        while (pptr != NULL) {
            switch(pptr->filter) {
                case 'B':
                    mags[0][nPhots[0]] = pptr->mag;
                    magErrs[0][nPhots[0]] = pptr->magErr;
                    airMass[0][nPhots[0]++] = pptr->airMass;
                    break;
                case 'V':
                    mags[1][nPhots[1]] = pptr->mag;
                    magErrs[1][nPhots[1]] = pptr->magErr;
                    airMass[1][nPhots[1]++] = pptr->airMass;
                    break;
                case 'R':
                    mags[2][nPhots[2]] = pptr->mag;
                    magErrs[2][nPhots[2]] = pptr->magErr;
                    airMass[2][nPhots[2]++] = pptr->airMass;
                    break;
                case 'I':
                    mags[3][nPhots[3]] = pptr->mag;
                    magErrs[3][nPhots[3]] = pptr->magErr;
                    airMass[3][nPhots[3]++] = pptr->airMass;
                    break;
            }
            pptr = pptr->next;
        }

        // Compute zero air mass mags

        for (i=0; i<4; i++) { // loop over b, v, r, i

            if (! airMassCoeffs->Valid[i])
                continue;
            K[i] = airMassCoeffs->K[i];

            if (nPhots[i] > 0) {
                sumzamMag = sumwgt = 0.0;
                for (j=0; j<nPhots[i]; j++) {
                    zamMag = mags[i][j] - K[i]*airMass[i][j];
                    wgt = 1.0 / (magErrs[i][j]*magErrs[i][j]);
                    sumzamMag += zamMag * wgt;
                    sumwgt += wgt;
                }
                zamMag = sumzamMag / sumwgt;
                sptr->zeroAMMag[i] = zamMag;
                sptr->zeroAMMagErr[i] = sqrt(1.0/sumwgt);
            } else {
                sptr->zeroAMMag[i] = 999.0;
            }
        }
        sptr = sptr->next;
    }
    mainWindow->StatusPrint("*** Info - Finished computing zero air mass mags (ComputeAirMassCoeff)");

    return true;
}


void WriteCCDAUTOPhotometry(INSTRUMENTSTAR *instrumentStarHead) {

    FILE *fptr;
    char Message[500];
    INSTRUMENTSTAR *sptr;

    // Ask user to browse for output file & open the file

    QFileDialog dialog(mainWindow, "Save Photometry File");
    QString fileName = QFileDialog::getSaveFileName(mainWindow, "Open File", BASE_PATH, "All Files (*.*)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return;

    fptr = fopen(FileName, "w");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open photometry output file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return;
    }

    // Loop over all stars

    fprintf(fptr, "Star #\t RA (hours)\t DEC (degs)\t B +/ Err\t V +/- Err\t R +/- Err\t I +/- Err\n");
    sptr = instrumentStarHead;
    while (sptr != nullptr) {

        fprintf(fptr, "%11s\t %lf\t %lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\t %6.3lf\n",
                sptr->AUID, sptr->ra, sptr->dec,
                sptr->correctedMag[0], sptr->correctedMagErr[0],
                sptr->correctedMag[1], sptr->correctedMagErr[1],
                sptr->correctedMag[2], sptr->correctedMagErr[2],
                sptr->correctedMag[3], sptr->correctedMagErr[3]);
        sptr = sptr->next;
    }

    fclose(fptr);
}


void WriteAAVSOPhotometry(INSTRUMENTSTAR *instrumentStarHead) {

    Q_UNUSED(instrumentStarHead);

}


void writeTransformedPhotometry(INSTRUMENTSTAR *instrumentStarHead, PHOTOMETRY_RECORD_TYPE type) {

    INSTRUMENTSTAR *isPtr;
    STAR star;
    PHOTOMETRYPOINT *pPtr;

    isPtr = instrumentStarHead;
    while (isPtr != nullptr) {
        star.standardStar = isPtr->matchPtr;
        strncpy(star.starID, isPtr->AUID, sizeof(star.starID));
        star.dec = isPtr->dec;
        star.ra = isPtr->ra;
        pPtr = isPtr->head;
        while (pPtr != nullptr) {
            star.flux = pPtr->starFlux;
            star.skyFlux = pPtr->skyFlux;
            star.fwhm = pPtr->fwhm;
//            star.mag = isPtr->correctedMag
            switch (type) {
                case PHOTOMETRY_RECORD_TYPE::CCDAUTO:
                    WriteCCDAUTOPhotometry(instrumentStarHead);
                    break;
                case PHOTOMETRY_RECORD_TYPE::AAVSO_EXTENDED:
                    WriteAAVSOPhotometry(instrumentStarHead);
                    break;
                case PHOTOMETRY_RECORD_TYPE::SCREEN:
                    break;
            }
        }
        isPtr = isPtr->next;
    }

}

bool doPlateSolutionAstrometryNet() {

    char Command[400], Message[500];
    double fieldCenterRA, fieldCenterDEC;
    int hours, mins, degs, result;
    double secs;

    fieldCenterDEC = fieldCenterRA = -999;
    double fieldSearchRadius = 1.0; // degrees
    double fieldScaleLowerBound = 0.1;
    double fieldScaleUpperBound = 1.0;
    ccd->Image.wcsValid = false;

    mainWindow->StatusPrint("*** Info - Performing automatic plate solving on current image using 'Astrometry.net' code.\n");

    // Get estimate of field center (RA,DEC)

    OBJECT obj;
    if (GetObjectInfo(ccd->Image.ObjectName, &obj)) {     // Get from object field in image
        sscanf(obj.ra, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &fieldCenterRA);
        fieldCenterRA *= 360./24.0;
        sscanf(obj.dec, "%d:%d:%lf", &degs, &mins, &secs);
        ConvertDMStoDEC(degs, mins, secs, &fieldCenterDEC);

    } else if (mainWindow->mount.IsConnected()) {   // Get from telescope if connected.
        mainWindow->mount.getRADEC(&fieldCenterRA, &fieldCenterRA);
        fieldCenterRA *= 360.0/24.0;

    } else {
        sprintf(Message, "*** Warning - Can't determine estimate of field center for image: %s (doPlateSolutionAstrometryNet)", ccd->Image.FileName);
    }

    // Construct "solve-field" command line to run Astrometry.net code
    // Format:  solve-field -3 <RA-center-in-degs> -4 <DEC-center-in-degs> -5 <search-radius-in-degs> -O -D /home/Observatory/ImageData/AstrometryTemp
    //          -L <low-bound-to-plate-scale> -H <high-bound-to-plate-scale> -u <units-of-plate-scale> <fits-file>

    if (fieldCenterRA >= 0.0) {
        sprintf(Command,
                "solve-field --config /etc/astrometry.cfg -3 %6.1lf -4 %6.1lf -5 %5.1lf -O -p -N none -l 30 -r -D %s -L %6.2lf -H %6.2lf -u app %s",
                fieldCenterRA, fieldCenterDEC, fieldSearchRadius, ASTROMETRY_TEMP_DIR, fieldScaleLowerBound, fieldScaleUpperBound, ccd->Image.FileName);
    } else {
        sprintf(Command, "solve-field --config /etc/astrometry -O -p -N none -l 30 -D %s -L %6.2lf -H %6.2lf -u app %s",
                ASTROMETRY_TEMP_DIR, fieldScaleLowerBound, fieldScaleUpperBound, ccd->Image.FileName);
    }
    result = system(Command);
    if (result != 0) {
        sprintf(Message, "*** Warning - Astrometry.net code returned exit error code: %i for image: %s\n", result, ccd->Image.FileName);
        mainWindow->StatusPrint(Message);
        return false;
    }
    sprintf(Message, "*** Info - Command was: %s", Command);
    mainWindow->StatusPrint(Message);

    // field solve success, get solution

    char *headerStr = nullptr;
    int nKeys=0;
    char WCSFileName[500];
    fitsfile *fptr;
    struct wcsprm *wcs;
    int nRejected, nWCS;

        // Open fits file for reading of solution (*.wcs file)

    char *cPtr1 = strrchr(ccd->Image.FileName, '/');
    if (cPtr1 == nullptr) {
        mainWindow->StatusPrint("*** Fatal - Can't find end of path in image file name.");
        return false;
    }
    cPtr1++;
    char *cPtr2 = strrchr(ccd->Image.FileName, '.');
    if (cPtr1 == nullptr) {
        mainWindow->StatusPrint("*** Fatal - Can't find start of file extension in image file name.");
        return false;
    }
//    cPtr2--;
    char baseName[100];
    memset(baseName, 0, sizeof(baseName));
    strncpy(baseName, cPtr1, (cPtr2-cPtr1));

    sprintf(WCSFileName, "%s/%s.wcs", ASTROMETRY_TEMP_DIR, baseName);
    int status = 0;
    if (ffopen(&fptr, WCSFileName, READONLY, &status)) {
        ShowFitsError();
        return false;
    }

        // Read in fits header int single string to be used by wcslib

    status = 0;
    fits_convert_hdr2str(fptr, 1, nullptr, 0, &headerStr, &nKeys, &status);

    if (status) {
        fits_report_error(stderr, status);
        // Don't forget to close the file on error
        fits_close_file(fptr, &status);
        return false;
    }

        // Setup WCS stuff (get info from fits header)

    status = wcspih(headerStr, nKeys, 0, 0, &nRejected, &nWCS, &wcs);
    if (status != 0) {
        // Handle error
    }

    memcpy(&ccd->Image.wcs, wcs, sizeof(wcsprm));
    ccd->Image.wcsValid = true;



    sprintf(Message, "*** Info - Successfully completed plate solution for %s", ccd->Image.FileName);
    mainWindow->StatusPrint(Message);

    return true;
}

void DoSpectraCalFrameSeries(void) {

    int i, iframe, sumd, pixval;
    int d[MAXNUMSPECCALS], m;
    int numFrames, nrows, ncols, npixels, nbytes;
    IMAGE calFrames[MAXNUMSPECCALS], *iptr;
    StartExposureParams2 expose;
    StartReadoutParams readout;
    char Message[500], FileName[300], baseFileName[50], objectName[50];
    bool gotBias, biasNeeded, success;
    double ccd_temp, bias_temp;

    // Check if linked to camera

    if (! ccd->Linked) {
        sprintf(Message, "Can't start spectra cal frames, link to camera first.\n");
        mainWindow->StatusPrint(Message);
        return;
    }

    /* Init controls */

    StopSeries = false;
    PauseSeries = false;

    // Init base file name based on cal type

    if (spectraCalFrameSettings.calType == 1) {
        strncpy(baseFileName, "CalCont", sizeof(baseFileName));
        strncpy(objectName, CALCONT_FRAME_OBJECT_NAME, sizeof(objectName));
    } else if (spectraCalFrameSettings.calType == 2) {
        strncpy(baseFileName, "CalBL", sizeof(baseFileName));
        strncpy(objectName, CALBL_FRAME_OBJECT_NAME, sizeof(objectName));
    } else {
        baseFileName[0] = 0;
        objectName[0] = 0;
    }

    /* Init frames */

    numFrames = spectraCalFrameSettings.numFrames;
    nrows = spectraCalFrameSettings.h;
    ncols = spectraCalFrameSettings.w;
    npixels = nrows*ncols;
    nbytes = npixels * int(sizeof(unsigned short));
    for (iframe=0; iframe<numFrames; iframe++) {
        iptr = &calFrames[iframe];
        strncpy(iptr->Filter, "C", sizeof(iptr->Filter));
        strncpy(iptr->FileName, "", sizeof(iptr->Filter));
        strncpy(iptr->ObjectName, objectName, sizeof(iptr->ObjectName)-1);
        iptr->light_frame.whichCCD = spectraCalFrameSettings.whichCCD;
        iptr->light_frame.binning = spectraCalFrameSettings.binning;
        iptr->light_frame.x = spectraCalFrameSettings.x;
        iptr->light_frame.y = spectraCalFrameSettings.y;
        iptr->light_frame.h = spectraCalFrameSettings.h;
        iptr->light_frame.w = spectraCalFrameSettings.w;
        iptr->dark_frame.active = false;
        iptr->light_frame.active = false;
        iptr->saved = false;
        iptr->DoFrame[BIAS_INDEX] = false;
        iptr->DoFrame[DARK_INDEX] = false;
        iptr->DoFrame[LIGHT_INDEX] = true;
        iptr->light_frame.CCDTemp = 999.0;
        iptr->light_frame.exposure = spectraCalFrameSettings.exposureTime;
        iptr->dark_frame.exposure = spectraCalFrameSettings.exposureTime;
        iptr->bias_frame.exposure = biasFrameSettings.exposureTime;
        iptr->light_frame.time = time_t(0.0);
        iptr->dark_frame.frame = (ushort *) realloc(nullptr, size_t(nbytes));
        iptr->bias_frame.frame = (ushort *) realloc(nullptr, size_t(nbytes));
        iptr->light_frame.frame = (ushort *) realloc(nullptr, size_t(nbytes));
    }

    // Set the bias frame settings

    gotBias = false;
    switch (spectraCalFrameSettings.biasOption) {
    case CAL_OPTION_AUTOMATIC:
        break;
    case CAL_OPTION_FORCE:
        gotBias = true;
        ccd->Image.DoFrame[BIAS_INDEX] = true;
        break;
    case CAL_OPTION_FROMFILE:
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    case CAL_OPTION_DONTDO:
        if (spectraCalFrameSettings.darkMethod == DARK_FRAME_METHODS::RATE) {
            sprintf(Message, "*** Fatal - Can't do dark frame rate method without a bias frame.\n");
            mainWindow->StatusPrint(Message);        
            for (iframe=0; iframe<numFrames; iframe++) {  // Free up spectra cal frame memory
                free(calFrames[iframe].light_frame.frame);
                free(calFrames[iframe].dark_frame.frame);
                free(calFrames[iframe].bias_frame.frame);
            }
            return;
        }
        gotBias = false;
        ccd->Image.DoFrame[BIAS_INDEX] = false;
        break;
    }

    /* Init expose/readout data */

    expose.ccd = ushort(spectraCalFrameSettings.whichCCD);
    expose.abgState = 0;
    expose.exposureTime = ulong(100.0 * spectraCalFrameSettings.exposureTime);
    expose.readoutMode = ushort(spectraCalFrameSettings.binning);
    expose.left = ushort(spectraCalFrameSettings.x);
    expose.top = ushort(spectraCalFrameSettings.y);
    expose.width = ushort(spectraCalFrameSettings.w);
    expose.height = ushort(spectraCalFrameSettings.h);
    readout.ccd = expose.ccd;
    readout.readoutMode = ushort(spectraCalFrameSettings.binning);
    readout.left = ushort(spectraCalFrameSettings.x);
    readout.top = ushort(spectraCalFrameSettings.y);
    readout.width = ushort(spectraCalFrameSettings.w);
    readout.height = ushort(spectraCalFrameSettings.h);

    /* Loop over exposing spectra cal frames */

    ccd->Image.light_frame.w = spectraCalFrameSettings.w;
    ccd->Image.light_frame.h = spectraCalFrameSettings.h;
    SeriesStarted = true;
    for (iframe=0; iframe<numFrames; iframe++) {

        /* Expose spectra cal frame */

        sprintf(Message, "%d", iframe+1);
        mainWindow->SetExposureNumberLabel(Message);

        iptr = &calFrames[iframe];
        sprintf(Message, "Exposing spectra cal frame #%d, %f sec.\n",
                iframe, spectraCalFrameSettings.exposureTime);
        mainWindow->StatusPrint(Message);

        // Get current ccd temp

        success = GetCCDTemperature(ccd, &ccd_temp);
        if (!success) {
            mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature, aborting exposure...\n");
            SeriesStarted = false;
            for (iframe=0; iframe<numFrames; iframe++) {  // Free up spectra cal frame memory
                free(calFrames[iframe].light_frame.frame);
                free(calFrames[iframe].dark_frame.frame);
                free(calFrames[iframe].bias_frame.frame);
            }
            return;
        }
        iptr->light_frame.CCDTemp = ccd_temp;

        /* Check if bias frame needed */

        if (spectraCalFrameSettings.biasOption == CAL_OPTION_AUTOMATIC) {
            bias_temp = ccd->Image.bias_frame.CCDTemp;
            biasNeeded = ((fabs(bias_temp - ccd_temp) > MAXTEMPDIFF) ||
                          (!ccd->Image.bias_frame.active) ||
                          (spectraCalFrameSettings.binning != ccd->Image.bias_frame.binning) ||
                          (spectraCalFrameSettings.whichCCD != ccd->Image.bias_frame.whichCCD) ||
                          (spectraCalFrameSettings.x != ccd->Image.bias_frame.x) ||
                          (spectraCalFrameSettings.y != ccd->Image.bias_frame.y) ||
                          (spectraCalFrameSettings.w != ccd->Image.bias_frame.w) ||
                          (spectraCalFrameSettings.h != ccd->Image.bias_frame.h));
            if (biasNeeded) {
                iptr->DoFrame[BIAS_INDEX] = true;
            } else {
                iptr->DoFrame[BIAS_INDEX] = false;
            }
            gotBias = true;
        } else if (spectraCalFrameSettings.biasOption == CAL_OPTION_FROMFILE) {
            gotBias = readBias(spectraCalFrameSettings.BiasDir, iptr, LIGHT_INDEX);
            if (!gotBias) {
                sprintf(Message, "*** Warning - Couldn't find compatible bias frame\n"
                                 " in directory: %s, forcing bias frame\n", spectraCalFrameSettings.BiasDir);
                mainWindow->StatusPrint(Message);
                iptr->DoFrame[BIAS_INDEX] = true;
                gotBias = true;
            } else {
                iptr->DoFrame[BIAS_INDEX] = false;
            }
        } else if (spectraCalFrameSettings.biasOption == CAL_OPTION_FORCE) {
            gotBias = true;
            iptr->DoFrame[BIAS_INDEX] = true;
        }

        CancelCurrentAcquire = false;
        progressDialog->CancelRequested = false;
        snapImaging(ccd, &expose, &readout, iptr);
        if (progressDialog->CancelRequested || StopSeries) {
            for (iframe=0; iframe<numFrames; iframe++) {  // Free up spectra cal frame memory
                free(calFrames[iframe].light_frame.frame);
                free(calFrames[iframe].dark_frame.frame);
                free(calFrames[iframe].bias_frame.frame);
            }
            StopSeries = false;
            SeriesStarted = false;
            return;
        }

        /* subtract out the bias, and adjust the image if required */

        if (gotBias) {
            for (i = readout.width*readout.height; --i >= 0; ) {
                pixval = iptr->light_frame.frame[i] - iptr->bias_frame.frame[i];
                if (pixval < 0)
                    pixval = 0;
                else if (pixval > 65535)
                    pixval = 65535;
                iptr->light_frame.frame[i] = ushort(pixval);
            }
        }

        /* Display spectra cal */

//        memcpy(ccd->Image.light_frame.frame, iptr->dark_frame.frame, size_t(nbytes));
        loadImageImaging(iptr->light_frame.frame, iptr->light_frame.w, iptr->light_frame.h);

        /* update frame parms */

        iptr->dark_frame.active = true;
        iptr->light_frame.active = true;
        iptr->saved = false;
        if (ccd->filterPosition <= 0) {
            iptr->Filter[0] = 'C';
        } else {
            iptr->Filter[0] = filterSet[ccd->filterPosition];
        }
        iptr->Filter[1] = '\000';

        /* Save spectra cal frame if required */

        if (spectraCalFrameSettings.saveEachFrame) {
            if (spectraCalFrameSettings.exposureTime >= 10.0) {
                sprintf(FileName, "%s/%s%s_%ds_%03d.fits", spectraCalFrameSettings.imageDir, baseFileName,
                        binningString[iptr->light_frame.binning],
                        int(spectraCalFrameSettings.exposureTime), iframe);
            } else {
                sprintf(FileName, "%s/%s%s_%dms_%03d.fits", spectraCalFrameSettings.imageDir, baseFileName,
                        binningString[iptr->light_frame.binning],
                        int(spectraCalFrameSettings.exposureTime*1000), iframe);
            }
            strncpy(iptr->light_frame.UT, "", sizeof(iptr->light_frame.UT)-1);
            strncpy(iptr->light_frame.UTDATE, "", sizeof(iptr->light_frame.UTDATE)-1);
            writeFITS(iptr, LIGHT_INDEX, FileName, iptr->ObjectName);
        }
    }

    /* Combine spectra cal frames */

    for (i=npixels; --i>=0; ) {
        sumd = 0;
        for (iframe=0; iframe<numFrames; iframe++) {
            iptr = &calFrames[iframe];
            d[iframe] = iptr->light_frame.frame[i];
            sumd += d[iframe];
        }
        if (spectraCalFrameSettings.combineMethod == 1) {
            m = imedian(d, numFrames);
        } else {
            m = int(double(sumd)/numFrames);
        }
        ccd->Image.light_frame.frame[i] = ushort(m);
    }
    ccd->Image.light_frame.active = true;
    ccd->Image.light_frame.whichCCD = spectraCalFrameSettings.whichCCD;
    ccd->Image.light_frame.binning = spectraCalFrameSettings.binning;
    ccd->Image.light_frame.x = spectraCalFrameSettings.x;
    ccd->Image.light_frame.y = spectraCalFrameSettings.y;
    ccd->Image.light_frame.w = spectraCalFrameSettings.w;
    ccd->Image.light_frame.h = spectraCalFrameSettings.h;
    ccd->Image.light_frame.exposure = spectraCalFrameSettings.exposureTime;
    ccd->Image.light_frame.CCDTemp = calFrames[numFrames/2].light_frame.CCDTemp;
    ccd->Image.light_frame.AirTemp = calFrames[numFrames/2].light_frame.AirTemp;
    ccd->Image.light_frame.focusPosition = calFrames[numFrames/2].light_frame.focusPosition;
    if (ccd->filterPosition <= 0) {
        ccd->Image.Filter[0] = 'C';
    } else {
        ccd->Image.Filter[0] = filterSet[ccd->filterPosition];
    }
    ccd->Image.Filter[1] = '\000';

    /* Write out combined spectra cal frame */

    iptr = &ccd->Image;
    if (spectraCalFrameSettings.exposureTime >= 10.0) {
        sprintf(FileName, "%s/%s%s_%ds.fits", spectraCalFrameSettings.imageDir, baseFileName,
                binningString[iptr->light_frame.binning],
                int(spectraCalFrameSettings.exposureTime));
    } else {
        sprintf(FileName, "%s/%s%s_%dms.fits", spectraCalFrameSettings.imageDir, baseFileName,
                binningString[iptr->light_frame.binning],
                int(spectraCalFrameSettings.exposureTime*1000));
    }
    strncpy(iptr->light_frame.UT, "", sizeof(ccd->Image.light_frame.UT)-1);
    strncpy(iptr->light_frame.UTDATE, "", sizeof(ccd->Image.light_frame.UTDATE)-1);
    strncpy(ccd->Image.ObjectName, objectName, sizeof(ccd->Image.ObjectName)-1);
    iptr->light_frame.time = calFrames[0].light_frame.time;
    writeFITS(&ccd->Image, LIGHT_INDEX, FileName, ccd->Image.ObjectName);

    // Display combined spectra cal frame

    loadImageImaging(iptr->light_frame.frame, iptr->light_frame.w, iptr->light_frame.h);

    // Free up spectra cal frame memory

    for (iframe=0; iframe<numFrames; iframe++) {
        free(calFrames[iframe].light_frame.frame);
        free(calFrames[iframe].dark_frame.frame);
        free(calFrames[iframe].bias_frame.frame);
    }
    SeriesStarted = false;

    return;
}
