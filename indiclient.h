#ifndef INDICLIENT_H
#define INDICLIENT_H

#include </usr/include/libindi/baseclient.h>

#include "types.h"

class IndiClient : public INDI::BaseClient {
    public:
        IndiClient();
        virtual ~IndiClient() {}

        // Mount methods

        bool getMountPosition(const char *mountName, double *RA, double *DEC, bool *OTAWest);
        bool isMountConnected(const char *mountName);
        bool linkToMount(const char *mountName);
        bool unlinkFromMount(const char *mountName);
        bool initMount(const char *mountName);
        bool parkMount(const char *mountName);
        bool slewMountToCoords(const char *mountName, double RA, double DEC, bool J2000);
        bool jogMount(const char *mountName, int dir, int jogRateNum, bool On);
        bool bumpMountArcmin(const char *mountName, double delRA, double delDEC);
        bool isMountParked(const char *mountName);

        // Dome methods

        bool isDomeConnected(const char *domeName);
        bool isDomeSlaved(const char *domeName);
        bool isDomeHome(const char *domeName);
        bool getDomeStatus(const char *domeName, OBSERVATORY *observatory);
        bool sendDomeHome(const char *domeName);
        bool openDomeShutter(const char *domeName);
        bool closeDomeShutter(const char *domeName);
        bool MoveDomeAbsolute(const char *domeName, int azimuth);
        bool SlaveDomeToScope(const char *domeName, bool slave);
        bool DisconnectFromDome(const char *domeName);
        bool ConnectToDome(const char *domeName);
        bool StopDome(const char *domeName);
        bool ParkUnParkDome(const char *domeName, bool Park);

        // Focuser methods

        bool isFocuserConnected(const char *focuserName);
        bool getFocuserPosition(const char *focuserName, int *position);
        bool getFocuserTemperature(const char *focuserName, double *temp);
        bool moveFocuserRelative(const char *focuserName, int steps);
        bool moveFocuserAbsolute(const char *focuserName, int position);
        bool isFocuserMoving(const char *focuserName);
        bool syncFocuser(const char *focuserName, int position);
        bool ConnectToFocuser(const char *focuserName);
        bool DisconnectFromFocuser(const char *focuserName);

    private:

        INDI_FOCUSER focuser;

    protected:

        virtual void newDevice(INDI::BaseDevice dp);
//        virtual void removeDevice(INDI::BaseDevice *dp) {INDI_UNUSED(dp;)}
        virtual void newProperty(INDI::Property property);
//        virtual void removeProperty(INDI::Property *property) {INDI_UNUSED(property);}
        virtual void newBLOB(IBLOB *bp) {INDI_UNUSED(bp);}
        virtual void newSwitch(ISwitchVectorProperty *svp);
        virtual void newNumber(INumberVectorProperty *nvp);
        virtual void newMessage(INDI::BaseDevice dp, int messageID);
//        virtual void newText(ITextVectorProperty *tvp) {INDI_UNUSED(tvp);}
//        virtual void newLight(ILightVectorProperty *lvp) {INDI_UNUSED(lvp);}
        virtual void serverConnected() {}
//        virtual void serverDisconnected(int exit_code) {INDI_UNUSED(exit_code);}
    private:
//        INDI::BaseDevice *sxCCDDevice;
//        INDI::BaseDevice *filterDevice;
        INDI::BaseDevice *domeDevice;
        INDI::BaseDevice *focuserDevice;
        INDI::BaseDevice *mountDevice;
//        bool sxCCDConnected;
        bool domeConnected;
        bool mountConnected;
//        bool filterConnected;
        bool focuserConnected;
};

#endif // INDICLIENT_H
