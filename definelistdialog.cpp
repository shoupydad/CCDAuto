#include "definelistdialog.h"
#include "ui_definelistdialog.h"
#include <QFileDialog>
#include <QBitArray>
#include "mainwindow.h"
#include "doroutines.h"
#include "externs.h"

extern MainWindow *mainWindow;

DefineListDialog::DefineListDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DefineListDialog)
{
    ui->setupUi(this);

    StarListDefinedFromStandard = false;
    currentStarNum = 0;
}

DefineListDialog::~DefineListDialog()
{
    delete ui;
}

void DefineListDialog::on_AddStarButton_clicked() {

    char buffer[160];
    STAR star;

    currentImageWindow->GetStellarPSFX(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &star.x);
    currentImageWindow->GetStellarPSFY(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &star.y);
    currentImageWindow->GetStellarPSFMax(buffer, sizeof(buffer));
    sscanf(buffer, "%d", &star.max);
    currentImageWindow->GetStellarPSFFWHM(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &star.fwhm);
    currentImageWindow->GetPhotometryMag(buffer, sizeof(buffer));
    sscanf(buffer, "%lf -/+ %lf", &star.mag, &star.magErr);
    currentImageWindow->GetStarFlux(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &star.flux);
    currentImageWindow->GetSkyFlux(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &star.skyFlux);
    star.standardStar = nullptr;
    if (ccd->Image.wcsValid) {
        Pixel2Equatorial(star.x, star.y, &star.ra, &star.dec);
    }
    if (strlen(ccd->Image.ObjectName) > 0) {
        sprintf(star.starID, "%s-%03i", ccd->Image.ObjectName, currentStarNum-1);  // Using -1 because ImageArea already increments it
    } else {
        sprintf(star.starID, "unknown-%03i", currentStarNum-1);
    }

    AddStar(&CurrentStarList, &star);
    StarListDefinedFromStandard = false;
}

void DefineListDialog::on_DeleteStarButton_clicked() {

    DeleteStar(&CurrentStarList);
}

void DefineListDialog::on_FromFileButton_clicked() {

    char Message[240], buffer[250], starID[STARID_LENGTH];
    int nItems, nStars;
    double ra, dec, x, y;
    FILE *fptr;
    STAR *sptr, *endPtr;

    QFileDialog dialog(this, "Open File");
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", BASE_PATH, "All Files (*.*)");
    QByteArray ba = fileName.toLocal8Bit();
    const char *FileName = ba.data();

    if (fileName == nullptr)
        return;

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open ref. stars data file: %s\n", FileName);
        mainWindow->StatusPrint(Message);
        return;
    }

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
    }
        // Read in column headings

    nStars = 0;
    clearListStars(&CurrentStarList);
    endPtr = CurrentStarList;
    do {
        if (fgets(buffer, sizeof(buffer), fptr) == nullptr)
            break;
        nItems = sscanf(buffer, "%20s %lf %lf %lf %lf", starID, &ra, &dec, &x, &y);
        if (nItems != 5)
            break;
        if ((x < 0.0) || (x > ccd->Image.light_frame.w) ||
                (y < 0.0) || (y > ccd->Image.light_frame.h))   // skip this star if outside fov
            continue;
        sptr = (STAR *) malloc(sizeof(STAR));
        if (sptr == nullptr) {
            mainWindow->StatusPrint("*** Warning - Can't allocate memory for star.\n");
            fclose(fptr);
            return;
        }
        sptr->ra = ra;  sptr->dec = dec;
        sptr->x  = x;   sptr->y   = y;
        sptr->prev = nullptr;
        sptr->next = nullptr;
        sptr->standardStar = nullptr;
        strncpy(sptr->starID, starID, sizeof(sptr->starID));
        if (CurrentStarList == nullptr) {
            CurrentStarList = sptr;
            endPtr = sptr;
        } else {
            endPtr->next = sptr;
            sptr->prev = endPtr;
            endPtr = sptr;
        }
        nStars++;
    } while (! feof(fptr));
    fclose(fptr);
    sprintf(Message, "*** Info - Read in %d stars from file: %s\n", nStars, FileName);
    mainWindow->StatusPrint(Message);
    CurrentStarListDefined = true;
    StarListDefinedFromStandard = false;
}


