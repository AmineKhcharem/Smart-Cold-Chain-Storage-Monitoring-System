#include "storage_log.h"
#include "config.h"
#include <Preferences.h>

static Preferences prefsCfg;
static Preferences prefsLog;
static const uint16_t CFG_MAGIC = 0x5343;

static void applyDefaults(SystemConfig& cfg) {
    cfg.tempAlarmMax = DEFAULT_TEMP_ALARM_MAX;
    cfg.tempCoolOn = DEFAULT_TEMP_COOL_ON;
    cfg.tempCoolOff = DEFAULT_TEMP_COOL_OFF;
    cfg.doorMaxSec = DEFAULT_DOOR_MAX_SEC;
    cfg.lightAlertPct = DEFAULT_LIGHT_ALERT_PCT;
}

void storageInit(SystemConfig& cfg) {
    prefsCfg.begin("sccs_cfg", false);
    uint16_t magic = prefsCfg.getUShort("magic", 0);
    if (magic != CFG_MAGIC) {
        applyDefaults(cfg);
        storageSaveConfig(cfg);
    } else {
        cfg.tempAlarmMax = prefsCfg.getFloat("tMax", DEFAULT_TEMP_ALARM_MAX);
        cfg.tempCoolOn = prefsCfg.getFloat("tOn", DEFAULT_TEMP_COOL_ON);
        cfg.tempCoolOff = prefsCfg.getFloat("tOff", DEFAULT_TEMP_COOL_OFF);
        cfg.doorMaxSec = prefsCfg.getULong("dMax", DEFAULT_DOOR_MAX_SEC);
        cfg.lightAlertPct = prefsCfg.getInt("lPct", DEFAULT_LIGHT_ALERT_PCT);
    }
    prefsCfg.end();

    prefsLog.begin("sccs_log", false);
    if (!prefsLog.isKey("count")) {
        prefsLog.putUChar("count", 0);
        prefsLog.putUChar("head", 0);
    }
    prefsLog.end();
}

void storageSaveConfig(const SystemConfig& cfg) {
    prefsCfg.begin("sccs_cfg", false);
    prefsCfg.putUShort("magic", CFG_MAGIC);
    prefsCfg.putFloat("tMax", cfg.tempAlarmMax);
    prefsCfg.putFloat("tOn", cfg.tempCoolOn);
    prefsCfg.putFloat("tOff", cfg.tempCoolOff);
    prefsCfg.putULong("dMax", cfg.doorMaxSec);
    prefsCfg.putInt("lPct", cfg.lightAlertPct);
    prefsCfg.end();
}

void storageResetConfig(SystemConfig& cfg) {
    applyDefaults(cfg);
    storageSaveConfig(cfg);
}

void storageAppendAlert(const char* code, float tempC, uint32_t uptimeSec) {
    prefsLog.begin("sccs_log", false);
    uint8_t count = prefsLog.getUChar("count", 0);
    uint8_t head = prefsLog.getUChar("head", 0);

    AlertLogEntry entry;
    entry.timestampSec = uptimeSec;
    entry.tempC = tempC;
    strncpy(entry.code, code, sizeof(entry.code) - 1);
    entry.code[sizeof(entry.code) - 1] = '\0';

    char key[6];
    snprintf(key, sizeof(key), "e%u", head);
    prefsLog.putBytes(key, &entry, sizeof(AlertLogEntry));

    head = (head + 1) % LOG_CAPACITY;
    if (count < LOG_CAPACITY) {
        count++;
    }
    prefsLog.putUChar("head", head);
    prefsLog.putUChar("count", count);
    prefsLog.end();
}

void storageClearAlerts() {
    prefsLog.begin("sccs_log", false);
    prefsLog.clear();
    prefsLog.putUChar("count", 0);
    prefsLog.putUChar("head", 0);
    prefsLog.end();
}

uint8_t storageGetAlertCount() {
    prefsLog.begin("sccs_log", true);
    uint8_t count = prefsLog.getUChar("count", 0);
    prefsLog.end();
    return count;
}

bool storageGetAlert(uint8_t index, AlertLogEntry& entry) {
    prefsLog.begin("sccs_log", true);
    uint8_t count = prefsLog.getUChar("count", 0);
    uint8_t head = prefsLog.getUChar("head", 0);
    if (index >= count) {
        prefsLog.end();
        return false;
    }

    uint8_t start = (count == LOG_CAPACITY) ? head : 0;
    uint8_t slot = (start + index) % LOG_CAPACITY;
    char key[6];
    snprintf(key, sizeof(key), "e%u", slot);

    size_t readLen = prefsLog.getBytes(key, &entry, sizeof(AlertLogEntry));
    prefsLog.end();
    return readLen == sizeof(AlertLogEntry);
}
