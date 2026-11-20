#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>

void mqttInit();
void mqttHandle();
void mqttPublishTelemetry(float distanceCm, int dir, int spd, const String& stateStr);

#endif // MQTT_MANAGER_H
