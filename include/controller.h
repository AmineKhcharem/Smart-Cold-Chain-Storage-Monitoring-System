#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <Arduino.h>
#include "alarm.h"
#include "sensors.h"
#include "storage_log.h"

void controllerInit(SystemConfig* cfg);
void controllerUpdate(const SensorData& sensors, bool accessGranted, uint32_t nowMs);
SystemState controllerGetState();
AlarmCause controllerGetAlarmCause();
bool controllerIsCoolingActive();
bool controllerIsBuzzerSilenced();
uint32_t controllerGetDoorElapsedSec(uint32_t nowMs);
void controllerAcknowledgeAlarm();
const char* controllerStateToString(SystemState state);
const char* controllerCauseToString(AlarmCause cause);

#endif
