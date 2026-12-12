#include "mqtt_client.h"
#include "config.h"
#include "controller.h"
#include <WiFi.h>
#include <PubSubClient.h>

static WiFiClient espClient;
static PubSubClient mqttClient(espClient);
static uint32_t lastReconnectMs = 0;
static uint32_t lastPublishMs = 0;
static SystemState lastPublishedState = STATE_NORMAL;
static AlarmCause lastPublishedCause = ALARM_NONE;
static char clientId[32];

void mqttInit() {
    uint64_t chipMac = ESP.getEfuseMac();
    snprintf(clientId, sizeof(clientId), "sccs-esp32-%04X", (uint16_t)(chipMac & 0xFFFF));

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);

    espClient.setTimeout(1);
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setSocketTimeout(1);
}

bool mqttIsWifiConnected() {
    return WiFi.status() == WL_CONNECTED;
}

bool mqttIsBrokerConnected() {
    return mqttClient.connected();
}

void mqttUpdate(const SensorData& sensors, SystemState state, AlarmCause cause, bool coolingActive, uint32_t nowMs) {
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    if (!mqttClient.connected()) {
        if (nowMs - lastReconnectMs >= PERIOD_MQTT_RETRY_MS) {
            lastReconnectMs = nowMs;
            mqttClient.connect(clientId);
        }
        return;
    }

    mqttClient.loop();

    bool stateChanged = (state != lastPublishedState) || (cause != lastPublishedCause);
    if (stateChanged || (nowMs - lastPublishMs >= PERIOD_MQTT_PUB_MS)) {
        lastPublishMs = nowMs;
        lastPublishedState = state;
        lastPublishedCause = cause;

        char payload[224];
        snprintf(
            payload,
            sizeof(payload),
            "{\"t_stock\":%.2f,\"t_amb\":%.1f,\"hum\":%.0f,\"door\":%d,\"light\":%d,\"cool\":%d,\"state\":\"%s\",\"cause\":\"%s\"}",
            sensors.storageTempValid ? sensors.storageTempC : -99.9f,
            sensors.ambientValid ? sensors.ambientTempC : -99.9f,
            sensors.ambientValid ? sensors.ambientHumidity : -1.0f,
            sensors.doorOpen ? 1 : 0,
            sensors.lightPercent,
            coolingActive ? 1 : 0,
            controllerStateToString(state),
            controllerCauseToString(cause)
        );
        mqttClient.publish(MQTT_TOPIC_TELEMETRY, payload);

        if (stateChanged && (state == STATE_ALARM || state == STATE_SENSOR_FAULT)) {
            mqttClient.publish(MQTT_TOPIC_ALERT, payload);
        }
    }
}
