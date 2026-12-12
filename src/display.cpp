#include "display.h"
#include "config.h"
#include "controller.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);
static uint32_t lastUpdateMs = 0;
static uint32_t lastPageSwitchMs = 0;
static uint8_t currentPage = 0;
static char prevLine0[17] = "";
static char prevLine1[17] = "";

static void writePaddedLine(uint8_t row, const char* text, char* cache) {
    char buf[17];
    size_t len = strlen(text);
    for (uint8_t i = 0; i < 16; i++) {
        buf[i] = (i < len) ? text[i] : ' ';
    }
    buf[16] = '\0';

    if (strcmp(buf, cache) != 0) {
        strcpy(cache, buf);
        lcd.setCursor(0, row);
        lcd.print(buf);
    }
}

void displayInit() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    lcd.init();
    lcd.backlight();
    lcd.clear();
    writePaddedLine(0, "S.C.C.S. ESP32", prevLine0);
    writePaddedLine(1, "Initialisation..", prevLine1);
}

void displayUpdate(const SensorData& sensors, SystemState state, AlarmCause cause, bool coolingActive, uint32_t doorElapsedSec, bool accessGranted, const char* pinMask, uint32_t nowMs) {
    if (nowMs - lastPageSwitchMs >= PERIOD_DISPLAY_PAGE_MS) {
        lastPageSwitchMs = nowMs;
        currentPage = (currentPage + 1) % 2;
    }

    if (nowMs - lastUpdateMs < PERIOD_DISPLAY_MS) {
        return;
    }
    lastUpdateMs = nowMs;

    char line0[17];
    char line1[17];

    bool forceStatusPage = (state == STATE_ALARM) || (state == STATE_SENSOR_FAULT) || (pinMask[0] != '\0');

    if (currentPage == 0 || forceStatusPage) {
        char tempStr[8];
        if (sensors.storageTempValid) {
            snprintf(tempStr, sizeof(tempStr), "%5.1fC", sensors.storageTempC);
        } else {
            snprintf(tempStr, sizeof(tempStr), "  ERR ");
        }

        if (sensors.doorOpen) {
            snprintf(line0, sizeof(line0), "T:%s OUV:%2lus", tempStr, (unsigned long)doorElapsedSec);
        } else {
            snprintf(line0, sizeof(line0), "T:%s P:FERME ", tempStr);
        }

        if (pinMask[0] != '\0') {
            snprintf(line1, sizeof(line1), "PIN: %-4s       ", pinMask);
        } else if (state == STATE_ALARM) {
            snprintf(line1, sizeof(line1), "ALR:%-12s", controllerCauseToString(cause));
        } else if (state == STATE_SENSOR_FAULT) {
            snprintf(line1, sizeof(line1), "DEF:%-12s", controllerCauseToString(cause));
        } else if (accessGranted) {
            snprintf(line1, sizeof(line1), "ACCES OK %-7s", controllerStateToString(state));
        } else {
            snprintf(line1, sizeof(line1), "ETAT:%-11s", controllerStateToString(state));
        }
    } else {
        if (sensors.ambientValid) {
            snprintf(line0, sizeof(line0), "Amb:%4.1fC H:%2.0f%%", sensors.ambientTempC, sensors.ambientHumidity);
        } else {
            snprintf(line0, sizeof(line0), "Amb: ERR  H:ERR ");
        }
        snprintf(line1, sizeof(line1), "Lum:%3d%% Froid:%c", sensors.lightPercent, coolingActive ? '1' : '0');
    }

    writePaddedLine(0, line0, prevLine0);
    writePaddedLine(1, line1, prevLine1);
}
