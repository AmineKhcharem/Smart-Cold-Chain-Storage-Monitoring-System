#include "alarm.h"
#include "config.h"

static uint32_t lastBlinkMs = 0;
static bool blinkPhase = false;
static uint32_t lastBeepToggleMs = 0;
static bool beepOn = false;
static bool oneShotActive = false;
static uint32_t oneShotEndMs = 0;

void alarmInit() {
    pinMode(PIN_RELAY_COOLING, OUTPUT);
    pinMode(PIN_LED_NORMAL, OUTPUT);
    pinMode(PIN_LED_DOOR, OUTPUT);
    pinMode(PIN_LED_ALARM, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);

    digitalWrite(PIN_RELAY_COOLING, LOW);
    digitalWrite(PIN_LED_NORMAL, LOW);
    digitalWrite(PIN_LED_DOOR, LOW);
    digitalWrite(PIN_LED_ALARM, LOW);
    noTone(PIN_BUZZER);
}

void alarmTriggerBeep(uint16_t freqHz, uint16_t durationMs) {
    tone(PIN_BUZZER, freqHz);
    oneShotActive = true;
    oneShotEndMs = millis() + durationMs;
}

void alarmUpdate(SystemState state, AlarmCause cause, bool coolingActive, bool buzzerSilenced, uint32_t nowMs) {
    (void)cause;

    uint32_t blinkPeriod = (state == STATE_ALARM) ? 250UL : 500UL;
    if (nowMs - lastBlinkMs >= blinkPeriod) {
        lastBlinkMs = nowMs;
        blinkPhase = !blinkPhase;
    }

    digitalWrite(PIN_RELAY_COOLING, coolingActive ? HIGH : LOW);

    switch (state) {
        case STATE_NORMAL:
            digitalWrite(PIN_LED_NORMAL, HIGH);
            digitalWrite(PIN_LED_DOOR, LOW);
            digitalWrite(PIN_LED_ALARM, LOW);
            break;
        case STATE_COOLING:
            digitalWrite(PIN_LED_NORMAL, LOW);
            digitalWrite(PIN_LED_DOOR, LOW);
            digitalWrite(PIN_LED_ALARM, LOW);
            break;
        case STATE_DOOR_OPEN:
            digitalWrite(PIN_LED_NORMAL, LOW);
            digitalWrite(PIN_LED_DOOR, blinkPhase ? HIGH : LOW);
            digitalWrite(PIN_LED_ALARM, LOW);
            break;
        case STATE_ALARM:
            digitalWrite(PIN_LED_NORMAL, LOW);
            digitalWrite(PIN_LED_DOOR, LOW);
            digitalWrite(PIN_LED_ALARM, blinkPhase ? HIGH : LOW);
            break;
        case STATE_SENSOR_FAULT:
            digitalWrite(PIN_LED_NORMAL, LOW);
            digitalWrite(PIN_LED_DOOR, blinkPhase ? HIGH : LOW);
            digitalWrite(PIN_LED_ALARM, blinkPhase ? LOW : HIGH);
            break;
    }

    if (oneShotActive) {
        if ((int32_t)(nowMs - oneShotEndMs) >= 0) {
            oneShotActive = false;
            noTone(PIN_BUZZER);
        }
        return;
    }

    bool needAlarmSound = ((state == STATE_ALARM) || (state == STATE_SENSOR_FAULT)) && !buzzerSilenced;
    if (needAlarmSound) {
        uint32_t interval = beepOn ? 250UL : 350UL;
        if (nowMs - lastBeepToggleMs >= interval) {
            lastBeepToggleMs = nowMs;
            beepOn = !beepOn;
            if (beepOn) {
                tone(PIN_BUZZER, (state == STATE_SENSOR_FAULT) ? 1400 : 2100);
            } else {
                noTone(PIN_BUZZER);
            }
        }
    } else {
        if (beepOn) {
            beepOn = false;
            noTone(PIN_BUZZER);
        }
    }
}
