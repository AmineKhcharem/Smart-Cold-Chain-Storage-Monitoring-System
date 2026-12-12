#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include "sensors.h"
#include "alarm.h"

void displayInit();
void displayUpdate(const SensorData& sensors, SystemState state, AlarmCause cause, bool coolingActive, uint32_t doorElapsedSec, bool accessGranted, const char* pinMask, uint32_t nowMs);

#endif
