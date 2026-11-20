#include <WiFi.h>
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
  if (s == "FORWARD" || s == "TIEN") return DIR_FORWARD;
  if (s == "BACKWARD" || s == "LUI") return DIR_BACKWARD;
  if (s == "FORWARD_LEFT" || s == "TIEN_TRAI") return DIR_FORWARD_LEFT;
  if (s == "FORWARD_RIGHT" || s == "TIEN_PHAI") return DIR_FORWARD_RIGHT;
  if (s == "BACKWARD_LEFT" || s == "LUI_TRAI") return DIR_BACKWARD_LEFT;
  if (s == "BACKWARD_RIGHT" || s == "LUI_PHAI") return DIR_BACKWARD_RIGHT;
  return DIR_STOP;
}

static void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, payload, length);
  if (err) return;

  int dir = DIR_STOP;
  if (doc["dir"].is<int>()) {
    dir = doc["dir"].as<int>();
  } else if (doc["dir"].is<const char*>()) {
    dir = parseDirectionString(doc["dir"].as<const char*>());
  }

  int spd = doc["spd"] | 50;
  motorSetCommand(dir, spd);
}

void mqttInit() {
  mqttClient.setServer(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  mqttClient.setCallback(onMqttMessage);
}

static void reconnectNonBlocking() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqttClient.connected()) return;

  unsigned long now = millis();
  if (now - lastReconnectAttempt > 5000) {
    lastReconnectAttempt = now;
    String clientId = String(MQTT_CLIENT_ID) + "_" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("MQTT da ket noi thanh cong!");
      mqttClient.subscribe(MQTT_TOPIC_COMMAND);
    }
  }
}

void mqttHandle() {
  if (!mqttClient.connected()) {
    reconnectNonBlocking();
  } else {
    mqttClient.loop();
  }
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
