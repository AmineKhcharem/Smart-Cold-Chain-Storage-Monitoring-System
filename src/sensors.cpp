#include "sensors.h"
#include "config.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

static OneWire oneWire(PIN_DS18B20);
static DallasTemperature ds18b20(&oneWire);
static DHT dht(PIN_DHT22, DHT22);

static SensorData sensorData;
static int lightAlertThreshold = DEFAULT_LIGHT_ALERT_PCT;
static uint32_t lastDsReadMs = 0;
static uint32_t lastDhtReadMs = 0;
static uint32_t lastFastReadMs = 0;
static uint32_t lightHighSinceMs = 0;
static bool lightTimerActive = false;
static bool dsConversionRequested = false;

void sensorsInit() {
    pinMode(PIN_DOOR_SWITCH, INPUT_PULLUP);
    pinMode(PIN_LDR_AO, INPUT);
    analogReadResolution(12);

    ds18b20.begin();
    ds18b20.setWaitForConversion(false);
    ds18b20.requestTemperatures();
    dsConversionRequested = true;
    lastDsReadMs = millis();

    dht.begin();

    sensorData.storageTempC = 0.0f;
    sensorData.ambientTempC = 0.0f;
    sensorData.ambientHumidity = 0.0f;
    sensorData.lightRaw = 0;
    sensorData.lightPercent = 0;
    sensorData.doorOpen = false;
    sensorData.storageTempValid = false;
    sensorData.ambientValid = false;
    sensorData.lightAnomaly = false;
    sensorData.dsErrorCount = 0;
    sensorData.dhtErrorCount = 0;
    sensorData.sensorFault = false;
}

void sensorsSetLightThreshold(int thresholdPct) {
    lightAlertThreshold = constrain(thresholdPct, 10, 95);
}

void sensorsUpdate(uint32_t nowMs) {
    if (nowMs - lastFastReadMs >= PERIOD_DOOR_LIGHT_MS) {
        lastFastReadMs = nowMs;

        sensorData.doorOpen = (digitalRead(PIN_DOOR_SWITCH) == HIGH);

        int raw = analogRead(PIN_LDR_AO);
        sensorData.lightRaw = raw;
        sensorData.lightPercent = map(constrain(raw, 0, 4095), 4095, 0, 0, 100);

        if (!sensorData.doorOpen && sensorData.lightPercent >= lightAlertThreshold) {
            if (!lightTimerActive) {
                lightTimerActive = true;
                lightHighSinceMs = nowMs;
            } else if (nowMs - lightHighSinceMs >= LIGHT_ANOMALY_DELAY_MS) {
                sensorData.lightAnomaly = true;
            }
        } else {
            lightTimerActive = false;
            sensorData.lightAnomaly = false;
        }
    }

    if (dsConversionRequested && (nowMs - lastDsReadMs >= PERIOD_DS18B20_MS)) {
        lastDsReadMs = nowMs;
        float t = ds18b20.getTempCByIndex(0);
        ds18b20.requestTemperatures();

        bool badRead = (t == DEVICE_DISCONNECTED_C) ||
                       (t < TEMP_MIN_VALID) ||
                       (t > TEMP_MAX_VALID) ||
                       (fabsf(t - DS18B20_RESET_VAL) < 0.01f);

        if (badRead) {
            if (sensorData.dsErrorCount < 255) {
                sensorData.dsErrorCount++;
            }
            if (sensorData.dsErrorCount >= SENSOR_FAULT_CONSECUTIVE) {
                sensorData.storageTempValid = false;
            }
        } else {
            sensorData.dsErrorCount = 0;
            sensorData.storageTempC = t;
            sensorData.storageTempValid = true;
        }
    }

    if (nowMs - lastDhtReadMs >= PERIOD_DHT22_MS) {
        lastDhtReadMs = nowMs;
        float hum = dht.readHumidity();
        float amb = dht.readTemperature();

        bool badDht = isnan(hum) || isnan(amb) ||
                      (hum < 0.0f || hum > 100.0f) ||
                      (amb < -40.0f || amb > 80.0f);

        if (badDht) {
            if (sensorData.dhtErrorCount < 255) {
                sensorData.dhtErrorCount++;
            }
            if (sensorData.dhtErrorCount >= SENSOR_FAULT_CONSECUTIVE) {
                sensorData.ambientValid = false;
            }
        } else {
            sensorData.dhtErrorCount = 0;
            sensorData.ambientHumidity = hum;
            sensorData.ambientTempC = amb;
            sensorData.ambientValid = true;
        }
    }

    sensorData.sensorFault = (sensorData.dsErrorCount >= SENSOR_FAULT_CONSECUTIVE) ||
                             (sensorData.dhtErrorCount >= SENSOR_FAULT_CONSECUTIVE);
}

const SensorData& sensorsGetData() {
    return sensorData;
}