void DefineListDialog::on_ClearListButton_clicked() {

    clearListStars(&CurrentStarList);
}

void DefineListDialog::on_AutoDefineButton_clicked() {

    int numStars;

    doAutoDefine(&numStars);
    StarListDefinedFromStandard = false;
    return;
}


bool DefineListDialog::doAutoDefine(int *numStarsFound) {

    char buffer[80];
    FRAME *frame;
    int x0, y0, x, y, numStars, findRad;
    bool Found;
    double rad;

    /* Start with empty star list */

    clearListStars(&CurrentStarList);
    StopAutoDefine = false;

    frame = &ccd->Image.light_frame;
    x0 = frame->x;
    y0 = frame->y;

    numStars = 0;
    rad = photometrySettings.aperatureRadius;
    findRad = int(photometrySettings.findRadius);
    STAR star;
    for (y=y0+findRad; y<y0+frame->h-findRad; y+=2*findRad) {
        usleep(10000);
        if (StopAutoDefine)
            break;
        for (x=x0+findRad; x<x0+frame->w-findRad; x+=2*findRad) {
            if (x > 0) {
                Found = FindStar(frame, x-findRad, y-findRad, x+findRad, y+findRad, &star);
                sprintf(buffer, "%d", star.max);
                currentImageWindow->SetStellarPSFMax(buffer);
                if (Found) {
                    if (doHalfFluxDiameter(&ccd->Image, &star)) {
                        doPhotometry(&ccd->Image, CURRENTIMAGEWINDOW, false, &star);
                        if ((star.fwhm > photometrySettings.minFWHM) &&
                            (star.fwhm < photometrySettings.maxFWHM) && (star.x-rad > 0.0) &&
                            (star.x+rad < x0+frame->w) && (star.y-rad > 0.0) &&
                            (star.y+rad < y0+frame->h)) {
                            if (ccd->Image.wcsValid) {
                                Pixel2Equatorial(star.x,star.y, &star.ra, &star.dec);
                            }
                            if (strlen(ccd->Image.ObjectName) > 0) {
                                sprintf(star.starID, "%s-%03i", ccd->Image.ObjectName, currentStarNum);
                            } else {
                                sprintf(star.starID, "unknown-%03i", currentStarNum);
                            }
                            star.standardStar = nullptr;
                            currentImageWindow->MarkStar(&star);
                            if (! AddStar(&CurrentStarList, &star))
                                continue;
                            currentStarNum++;
                            numStars++;
                        }
                    }
                }
            }
        }
    }
    *numStarsFound = numStars;
    return (numStars > 0);
}

void DefineListDialog::on_StopAutoButton_clicked() {

    StopAutoDefine = true;
}

void DefineListDialog::on_ToFileButton_clicked() {

    int nStars;
    char buffer[160];
    FILE *fptr;
    STAR *sptr;
    char *FileName, Message[300], Prompt[160], dir[200];
    QString fileName;
    QByteArray ba;

    // Prompt for file name & check if exists

    QFileDialog dialog(this, "Save File");
    strncpy(dir, DEFAULT_IMAGE_DIRECTORY, sizeof(dir));

    do {
        fileName = QFileDialog::getSaveFileName(this, "Save File", dir, "All Files (*.*)");
        ba = fileName.toLocal8Bit();
        FileName = ba.data();

        if (fileName == nullptr)
            return;
        fptr = fopen(FileName, "r");

        // If file exists ask if user wants to overwrite

        if (fptr != nullptr) {
            fclose(fptr);
            sprintf(Prompt, "File %s exists, overwrite it?", FileName);
            int ret = MessageBox(Prompt, YESNO, false);
            switch (ret) {
                case CANCEL:  // do nothing & return
                    return;
                case YES: // delete file so can write new one
                    remove(FileName);
                    fptr = nullptr;
                    break;
                case NO: // display save file dialog again
                    break;
            }
        }
        if (fptr == nullptr) break;
    } while (true);

    // Open file for writing and write list out

    fptr = fopen(FileName, "w");

    if (fptr == nullptr) {
        sprintf(Message, "Can't open file: %s for writing star list.\n", FileName);
        MessageBox(Message, OKAY, true);
        return;
     }

    sprintf(buffer, "                  ID   RA(J2000)    DEC(J2000)    x      y\n");
    fputs(buffer, fptr);

    sptr = CurrentStarList;
    nStars = 0;
    while (sptr != nullptr) {
        sprintf(buffer, "%20s %12.8lf %12.8lf %6d %6d\n",
                sptr->starID, sptr->ra, sptr->dec, int(sptr->x), int(sptr->y));
        fputs(buffer, fptr);
        nStars++;
        sptr = sptr->next;
    }
    fclose(fptr);
    sprintf(buffer, "*** Info - Wrote %d stars to file: %s\n", nStars, FileName);
            mainWindow->StatusPrint(buffer);
}

