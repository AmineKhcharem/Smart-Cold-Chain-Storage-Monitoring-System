#include "controller.h"
#include "config.h"

static SystemConfig* sysCfg = nullptr;
static SystemState currentState = STATE_NORMAL;
static AlarmCause currentCause = ALARM_NONE;
static AlarmCause lastLoggedCause = ALARM_NONE;
static bool coolingActive = false;
static bool buzzerSilenced = false;
static bool doorWasOpen = false;
static uint32_t doorOpenedMs = 0;

void controllerInit(SystemConfig* cfg) {
    sysCfg = cfg;
    currentState = STATE_NORMAL;
    currentCause = ALARM_NONE;
    lastLoggedCause = ALARM_NONE;
    coolingActive = false;
    buzzerSilenced = false;
    doorWasOpen = false;
    doorOpenedMs = 0;
}

void controllerAcknowledgeAlarm() {
    if (currentState == STATE_ALARM || currentState == STATE_SENSOR_FAULT) {
        buzzerSilenced = true;
    }
}

void controllerUpdate(const SensorData& sensors, bool accessGranted, uint32_t nowMs) {
    (void)accessGranted;

    if (sensors.doorOpen) {
        if (!doorWasOpen) {
            doorWasOpen = true;
            doorOpenedMs = nowMs;
        }
    } else {
        doorWasOpen = false;
        doorOpenedMs = 0;
    }

    if (sensors.storageTempValid) {
        if (!coolingActive && sensors.storageTempC >= sysCfg->tempCoolOn) {
            coolingActive = true;
        } else if (coolingActive && sensors.storageTempC <= sysCfg->tempCoolOff) {
            coolingActive = false;
        }
    } else {
        coolingActive = false;
    }

    uint32_t doorElapsedMs = sensors.doorOpen ? (nowMs - doorOpenedMs) : 0UL;
    uint32_t doorLimitMs = sysCfg->doorMaxSec * 1000UL;

    SystemState nextState = STATE_NORMAL;
    AlarmCause nextCause = ALARM_NONE;

    if (sensors.sensorFault) {
        nextState = STATE_SENSOR_FAULT;
        nextCause = ALARM_SENSOR_FAILURE;
    } else if (sensors.storageTempValid && sensors.storageTempC > sysCfg->tempAlarmMax) {
        nextState = STATE_ALARM;
        nextCause = ALARM_TEMP_HIGH;
    } else if (sensors.doorOpen && doorElapsedMs >= doorLimitMs) {
        nextState = STATE_ALARM;
        nextCause = ALARM_DOOR_TIMEOUT;
    } else if (sensors.lightAnomaly) {
        nextState = STATE_ALARM;
        nextCause = ALARM_LIGHT_INTRUSION;
    } else if (sensors.doorOpen) {
        nextState = STATE_DOOR_OPEN;
        nextCause = ALARM_NONE;
    } else if (coolingActive) {
        nextState = STATE_COOLING;
        nextCause = ALARM_NONE;
    } else {
        nextState = STATE_NORMAL;
        nextCause = ALARM_NONE;
    }

    if (nextState != STATE_ALARM && nextState != STATE_SENSOR_FAULT) {
        buzzerSilenced = false;
        lastLoggedCause = ALARM_NONE;
    } else if (nextCause != lastLoggedCause) {
        lastLoggedCause = nextCause;
        float loggedTemp = sensors.storageTempValid ? sensors.storageTempC : -99.9f;
        storageAppendAlert(controllerCauseToString(nextCause), loggedTemp, nowMs / 1000UL);
    }

    currentState = nextState;
    currentCause = nextCause;
}

SystemState controllerGetState() {
    return currentState;
}

AlarmCause controllerGetAlarmCause() {
    return currentCause;
}

bool controllerIsCoolingActive() {
    return coolingActive;
}

bool controllerIsBuzzerSilenced() {
    return buzzerSilenced;
}

uint32_t controllerGetDoorElapsedSec(uint32_t nowMs) {
    if (!doorWasOpen) {
        return 0;
    }
    return (nowMs - doorOpenedMs) / 1000UL;
}

const char* controllerStateToString(SystemState state) {
    switch (state) {
        case STATE_NORMAL:
            return "NORMAL";
        case STATE_COOLING:
            return "REFROID.";
        case STATE_DOOR_OPEN:
            return "PORTE OUV.";
        case STATE_ALARM:
            return "ALARME";
        case STATE_SENSOR_FAULT:
            return "DEF.CAPTEUR";
        default:
            return "INCONNU";
    }
}

const char* controllerCauseToString(AlarmCause cause) {
    switch (cause) {
        case ALARM_NONE:
            return "AUCUNE";
        case ALARM_TEMP_HIGH:
            return "TEMP HAUTE";
        case ALARM_DOOR_TIMEOUT:
            return "PORTE >MAX";
        case ALARM_SENSOR_FAILURE:
            return "CAPTEUR HS";
        case ALARM_LIGHT_INTRUSION:
            return "LUMIERE ON";
        default:
            return "INCONNUE";
    }
}
