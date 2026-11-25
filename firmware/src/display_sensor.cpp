#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <VL53L0X.h>
#include <math.h>
#include "display_sensor.h"
#include "config.h"

static Adafruit_SSD1306 display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1);
static VL53L0X tofSensor;

static bool hasDisplay = false;
static bool hasTof = false;
static float currentDistanceCm = 45.0f;
static unsigned long lastDisplayUpdate = 0;
static unsigned long lastSensorRead = 0;

void sensorInit() {
  pinMode(I2C_SDA_PIN, INPUT_PULLUP);
  pinMode(I2C_SCL_PIN, INPUT_PULLUP);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(50);
  Wire.setClock(400000); // Fast Mode 400kHz tang toc bus I2C gap 4 lan, khong gay lag CPU

  // 1. Kiem tra su hien dien cua OLED SSD1306 truoc khi goi khoi tao tranh treo bus I2C
  Wire.beginTransmission(OLED_I2C_ADDR);
  if (Wire.endTransmission() == 0) {
    if (display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
      hasDisplay = true;
      display.clearDisplay();
      display.setTextColor(SSD1306_WHITE);
      display.setTextSize(1);
      display.setCursor(16, 12);
      display.println("SMART CAR S3");
      display.display();
      Serial.println("OLED SSD1306 san sang.");
    }
  } else {
    Serial.println("Chua cam OLED SSD1306 (bo qua).");
  }

  // 2. Kiem tra su hien dien cua cam bien Laser ToF VL53L0X
  Wire.beginTransmission(VL53L0X_I2C_ADDR);
  if (Wire.endTransmission() == 0) {
    tofSensor.setBus(&Wire);
    tofSensor.setTimeout(500);
    if (tofSensor.init()) {
      hasTof = true;
      tofSensor.startContinuous(50);
      Serial.println("Cam bien Laser ToF VL53L0X san sang.");
    }
  } else {
    Serial.println("Chua cam VL53L0X (chuyen sang che do gia lap).");
  }
}

static void readTofSensor() {
  if (millis() - lastSensorRead < 50) return;
  lastSensorRead = millis();

  if (hasTof) {
    uint16_t distMm = tofSensor.readRangeContinuousMillimeters();
    if (!tofSensor.timeoutOccurred() && distMm < 8000) {
      currentDistanceCm = (float)distMm / 10.0f;
    }
  } else {
    // Gia lap dao dong muot ma khi chua cam phan cung sensor
    float sim = 45.0f + 25.0f * sin((float)millis() / 2500.0f);
    currentDistanceCm = (sim < 5.0f) ? 5.0f : sim;
  }
}

static void renderOled(const String& ipStr, const String& motionStr, int speedPct) {
  if (!hasDisplay) return;
  if (millis() - lastDisplayUpdate < 150) return;
  lastDisplayUpdate = millis();

  display.clearDisplay();

  // Khung vien tieu de
  display.drawRect(0, 0, 128, 14, SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(14, 3);
  display.print("SMART CAR - S3");

  // Dong IP
  display.setCursor(0, 18);
  display.print("IP: ");
  display.print(ipStr.length() > 0 ? ipStr : "Dang ket noi...");

  // Dong Trang thai & Toc do
  display.setCursor(0, 31);
  display.print("DIR: ");
  display.print(motionStr);
  display.print(" | ");
  display.print(speedPct);
  display.print("%");

  // Dong Khoang cach ToF
  display.setCursor(0, 44);
  display.print("TOF: ");
  display.print(currentDistanceCm, 1);
  display.print(" cm ");

  if (currentDistanceCm < DANGER_DISTANCE_CM) {
    display.print("[NGUY HIEM]");
  } else if (currentDistanceCm < SAFE_DISTANCE_CM) {
    display.print("[CANH BAO]");
  } else {
    display.print("[AN TOAN]");
  }

  // Thanh đo khoảng cách trực quan dưới đáy màn hình
  int barWidth = map((int)constrain(currentDistanceCm, 0, 80), 0, 80, 0, 126);
  display.drawRect(0, 56, 128, 8, SSD1306_WHITE);
  display.fillRect(1, 57, barWidth, 6, SSD1306_WHITE);

  display.display();
}

void sensorUpdate(const String& ipStr, const String& motionStr, int speedPct) {
  readTofSensor();
  renderOled(ipStr, motionStr, speedPct);
}

float sensorGetDistance() {
  return currentDistanceCm;
}

bool sensorIsHardwareConnected() {
  return hasTof;
}

bool displayIsHardwareConnected() {
  return hasDisplay;
}
