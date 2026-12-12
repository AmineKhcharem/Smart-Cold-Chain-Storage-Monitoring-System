#include "serial_cli.h"
#include "config.h"
#include "sensors.h"
#include "controller.h"
#include "access.h"
#include "mqtt_client.h"

static char cmdBuf[64];
static uint8_t cmdIdx = 0;
static uint32_t lastTelemetryMs = 0;
static SystemState lastPrintedState = STATE_NORMAL;

static void printHelp() {
    Serial.println(F("Commandes S.C.C.S. :"));
    Serial.println(F("  STATUS             - Mesures, etat et seuils"));
    Serial.println(F("  SET TMAX <val>     - Seuil alarme temp haute (C)"));
    Serial.println(F("  SET TCOOL_ON <val> - Seuil demarrage froid (C)"));
    Serial.println(F("  SET TCOOL_OFF <v>  - Seuil arret froid (C)"));
    Serial.println(F("  SET DOOR_MAX <s>   - Delai max porte ouverte (s)"));
    Serial.println(F("  SET LIGHT <pct>    - Seuil alerte lumiere (%)"));
    Serial.println(F("  LOG                - Journal des alertes (NVS)"));
    Serial.println(F("  CLEARLOG           - Effacer le journal (NVS)"));
    Serial.println(F("  ACK                - Acquitter le buzzer"));
    Serial.println(F("  MQTT               - Etat Wi-Fi / MQTT"));
    Serial.println(F("  RESET              - Seuils par defaut"));
}

static void printStatus(const SystemConfig& cfg, uint32_t nowMs) {
    const SensorData& s = sensorsGetData();
    Serial.print(F("[STATUS] Etat="));
    Serial.print(controllerStateToString(controllerGetState()));
    Serial.print(F(" | Cause="));
    Serial.print(controllerCauseToString(controllerGetAlarmCause()));
    Serial.print(F(" | T_stock="));
    if (s.storageTempValid) {
        Serial.print(s.storageTempC, 2);
        Serial.print(F("C"));
    } else {
        Serial.print(F("ERR"));
    }
    Serial.print(F(" | T_amb="));
    if (s.ambientValid) {
        Serial.print(s.ambientTempC, 1);
        Serial.print(F("C H="));
        Serial.print(s.ambientHumidity, 0);
        Serial.print(F("%"));
    } else {
        Serial.print(F("ERR"));
    }
    Serial.print(F(" | Porte="));
    Serial.print(s.doorOpen ? F("OUVERTE") : F("FERMEE"));
    if (s.doorOpen) {
        Serial.print(F(" ("));
        Serial.print(controllerGetDoorElapsedSec(nowMs));
        Serial.print(F("s)"));
    }
    Serial.print(F(" | Lum="));
    Serial.print(s.lightPercent);
    Serial.print(F("% | Froid="));
    Serial.print(controllerIsCoolingActive() ? F("ON") : F("OFF"));
    Serial.print(F(" | Acces="));
    Serial.println(accessIsGranted(nowMs) ? F("AUTORISE") : F("VERROUILLE"));

    Serial.print(F("[SEUILS] TMAX="));
    Serial.print(cfg.tempAlarmMax, 1);
    Serial.print(F("C TCOOL_ON="));
    Serial.print(cfg.tempCoolOn, 1);
    Serial.print(F("C TCOOL_OFF="));
    Serial.print(cfg.tempCoolOff, 1);
    Serial.print(F("C DOOR_MAX="));
    Serial.print(cfg.doorMaxSec);
    Serial.print(F("s LIGHT="));
    Serial.print(cfg.lightAlertPct);
    Serial.println(F("%"));
}

static void printAlertLog() {
    uint8_t count = storageGetAlertCount();
    Serial.print(F("[NVS LOG] Entrees enregistrees : "));
    Serial.println(count);
    AlertLogEntry entry;
    for (uint8_t i = 0; i < count; i++) {
        if (storageGetAlert(i, entry)) {
            Serial.print(F("  #"));
            Serial.print(i + 1);
            Serial.print(F(" t="));
            Serial.print(entry.timestampSec);
            Serial.print(F("s | "));
            Serial.print(entry.code);
            Serial.print(F(" | T="));
            Serial.print(entry.tempC, 1);
            Serial.println(F("C"));
        }
    }
}

