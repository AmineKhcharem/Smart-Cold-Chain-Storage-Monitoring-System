#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>

struct SensorData {
    float storageTempC;
    float ambientTempC;
    float ambientHumidity;
    int lightRaw;
    int lightPercent;
    bool doorOpen;
    bool storageTempValid;
    bool ambientValid;
    bool lightAnomaly;
    uint8_t dsErrorCount;
    uint8_t dhtErrorCount;
    bool sensorFault;
};

void sensorsInit();
void sensorsUpdate(uint32_t nowMs);
const SensorData& sensorsGetData();
void sensorsSetLightThreshold(int thresholdPct);

#endif
