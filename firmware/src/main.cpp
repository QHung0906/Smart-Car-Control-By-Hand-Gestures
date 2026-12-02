#include <Arduino.h>
#include "config.h"
#include "motor_controller.h"
#include "display_sensor.h"
#include "web_portal.h"
#include "mqtt_manager.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- SMART CAR FIRMWARE S3 - OTA v2.0 ---");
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
  // 1. Xu ly yeu cau Web Portal HMI
  webPortalHandle();

  // 2. Doc cam bien Laser ToF va render thong so len OLED
  sensorUpdate(getLocalIP(), motorGetStateName(), motorGetSpeed());

  // 3. Kiem tra Watchdog 400ms va phanh khan cap ToF
  motorUpdateWatchdog(sensorGetDistance());

  // 4. Xu ly ket noi MQTT va ban Telemetry len he thong
  mqttHandle();
  mqttPublishTelemetry(sensorGetDistance(), motorGetDirection(), motorGetSpeed(), motorGetStateName());

  // Giai nhiet cho CPU loi kep ESP32
  delay(2);
}
