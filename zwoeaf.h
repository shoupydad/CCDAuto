#ifndef ZWOEAF_H
#define ZWOEAF_H
#include <QSemaphore>
#include "EAF_focuser.h"

class ZwoEAF
{
public:

    ZwoEAF();
    bool Connect();
    bool Disconnect();
    bool GetTemperature(double *temperature);
    bool GetPosition(int *position);
    bool isMoving();
    bool MoveRel(int numSteps);
    bool MoveAbs(int position);
    bool ResetCurPosValue(int newPosValue);
    bool Stop();
    bool Grab(bool wait);
    bool Release();
    bool isConnected();

private:

    EAF_INFO EAFInfo;
    double curTemp;
    int curPosition;
    int backlash;
    QSemaphore *accessSemaphore;
    bool Connected;
};

#endif // ZWOEAF_H
