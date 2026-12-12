#include <Arduino.h>
#include "config.h"
#include "sensors.h"
#include "alarm.h"
#include "display.h"
#include "storage_log.h"
#include "access.h"
#include "controller.h"
#include "serial_cli.h"
#include "mqtt_client.h"

static SystemConfig systemConfig;

void setup() {
    Serial.begin(115200);
    storageInit(systemConfig);
    sensorsInit();
    sensorsSetLightThreshold(systemConfig.lightAlertPct);
    alarmInit();
    displayInit();
    accessInit();
    controllerInit(&systemConfig);
    mqttInit();
    serialCliInit();
}

void loop() {
    uint32_t nowMs = millis();

    sensorsUpdate(nowMs);

    AccessEvent accEvt = accessUpdate(nowMs);
    if (accEvt == ACCESS_EVT_GRANTED) {
        alarmTriggerBeep(2400, 120);
        Serial.println(F("[ACCES] Code PIN valide - Acces autorise."));
    } else if (accEvt == ACCESS_EVT_DENIED) {
        alarmTriggerBeep(600, 200);
        Serial.println(F("[ACCES] Code PIN errone."));
    } else if (accEvt == ACCESS_EVT_LOCKED) {
        alarmTriggerBeep(400, 400);
        const SensorData& s = sensorsGetData();
        storageAppendAlert("ACCES_REFUSE", s.storageTempValid ? s.storageTempC : -99.9f, nowMs / 1000UL);
        Serial.println(F("[ACCES] Clavier bloque 20s apres 3 echecs."));
    } else if (accEvt == ACCESS_EVT_ACK_ALARM) {
        controllerAcknowledgeAlarm();
        alarmTriggerBeep(1800, 80);
        Serial.println(F("[ACCES] Alarme acquittee par operateur."));
    }

    const SensorData& sensors = sensorsGetData();
    bool accessGranted = accessIsGranted(nowMs);

    controllerUpdate(sensors, accessGranted, nowMs);

    SystemState state = controllerGetState();
    AlarmCause cause = controllerGetAlarmCause();
    bool coolingActive = controllerIsCoolingActive();
    bool buzzerSilenced = controllerIsBuzzerSilenced();

    alarmUpdate(state, cause, coolingActive, buzzerSilenced, nowMs);

    displayUpdate(
        sensors,
        state,
        cause,
        coolingActive,
        controllerGetDoorElapsedSec(nowMs),
        accessGranted,
        accessGetPinMask(),
        nowMs
    );

    serialCliUpdate(systemConfig, nowMs);
    mqttUpdate(sensors, state, cause, coolingActive, nowMs);
}
