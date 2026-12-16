#include <Arduino.h>
#include "config.h"
#include "motor_controller.h"
#include "display_sensor.h"
#include "web_portal.h"
#include "mqtt_manager.h"

void setup() {
  Serial.begin(115200);
  delay(500);

  motorInit();
  webPortalInit();
  sensorInit();
  mqttInit();
}

void loop() {
  unsigned long t0 = millis();
  webPortalHandle();
  sensorUpdate(getLocalIP(), motorGetStateName(), motorGetSpeed());
  motorUpdateWatchdog(sensorGetDistance());
  mqttPublishTelemetry(sensorGetDistance(), motorGetDirection(), motorGetSpeed(), motorGetStateName());

  unsigned long totalMs = millis() - t0;
  if (totalMs >= 40) {
    Serial.printf("[PERF WARN] loop=%lums\n", totalMs);
  }

  delay(2);
}
