#include <WiFi.h>
#include <HTTPUpdate.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "mqtt_manager.h"
#include "motor_controller.h"
#include "config.h"

static WiFiClient wifiClient;
static PubSubClient mqttClient(wifiClient);
static unsigned long lastReconnectAttempt = 0;
static unsigned long lastTelemetryTime = 0;

static int parseDirectionString(const String& str) {
  String s = str;
  s.toUpperCase();
  s.trim();
  if (s == "FORWARD" || s == "TIEN") return DIR_FORWARD;
  if (s == "BACKWARD" || s == "LUI") return DIR_BACKWARD;
  if (s == "LEFT" || s == "TRAI" || s == "FORWARD_LEFT" || s == "TIEN_TRAI") return DIR_FORWARD_LEFT;
  if (s == "RIGHT" || s == "PHAI" || s == "FORWARD_RIGHT" || s == "TIEN_PHAI") return DIR_FORWARD_RIGHT;
  if (s == "BACKWARD_LEFT" || s == "LUI_TRAI") return DIR_BACKWARD_LEFT;
  if (s == "BACKWARD_RIGHT" || s == "LUI_PHAI") return DIR_BACKWARD_RIGHT;
  return DIR_STOP;
}

static void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();

  if (String(topic) == "smartcar/ota") {
    motorStop();
    Serial.printf("\n[OTA MQTT] Dang tai firmware tu: %s\n", msg.c_str());
    WiFiClient otaClient;
    t_httpUpdate_return ret = httpUpdate.update(otaClient, msg);
    if (ret == HTTP_UPDATE_FAILED) {
      Serial.printf("[OTA MQTT] That bai (%d): %s\n", httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
    }
    return;
  }

  Serial.printf(">>> [MQTT CMD] Nhan lenh tu AI Gateway: '%s'\n", msg.c_str());

  int dir = DIR_STOP;
  int spd = 100;

  // 1. Dinh dang JSON tu Gateway/Cloud (vd: {"dir": "FORWARD", "spd": 80})
  if (msg.startsWith("{") && msg.endsWith("}")) {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (!err) {
      if (doc["dir"].is<int>()) {
        dir = doc["dir"].as<int>();
      } else if (doc["dir"].is<const char*>()) {
        dir = parseDirectionString(doc["dir"].as<const char*>());
      }
      spd = doc["spd"] | 50;
    }
  } 
  // 2. Dinh dang thô tu Script_Gateway_Bridge.py (vd: "Forward:50" hoac "Stop:0")
  else if (msg.indexOf(':') != -1) {
    int colonIdx = msg.indexOf(':');
    String gesture = msg.substring(0, colonIdx);
    String speedStr = msg.substring(colonIdx + 1);
    dir = parseDirectionString(gesture);
    spd = speedStr.toInt();
    if (spd <= 0 && dir != DIR_STOP) spd = 50;
  } 
  // 3. Chuoi don le (vd: "FORWARD", "STOP")
  else {
    dir = parseDirectionString(msg);
  }

  Serial.printf("[MQTT EXEC] Dir = %d (%s), Speed = %d\n", dir, motorGetStateName().c_str(), spd);
  motorSetCommand(dir, spd, true); // true = Stream AI (co Watchdog an toan 400ms)
}

static void reconnectNonBlocking() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqttClient.connected()) return;

  unsigned long now = millis();
  if (now - lastReconnectAttempt > 5000) {
    lastReconnectAttempt = now;

    String clientId = String(MQTT_CLIENT_ID) + "_" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.printf("[MQTT] Dang thu ket noi toi Broker %s:%d...\n", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("\n[MQTT] >>> DA KET NOI THANH CONG TOI MOSQUITTO BROKER! <<<");
      mqttClient.subscribe(MQTT_TOPIC_COMMAND);
      mqttClient.subscribe("smartcar/ota");
      Serial.printf("[MQTT] Da subscribe vao topic: '%s' va 'smartcar/ota'\n", MQTT_TOPIC_COMMAND);
    } else {
      Serial.printf("[MQTT THAT BAI] Khong the ket noi toi Broker! Ma loi state = %d\n", mqttClient.state());
    }
  }
}

static void mqttTask(void *pvParameters) {
  while (true) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!mqttClient.connected()) {
        reconnectNonBlocking();
      } else {
        mqttClient.loop();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20)); // Nhuong CPU cho Core 0
  }
}

void mqttInit() {
  mqttClient.setServer(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  mqttClient.setCallback(onMqttMessage);

  // KHOI TAO FREERTOS TASK TACH BIET TREN CORE 0:
  // Giup MQTT chay doc lap hoan toan, du mat mang hay timeout cung KHONG BAO GIO lam treo Web Server tren Core 1!
  xTaskCreatePinnedToCore(mqttTask, "MqttTask", 4096, NULL, 1, NULL, 0);
  Serial.println("[MQTT] Da khoi tao FreeRTOS Task tren Core 0!");
}

void mqttHandle() {
  // MQTT da chay doc lap tren Core 0 qua FreeRTOS Task, ham nay de trong de Core 1 ranh rang 100% cho Web Server
}

void mqttPublishTelemetry(float distanceCm, int dir, int spd, const String& stateStr) {
  if (!mqttClient.connected()) return;

  unsigned long now = millis();
  if (now - lastTelemetryTime < MQTT_TELEMETRY_INTERVAL_MS) return;
  lastTelemetryTime = now;

  StaticJsonDocument<192> doc;
  doc["dist"] = round(distanceCm * 10) / 10.0f;
  doc["dir"] = dir;
  doc["spd"] = spd;
  doc["state"] = stateStr;
  doc["rssi"] = WiFi.RSSI();
  doc["ip"] = WiFi.localIP().toString();

  char buffer[192];
  size_t n = serializeJson(doc, buffer);
  mqttClient.publish(MQTT_TOPIC_TELEMETRY, buffer, n);
}
