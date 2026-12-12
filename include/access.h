#ifndef ACCESS_H
#define ACCESS_H

#include <Arduino.h>

enum AccessEvent {
    ACCESS_EVT_NONE = 0,
    ACCESS_EVT_GRANTED,
    ACCESS_EVT_DENIED,
    ACCESS_EVT_LOCKED,
    ACCESS_EVT_ACK_ALARM
};

void accessInit();
AccessEvent accessUpdate(uint32_t nowMs);
bool accessIsGranted(uint32_t nowMs);
bool accessIsLocked(uint32_t nowMs);
const char* accessGetPinMask();
void accessRevoke();

#endif
