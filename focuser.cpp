#include "focuser.h"

Focuser::Focuser(QObject *parent)
    : QObject{parent}
{

}

bool Focuser::Connect() {

    return false;
}


bool Focuser::Disconnect() {

    return false;
}


bool Focuser::GetTemperature(double *temperature) {

    *temperature = 0.0;
    return false;
}


bool Focuser::GetPosition(int *position) {

    *position = 0;
    return false;
}


bool Focuser::isMoving() {

    return false;
}


bool Focuser::MoveRel(int numSteps) {

    if (numSteps == 0)
        return false;
    return false;
}


bool Focuser::MoveAbs(int position) {

    if (position == 0) return false;
    return false;
}


bool Focuser::Sync(int newPosition) {

    if (newPosition == 0) return false;
    return false;
}


bool Focuser::Stop() {

    return false;
}


bool Focuser::Grab(bool wait) {

    if (wait) return false;
    return false;
}


bool Focuser::Release() {

    return false;
}


bool Focuser::isConnected() {

    return false;
}