void DefineListDialog::on_OkayButton_clicked() {

    STAR *sptr, *next;
    char buffer[120];
    int nStars;

    // Count number of stars defined

    sptr = CurrentStarList;
    nStars = 0;
    while (sptr != nullptr) {
        nStars++;
        sptr = sptr->next;
    }
    sprintf(buffer, "*** INFO - Star list define with %d stars...\n", nStars);
    mainWindow->StatusPrint(buffer);

    // Mark list as defined

    if (nStars > 0)
        CurrentStarListDefined = true;

    // delete "saved old " list

    sptr = CurrentStarListSave;
    while (sptr != nullptr) {
        next = sptr->next;
        free(sptr);
        sptr = next;
    }
    CurrentStarListSave = nullptr;

    hide();
    return;
}

void DefineListDialog::on_CancelButton_clicked() {

    clearListStars(&CurrentStarList);

    CurrentStarList = CurrentStarListSave;
    hide();
}


void DefineListDialog::ShowTheDialog() {

    show();
}


void DefineListDialog::HideTheDialog() {

    hide();
}



void DefineListDialog::on_DiffPhotButton_clicked() {

    int answer, status, position, hoursRA, degsDEC, minsRA, minsDEC;
    double secsRA, secsDEC, minDist;
    double exposureTime, delRA, delDEC, dist, colorIndex[200];
    STAR *bFilterStarList, *vFilterStarList, *bSPtr, *vSPtr;
    STAR *matchPtr, *matchedStars[200][2];
    char Message[200];
    bool acquireNew, doPhotCals;

    // Confirm with user to proceed

    answer = MessageBox("This procedure auto finds list of stars in B & V images, "
                        "and allows you to select differential photometry stars: Var, Comp, multiple Checks\n"
                        "Want to proceed?", YESNO, false);
    if (answer != YES) return;

    // Ask user if using new images or images stored on disk

    answer = MessageBox("Do you want to acquire new B & V images or use ones stored on disk (Yes -> new, No -> disk, or cancel)?", YESNO, false);
    if (answer == CANCEL) return;
    acquireNew = (answer == YES);

    doPhotCals = false;
    if (! acquireNew) {
        answer = MessageBox("Do you want to do photometric calibrations?", YESNO, false);
        if (answer == CANCEL) return;
        doPhotCals = (answer == YES);
    }

    // Make sure user has defined the "auto find" parameters

    answer = MessageBox("Have you set appropriate values for the auto define parameters in photometry settings?", YESNO, false);
    if (answer != YES) return;

    // Define queryRDialog just in case...

    if (queryIDialog == nullptr)
        queryIDialog = new QueryiDialog();

    // Get B filter image (either acquire new or read from disk)

    if (acquireNew) {

        // Ask user for appropriate exposure time

        if (queryRDialog == nullptr)
            queryRDialog = new QueryRDialog();

        if (! queryRDialog->QueryR("Enter exposure time for B filter", &exposureTime, "(sec)", 0.1, 60.0))
            return;

        // Let user know we will take a B image of the current field

        answer = MessageBox("About to take a B image of the current star field", OKAY, false);
        if (answer != OKAY) return;

        // Take exposure in B filter

        position = 1;
        doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
        singleSettings.exposureTime = exposureTime;
        if (! ExposeSingleFrame(CURRENTIMAGEWINDOW)) return;

    } else { // Load B filter image from disk

        mainWindow->StatusPrint("*** Info - Open B filter image.");
        if (doPhotCals) {
            if (! mainWindow->OpenAndCalibrateImage())
                return;
        } else {
            if (! mainWindow->OpenImage())
                return;
        }
    }
    mainWindow->UsingAstrometryNet = true;
    if (! ccd->Image.wcsValid) {
        if (! doPlateSolutionAstrometryNet())
            return;
    }
//    if ((plateSolution.status == 0) && (ccd->Image.plateSolution.status != 0))
//        memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(ccd->Image.plateSolution));

    // Auto find all stars in B field

    if (! doAutoDefine(&numBStars)) return;
    doCopyStarList(&bFilterStarList, CurrentStarList);
    measureListStars(&ccd->Image, bFilterStarList);

    // Get V filter image (either acquire new or read from disk)

    if (acquireNew) {

        // Ask user for appropriate exposure time

        if (! queryRDialog->QueryR("Enter exposure time for V filter", &exposureTime, "(sec)", 0.1, 60.0))
            return;

        // Let user know we will take a V image of the current field

        answer = MessageBox("About to take a V image of the current star field", OKAY, false);
        if (answer != OKAY) return;

        // Take exposure in V filter

        position = 2;
        doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
        singleSettings.exposureTime = exposureTime;
        if (! ExposeSingleFrame(CURRENTIMAGEWINDOW)) return;

    } else { // Load V filter image from disk

        mainWindow->StatusPrint("*** Info - Open V filter image.");
        if (doPhotCals) {
            if (! mainWindow->OpenAndCalibrateImage())
                return;
        } else {
            if (! mainWindow->OpenImage())
                return;
        }
    }
    if (!ccd->Image.wcsValid) {
        if (! doPlateSolutionAstrometryNet())
            return;
    }
//    if ((plateSolution.status == 0) && (ccd->Image.plateSolution.status != 0))
//        memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(ccd->Image.plateSolution));

    // Auto find all stars in V field

    if (! doAutoDefine(&numVStars)) return;
    doCopyStarList(&vFilterStarList, CurrentStarList);
    measureListStars(&ccd->Image, vFilterStarList);

    // Match up stars from B and V images

    bSPtr = bFilterStarList;
    int numStars = 0;
    double cosdec = cos(bSPtr->dec*DEG2RAD);
    matchPtr = nullptr;
    while (bSPtr != nullptr) {
        vSPtr = vFilterStarList;
        minDist = 999999.0;
        while (vSPtr != nullptr) {
            delRA = (bSPtr->ra-vSPtr->ra)*cosdec*15.0;
            delDEC = bSPtr->dec - vSPtr->dec;
            dist = delRA*delRA + delDEC*delDEC;
            if (dist > 0.0) dist = sqrt(dist);
            dist *= 3600.0;
            if (dist < minDist) {
                minDist = dist;
                matchPtr = vSPtr;
            }
            vSPtr = vSPtr->next;
        }
        vSPtr = matchPtr;
        if (minDist > 5.0) {
            sprintf(Message, "*** Warning - Can't match star #%d between B & V (dist=%lf)", numStars+1, minDist);
            mainWindow->StatusPrint(Message);
            vSPtr = nullptr;
        }
        if (vSPtr != nullptr) {
            matchedStars[numStars][0] = bSPtr;
            matchedStars[numStars][1] = vSPtr;
            strncpy(vSPtr->starID, bSPtr->starID, sizeof(vSPtr->starID));
            numStars++;
        }
        bSPtr = bSPtr->next;
    }

    // Show user matched stars

    sprintf(Message, "*** Info - matched %d stars from B-filter to V-filter\n", numStars);
    mainWindow->StatusPrint(Message);

    currentImageWindow->ClearMarkedStarList();
    for (int i=0; i<numStars; i++) {
        bSPtr = matchedStars[i][0];
        vSPtr = matchedStars[i][1];
        ConvertRAtoHMS(bSPtr->ra, &hoursRA, &minsRA, &secsRA);
        ConvertDECtoDMS(bSPtr->dec, &degsDEC, &minsDEC, &secsDEC);
        colorIndex[i] = bSPtr->mag-vSPtr->mag;
        sprintf(vSPtr->starID, "%s-%03d", ccd->Image.ObjectName,  i);
        sprintf(bSPtr->starID, "%s-%03d", ccd->Image.ObjectName,  i);
        sprintf(Message, "%s   %02d:%02d:%4.1lf   %02d:%02d:%4.1lf   %6.3lf +/- %5.3lf   %6.3lf +/- %5.3lf   %6.3lf",
                vSPtr->starID, hoursRA, minsRA, secsRA, degsDEC, minsDEC, secsDEC, bSPtr->mag, bSPtr->magErr,
                vSPtr->mag, vSPtr->magErr, colorIndex[i]);
        mainWindow->StatusPrint(Message);
        currentImageWindow->MarkStar(vSPtr);
    }

    // Ask user to pick variable, comp, and check stars

    char varStarID[21], compStarID[21], checkStarID[21];
    varStarID[0] = compStarID[0] = checkStarID[0] = 0;
    STAR varStar,  compStar, checkStar;
    if (querySDialog == nullptr)
        querySDialog = new QuerySDialog();
    bool found = false;
    do {
        if (! querySDialog->ExecTheDialog("Enter star ID for Var", varStarID, sizeof(varStarID)))
            return;
        for (int iStar=0; iStar<numStars; iStar++) {
            if (strcmp(matchedStars[iStar][0]->starID, varStarID) == 0) {
                memcpy(&varStar, matchedStars[iStar][0], sizeof(STAR));
                found = true;
            }

        }
        if (! found) {
            sprintf(Message, "*** Warning - Can't find Var star: %s. Try again...", varStarID);
            mainWindow->StatusPrint(Message);
        }
    } while (! found);

    found = false;
    do {
        if (! querySDialog->ExecTheDialog("Enter star ID for Comp", compStarID, sizeof(compStarID)))
            return;
        for (int iStar=0; iStar<numStars; iStar++) {
            if (strcmp(matchedStars[iStar][0]->starID, compStarID) == 0) {
                memcpy(&compStar, matchedStars[iStar][0], sizeof(STAR));
                found = true;
            }
        }
        if (! found) {
            sprintf(Message, "*** Warning - Can't find Comp star: %s. Try again...", compStarID);
            mainWindow->StatusPrint(Message);
        }
    } while (! found);

    found = false;
    do {
        if (! querySDialog->ExecTheDialog("Enter star ID for Check", checkStarID, sizeof(checkStarID)))
            return;
        for (int iStar=0; iStar<numStars; iStar++) {
            if (strcmp(matchedStars[iStar][0]->starID, checkStarID) == 0) {
                memcpy(&checkStar, matchedStars[iStar][0], sizeof(STAR));
                found = true;
            }
        }
        if (! found) {
            sprintf(Message, "*** Warning - Can't find Check star: %s. Try again...", checkStarID);
            mainWindow->StatusPrint(Message);
        }
    } while (! found);

    // Rearrange star list so that Var is 0, comp is 1 and check is 2

    clearListStars(&CurrentStarList);
    sprintf(varStar.starID, "%s-%03d", ccd->Image.ObjectName,  0);
    AddStar(&CurrentStarList, &varStar);
    sprintf(compStar.starID, "%s-%03d", ccd->Image.ObjectName,  1);
    AddStar(&CurrentStarList, &compStar);
    sprintf(checkStar.starID, "%s-%03d", ccd->Image.ObjectName,  2);
    AddStar(&CurrentStarList, &checkStar);

    int i=3;
    for (int iStar=0; iStar<numStars; iStar++) {
        if ((strcmp(matchedStars[iStar][0]->starID,varStarID) != 0) &&
            (strcmp(matchedStars[iStar][0]->starID, compStarID) != 0) &&
            (strcmp(matchedStars[iStar][0]->starID, checkStarID) != 0)) {
            sprintf(matchedStars[iStar][0]->starID, "%s-%03d", ccd->Image.ObjectName,  i++);
            AddStar(&CurrentStarList, matchedStars[iStar][0]);
        }
    }

    // Save results to file for use with future images to take.

    on_ToFileButton_clicked();

    // Free up V filter star list as we don't need it anymore

    clearListStars(&bFilterStarList);
    clearListStars(&vFilterStarList);
    StarListDefinedFromStandard = false;

    return;
}


