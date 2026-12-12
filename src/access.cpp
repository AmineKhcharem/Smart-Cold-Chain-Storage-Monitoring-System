#include "access.h"
#include "config.h"

static const uint8_t rowPins[4] = {KEYPAD_ROW_1, KEYPAD_ROW_2, KEYPAD_ROW_3, KEYPAD_ROW_4};
static const uint8_t colPins[4] = {KEYPAD_COL_1, KEYPAD_COL_2, KEYPAD_COL_3, KEYPAD_COL_4};
static const char keyMap[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

static char pinBuffer[PIN_CODE_LEN + 1] = "";
static char pinMask[PIN_CODE_LEN + 1] = "";
static uint8_t pinLen = 0;
static uint8_t failedAttempts = 0;
static uint32_t grantedUntilMs = 0;
static uint32_t lockedUntilMs = 0;
static uint32_t lastScanMs = 0;
static char lastRawKey = '\0';
static uint32_t keyStableSinceMs = 0;
static bool keyReported = false;

static char scanMatrix() {
    for (uint8_t c = 0; c < 4; c++) {
        digitalWrite(colPins[c], LOW);
        delayMicroseconds(5);
        for (uint8_t r = 0; r < 4; r++) {
            if (digitalRead(rowPins[r]) == LOW) {
                digitalWrite(colPins[c], HIGH);
                return keyMap[r][c];
            }
        }
        digitalWrite(colPins[c], HIGH);
    }
    return '\0';
}

static void clearPinInput() {
    pinLen = 0;
    pinBuffer[0] = '\0';
    pinMask[0] = '\0';
}

void accessInit() {
    for (uint8_t r = 0; r < 4; r++) {
        pinMode(rowPins[r], INPUT);
    }
    for (uint8_t c = 0; c < 4; c++) {
        pinMode(colPins[c], OUTPUT);
        digitalWrite(colPins[c], HIGH);
    }
    clearPinInput();
}

bool accessIsGranted(uint32_t nowMs) {
    return (grantedUntilMs != 0) && ((int32_t)(grantedUntilMs - nowMs) > 0);
}

bool accessIsLocked(uint32_t nowMs) {
    return (lockedUntilMs != 0) && ((int32_t)(lockedUntilMs - nowMs) > 0);
}

const char* accessGetPinMask() {
    return pinMask;
}

void accessRevoke() {
    grantedUntilMs = 0;
}

AccessEvent accessUpdate(uint32_t nowMs) {
    if (nowMs - lastScanMs < 20UL) {
        return ACCESS_EVT_NONE;
    }
    lastScanMs = nowMs;

    char raw = scanMatrix();
    if (raw != lastRawKey) {
        lastRawKey = raw;
        keyStableSinceMs = nowMs;
        keyReported = false;
        return ACCESS_EVT_NONE;
    }

    if (raw == '\0' || keyReported || (nowMs - keyStableSinceMs < 35UL)) {
        return ACCESS_EVT_NONE;
    }

    keyReported = true;

    if (raw == 'D' && accessIsGranted(nowMs)) {
        return ACCESS_EVT_ACK_ALARM;
    }

    if (accessIsLocked(nowMs)) {
        return ACCESS_EVT_LOCKED;
    }

    if (raw >= '0' && raw <= '9') {
        if (pinLen < PIN_CODE_LEN) {
            pinBuffer[pinLen] = raw;
            pinMask[pinLen] = '*';
            pinLen++;
            pinBuffer[pinLen] = '\0';
            pinMask[pinLen] = '\0';
        }
        return ACCESS_EVT_NONE;
    }

    if (raw == '*') {
        clearPinInput();
        return ACCESS_EVT_NONE;
    }

    if (raw == '#') {
        if (pinLen == PIN_CODE_LEN && strcmp(pinBuffer, OPERATOR_PIN) == 0) {
            clearPinInput();
            failedAttempts = 0;
            grantedUntilMs = nowMs + (DEFAULT_ACCESS_GRACE_SEC * 1000UL);
            return ACCESS_EVT_GRANTED;
        }
        clearPinInput();
        failedAttempts++;
        if (failedAttempts >= MAX_PIN_ATTEMPTS) {
            failedAttempts = 0;
            lockedUntilMs = nowMs + PIN_LOCKOUT_MS;
            return ACCESS_EVT_LOCKED;
        }
        return ACCESS_EVT_DENIED;
    }

    return ACCESS_EVT_NONE;
}
