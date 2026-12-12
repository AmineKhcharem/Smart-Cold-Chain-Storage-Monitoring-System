#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <Arduino.h>
#include "sensors.h"
#include "alarm.h"

void mqttInit();
void mqttUpdate(const SensorData& sensors, SystemState state, AlarmCause cause, bool coolingActive, uint32_t nowMs);
bool mqttIsWifiConnected();
bool mqttIsBrokerConnected();

#endif
