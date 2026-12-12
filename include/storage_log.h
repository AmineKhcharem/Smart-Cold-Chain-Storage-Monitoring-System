#ifndef STORAGE_LOG_H
#define STORAGE_LOG_H

#include <Arduino.h>

struct SystemConfig {
    float tempAlarmMax;
    float tempCoolOn;
    float tempCoolOff;
    uint32_t doorMaxSec;
    int lightAlertPct;
};

struct AlertLogEntry {
    uint32_t timestampSec;
    char code[20];
    float tempC;
};

void storageInit(SystemConfig& cfg);
void storageSaveConfig(const SystemConfig& cfg);
void storageResetConfig(SystemConfig& cfg);
void storageAppendAlert(const char* code, float tempC, uint32_t uptimeSec);
void storageClearAlerts();
uint8_t storageGetAlertCount();
bool storageGetAlert(uint8_t index, AlertLogEntry& entry);

#endif
