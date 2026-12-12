#ifndef ALARM_H
#define ALARM_H

#include <Arduino.h>

enum SystemState {
    STATE_NORMAL = 0,
    STATE_COOLING,
    STATE_DOOR_OPEN,
    STATE_ALARM,
    STATE_SENSOR_FAULT
};

enum AlarmCause {
    ALARM_NONE = 0,
    ALARM_TEMP_HIGH,
    ALARM_DOOR_TIMEOUT,
    ALARM_SENSOR_FAILURE,
    ALARM_LIGHT_INTRUSION
};

void alarmInit();
void alarmUpdate(SystemState state, AlarmCause cause, bool coolingActive, bool buzzerSilenced, uint32_t nowMs);
void alarmTriggerBeep(uint16_t freqHz, uint16_t durationMs);

#endif
