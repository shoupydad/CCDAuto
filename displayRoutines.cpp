
#include <sys/stat.h>
#include <time.h>
#include "mainwindow.h"
#include "externs.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

void updateStatusInfo(void) {

	char Message[80], buffer[80], *cptr;
	int success;
    double ccd_temp, setpointTemp, percentTE;
//	static bool UpdateBusy=false;
	struct tm LocalTime, UTTime;
    time_t CurrentSeconds;
	double JDate, lst;
    int lsthrs, lstmin, lstsec;
	
	/* Don't update if exposure, download or getting ccd status in progress */
	
	if (DontUpdate) return;
	
	if (ccd->Linked) {
		
		/* Show current status of ccd */
		
        mainWindow->SetCCDStatusText("Linked");
		
		/* Get temperature status of ccd */
		
		switch (ccd->make) {
		   case SBIG_MAKE:
                success = true;
                setpointTemp = 0.0;
                percentTE = 0.0;
                ccd_temp = 0.0;
//			   success = pCam_QueryTemperatureStatus(&enabled, &ccd_temp, &air_temp, &setpointTemp, &percentTE);
			   if (success) {
                   sprintf(Message, "%4.1f C (%4.1f)", ccd_temp, setpointTemp);
                   mainWindow->SetCCDTempText(Message);
                   sprintf(Message, "%5.1f %%", percentTE*100.0);
                   mainWindow->SetCCDCoolerPowerText(Message);
			   } else {
                   mainWindow->StatusPrint("*** WARNING - Can't get ccd temperature status...\n");
                   mainWindow->SetCCDCoolerPowerText("Unknown");
			   }
			   break;
		   case SXPRESS_MAKE:
               mainWindow->SetCCDCoolerPowerText("Cooling...");
			   break;
		}
	
	} else {   /* Not Linked */
		
        mainWindow->SetCCDStatusText("Unlinked");
	}
	
	if (ccd->filterPosition <= 0) {
        mainWindow->SetCCDFilterLabel("Unknown");
	} else {
        sprintf(Message, "%c", filterSet[ccd->filterPosition-1]);
        mainWindow->SetCCDFilterLabel(Message);
	}
	
	// Update time displays
	
		// UT

    time(&CurrentSeconds);
    UTTime = *gmtime(&CurrentSeconds);
	strftime(buffer, sizeof(buffer), "%X", &UTTime);
    mainWindow->SetUTLabel(buffer);
	
		// Local

    LocalTime = *localtime(&CurrentSeconds);
	strftime(buffer, sizeof(buffer), "%X", &LocalTime);
    mainWindow->SetLocalLabel(buffer);

	   // Julian Date
			
	JulianDay(UTTime.tm_year+1900, UTTime.tm_mon, 
			  UTTime.tm_mday, UTTime.tm_hour,
			  UTTime.tm_min, UTTime.tm_sec, 0,&JDate);
    sprintf(buffer, "%lf13.5", JDate-2400000.5);
    mainWindow->SetMJDLabel(buffer);

	   // Local Sidereal Time

	lmst(JDate,&lst);
    lsthrs = int(floor(lst));
    lstmin = int(floor((lst-lsthrs)*60.0));
    lstsec = int(floor((lst-lsthrs-lstmin/60.0)*3600.0));
    sprintf(buffer, "%02i:%02i:%02i", lsthrs, lstmin, lstsec);
    mainWindow->SetLSTLabel(buffer);
	
	/* If Image active, show its status */
	
	if (ccd->Image.light_frame.active) {
        sprintf(Message, "%6.2f", ccd->Image.light_frame.exposure);
        mainWindow->SetCurrentImageExposeLabel(Message);
		if (ccd->Image.light_frame.whichCCD == 0) {
            mainWindow->SetCurrentImageWhichCCDLabel("Imaging");
		} else {
            mainWindow->SetCurrentImageWhichCCDLabel("Tracking");
		}
		if (ccd->Image.light_frame.binning == 0) {
            mainWindow->SetCurrentImageBinningLabel("1x1");
		} else if (singleSettings.binning == 1) {
            mainWindow->SetCurrentImageBinningLabel("2x2");
		} else {
            mainWindow->SetCurrentImageBinningLabel("3x3");
		}
        sprintf(Message, "%d, %d, %d, %d", ccd->Image.light_frame.x, ccd->Image.light_frame.y,
			ccd->Image.light_frame.h, ccd->Image.light_frame.w);
        mainWindow->SetCurrentImageFrameSizeLabel(Message);
		if (strlen(ccd->Image.FileName) > 0) {
			cptr = strrchr(ccd->Image.FileName,'\\') + 1;
            if (cptr == nullptr) {
                mainWindow->SetCurrentImageFileNameLabel(ccd->Image.FileName);
			} else {
                mainWindow->SetCurrentImageFileNameLabel(cptr);
			}
		}
        mainWindow->SetCurrentImageObjectNameLabel(ccd->Image.ObjectName);
	} else {
        sprintf(Message, "%6.2f", singleSettings.exposureTime);
        mainWindow->SetCurrentImageExposeLabel(Message);
		if (singleSettings.whichCCD == 0) {
            mainWindow->SetCurrentImageWhichCCDLabel("Imaging");
		} else {
            mainWindow->SetCurrentImageWhichCCDLabel("Tracking");
		}
		if (singleSettings.binning == 0) {
            mainWindow->SetCurrentImageBinningLabel("1x1");
		} else if (singleSettings.binning == 1) {
            mainWindow->SetCurrentImageBinningLabel("2x2");
		} else {
            mainWindow->SetCurrentImageBinningLabel("3x3");
		}
        sprintf(Message,"%d, %d, %d, %d", singleSettings.x, singleSettings.y,
			singleSettings.h, singleSettings.w);
        mainWindow->SetCurrentImageFrameSizeLabel(Message);
        mainWindow->SetCurrentImageObjectNameLabel(singleSettings.ObjectName);
        mainWindow->SetCurrentImageDirectoryLabel(singleSettings.ImageDir);
	}
	
	if (SeriesStarted) {
		if (PauseSeries) {
            mainWindow->SetCurrentSeriesStatusLabel("Paused");
		} else {
            mainWindow->SetCurrentSeriesStatusLabel("Running");
		}
	} else {
        mainWindow->SetCurrentSeriesStatusLabel("Not Active");
	}
	
	return;
}