void DefineListDialog::on_FromAAVSOButton_clicked() {

    int answer, numStars;
    char fieldName[80], Message[500];
    STAR_FIELD_TYPES fieldType;

    // Ask user if using standard field or custom field

    answer = yesNoDialog->ShowTheDialog("Want to define list from standard field or custom field "
                             "Yes=Standard, No=Custom, Cancel=Abort");

    if (answer == CANCEL) return;

    // If standard star field, ask for which one

    if (answer == YES) {
        fieldType = STAR_FIELD_TYPES::STANDARD_PHOT_FIELD;
        if (querySDialog == nullptr)
            querySDialog = new QuerySDialog();
        fieldName[0] = 0;
        if (! querySDialog->ExecTheDialog("Enter standard field name: ", fieldName, sizeof(fieldName)))
            return;

        // Find standard field in list

        mainWindow->standardStarHead = loadAAVSOFieldStarsByName(fieldName, fieldType);
        if (mainWindow->standardStarHead == nullptr) {
            sprintf(Message, "*** Warning - Can't find standard field: %s", fieldName);
            mainWindow->StatusPrint(Message);
            return;
        }

    // if custom, ask for field center and size and limiting magnitude

    } else {

        fieldType = STAR_FIELD_TYPES::TARGET_STAR_FIELD;
        if (querySDialog == nullptr)
            querySDialog = new QuerySDialog();
        fieldName[0] = 0;
        if (! querySDialog->ExecTheDialog("Enter target field name: ", fieldName, sizeof(fieldName)))
            return;
        mainWindow->targetStarHead = loadAAVSOFieldStarsByName(fieldName, fieldType);
        if (mainWindow->targetStarHead == nullptr) {
            sprintf(Message, "*** Warning - Can't find target field: %s", fieldName);
            mainWindow->StatusPrint(Message);
            return;
        }
    }

    // Clear out any previous list

    clearListStars(&CurrentStarList);

    // Check if image has plate solution

    if (! mainWindow->UsingAstrometryNet) {
        if ((plateSolution.status == 0) && (ccd->Image.plateSolution.status != 0))
            memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(ccd->Image.plateSolution));

        if (ccd->Image.plateSolution.status != 0) {
            mainWindow->StatusPrint("*** Fatal - Current image needs plate solution to define star list from AAVSO field");
            return;
        }
    } else {
        if (! ccd->Image.wcsValid) {
            mainWindow->StatusPrint("*** Fatal - Current image needs plate solution to define star list from AAVSO field");
            return;
        }
    }

    // Convert stars RA & DEC into pixel position based on plate solution & form list

    if (fieldType == STAR_FIELD_TYPES::STANDARD_PHOT_FIELD)
        numStars = StandardStarsToStarList(mainWindow->standardStarHead, &CurrentStarList);
    else {
        numStars = StandardStarsToStarList(mainWindow->targetStarHead, &CurrentStarList);  // Need to add code to include target star which is not in list...
    }

    sprintf(Message, "*** INFO - Star list define with %d stars...\n", numStars);
    mainWindow->StatusPrint(Message);

    StarListDefinedFromStandard = true;

}


void DefineListDialog::on_FromStandardsButton_clicked() {

}