static void processCommand(char* cmd, SystemConfig& cfg, uint32_t nowMs) {
    while (*cmd == ' ') {
        cmd++;
    }
    if (*cmd == '\0') {
        return;
    }

    if (strcasecmp(cmd, "HELP") == 0) {
        printHelp();
    } else if (strcasecmp(cmd, "STATUS") == 0) {
        printStatus(cfg, nowMs);
    } else if (strcasecmp(cmd, "LOG") == 0) {
        printAlertLog();
    } else if (strcasecmp(cmd, "CLEARLOG") == 0) {
        storageClearAlerts();
        Serial.println(F("Journal NVS efface."));
    } else if (strcasecmp(cmd, "ACK") == 0) {
        controllerAcknowledgeAlarm();
        Serial.println(F("Alarme sonore acquittee."));
    } else if (strcasecmp(cmd, "MQTT") == 0) {
        Serial.print(F("[MQTT] WiFi="));
        Serial.print(mqttIsWifiConnected() ? F("OK") : F("OFF"));
        Serial.print(F(" | Broker="));
        Serial.print(mqttIsBrokerConnected() ? F("CONNECTE") : F("DECONNECTE"));
        Serial.print(F(" | Topic="));
        Serial.println(F(MQTT_TOPIC_TELEMETRY));
    } else if (strcasecmp(cmd, "RESET") == 0) {
        storageResetConfig(cfg);
        sensorsSetLightThreshold(cfg.lightAlertPct);
        Serial.println(F("Parametres reinitialises par defaut."));
    } else if (strncasecmp(cmd, "SET ", 4) == 0) {
        char param[16] = "";
        float val = 0.0f;
        if (sscanf(cmd + 4, "%15s %f", param, &val) == 2) {
            if (strcasecmp(param, "TMAX") == 0) {
                if (val > cfg.tempCoolOn && val <= 40.0f) {
                    cfg.tempAlarmMax = val;
                    storageSaveConfig(cfg);
                    Serial.println(F("TMAX mis a jour."));
                } else {
                    Serial.println(F("Erreur: TMAX doit etre > TCOOL_ON et <= 40."));
                }
            } else if (strcasecmp(param, "TCOOL_ON") == 0) {
                if (val > cfg.tempCoolOff && val < cfg.tempAlarmMax) {
                    cfg.tempCoolOn = val;
                    storageSaveConfig(cfg);
                    Serial.println(F("TCOOL_ON mis a jour."));
                } else {
                    Serial.println(F("Erreur: TCOOL_OFF < TCOOL_ON < TMAX."));
                }
            } else if (strcasecmp(param, "TCOOL_OFF") == 0) {
                if (val >= -30.0f && val < cfg.tempCoolOn) {
                    cfg.tempCoolOff = val;
                    storageSaveConfig(cfg);
                    Serial.println(F("TCOOL_OFF mis a jour."));
                } else {
                    Serial.println(F("Erreur: -30 <= TCOOL_OFF < TCOOL_ON."));
                }
            } else if (strcasecmp(param, "DOOR_MAX") == 0) {
                if (val >= 5.0f && val <= 600.0f) {
                    cfg.doorMaxSec = (uint32_t)val;
                    storageSaveConfig(cfg);
                    Serial.println(F("DOOR_MAX mis a jour."));
                } else {
                    Serial.println(F("Erreur: 5 <= DOOR_MAX <= 600 s."));
                }
            } else if (strcasecmp(param, "LIGHT") == 0) {
                if (val >= 10.0f && val <= 95.0f) {
                    cfg.lightAlertPct = (int)val;
                    sensorsSetLightThreshold(cfg.lightAlertPct);
                    storageSaveConfig(cfg);
                    Serial.println(F("Seuil lumiere mis a jour."));
                } else {
                    Serial.println(F("Erreur: 10 <= LIGHT <= 95 %."));
                }
            } else {
                Serial.println(F("Parametre inconnu. Tapez HELP."));
            }
        } else {
            Serial.println(F("Syntaxe invalide. Ex: SET TMAX 8.5"));
        }
    } else {
        Serial.println(F("Commande inconnue. Tapez HELP."));
    }
}

void serialCliInit() {
    Serial.println(F("=== S.C.C.S. - Surveillance Chambre Froide ==="));
    printHelp();
}

void serialCliUpdate(SystemConfig& cfg, uint32_t nowMs) {
    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        if (c == '\r' || c == '\n') {
            if (cmdIdx > 0) {
                cmdBuf[cmdIdx] = '\0';
                processCommand(cmdBuf, cfg, nowMs);
                cmdIdx = 0;
            }
        } else if (cmdIdx < sizeof(cmdBuf) - 1) {
            cmdBuf[cmdIdx++] = c;
        }
    }

    SystemState st = controllerGetState();
    if ((st != lastPrintedState) || (nowMs - lastTelemetryMs >= PERIOD_SERIAL_TELEMETRY_MS)) {
        lastPrintedState = st;
        lastTelemetryMs = nowMs;
        printStatus(cfg, nowMs);
    }
}
