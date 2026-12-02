#include <Arduino.h>
#include "config.h"
#include "motor_controller.h"
#include "display_sensor.h"
#include "web_portal.h"
#include "mqtt_manager.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== SMART CAR FIRMWARE S3 KHOI DONG ===");
  Serial.flush();

  // 1. Khoi tao dong co L298N (ngat toan bo xung ban dau)
  motorInit();

  // 2. Khoi tao Web Portal (Ket noi Wi-Fi va may chu Web truoc de lay IP ngay)
  webPortalInit();

  // 3. Khoi tao bus I2C (Man hinh OLED SSD1306 va Laser ToF VL53L0X)
  sensorInit();

  // 4. Khoi tao MQTT Client (Ket noi broker Gateway)
  mqttInit();

  Serial.println("Khoi tao he thong hoan tat, bat dau van hanh.");
}

void loop() {
  unsigned long t0 = millis();
  webPortalHandle();
  unsigned long t1 = millis();
  sensorUpdate(getLocalIP(), motorGetStateName(), motorGetSpeed());
  unsigned long t2 = millis();
  motorUpdateWatchdog(sensorGetDistance());
  unsigned long t3 = millis();
  mqttHandle();
  mqttPublishTelemetry(sensorGetDistance(), motorGetDirection(), motorGetSpeed(), motorGetStateName());

  unsigned long totalMs = millis() - t0;
  if (totalMs >= 40) {
    Serial.printf("[PERF WARN] loop=%lums (web=%lu, sensor=%lu, motor=%lu)\n",
                  totalMs, t1 - t0, t2 - t1, t3 - t2);
  }

  delay(2);
}
