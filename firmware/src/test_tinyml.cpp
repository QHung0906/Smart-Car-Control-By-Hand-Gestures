#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <VL53L0X.h>
#include "config.h"
#include "tinyml_inference.h"

// --- THIET BI I2C (Khoa cung 100kHz) ---
static Adafruit_SSD1306 display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1, 100000UL, 100000UL);
static VL53L0X tofSensor;

static bool oledReady = false;
static bool sensorReady = false;

// --- BO DEM CUA SO 100 MAU CHO TINYML ---
static float tofWindow[TINYML_WINDOW_SIZE];
static int sampleCount = 0;
static const char* currentAiLabel = "WARMUP";
static const char* gatedStatus = "WARMUP";
static float currentAiConf = 0.0f;
static unsigned long lastInferMs = 0;
static unsigned long lastOledMs = 0;

static void fillWindowConstant(float valMm) {
  for (int i = 0; i < TINYML_WINDOW_SIZE; i++) {
    tofWindow[i] = valMm;
  }
  sampleCount = TINYML_WINDOW_SIZE;
}

static bool isApproaching() {
  if (sampleCount < 20) return false;
  float recentAvg = 0.0f;
  float prevAvg = 0.0f;
  for (int i = TINYML_WINDOW_SIZE - 8; i < TINYML_WINDOW_SIZE; i++) {
    recentAvg += tofWindow[i];
  }
  for (int i = TINYML_WINDOW_SIZE - 16; i < TINYML_WINDOW_SIZE - 8; i++) {
    prevAvg += tofWindow[i];
  }
  recentAvg /= 8.0f;
  prevAvg /= 8.0f;
  // Vat can dang tien gan it nhat 1.0 cm (10 mm) trong nhip gan nhat
  return (recentAvg < prevAvg - 10.0f);
}

static void pushSample(float distMm) {
  float clamped = constrain(distMm, 30.0f, 2000.0f);
  if (sampleCount < TINYML_WINDOW_SIZE) {
    tofWindow[sampleCount++] = clamped;
  } else {
    memmove(tofWindow, tofWindow + 1, (TINYML_WINDOW_SIZE - 1) * sizeof(float));
    tofWindow[TINYML_WINDOW_SIZE - 1] = clamped;
  }
}

static void scanI2C() {
  Serial.printf("\n[I2C SCAN] Quet bus I2C (SDA=GPIO%d, SCL=GPIO%d)...\n", I2C_SDA_PIN, I2C_SCL_PIN);
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  -> Tim thay thiet bi tai dia chi: 0x%02X", addr);
      if (addr == VL53L0X_I2C_ADDR) Serial.print(" (VL53L0X Laser)");
      if (addr == OLED_I2C_ADDR) Serial.print(" (OLED SSD1306)");
      Serial.println();
      found++;
    }
  }
  if (found == 0) {
    Serial.println("  [!] Khong tim thay thiet bi I2C nao! Kiem tra A4(SDA), A5(SCL), 3.3V, GND.");
  }
}

static void initOled() {
  if (oledReady) return;
  Wire.beginTransmission(OLED_I2C_ADDR);
  uint8_t err = Wire.endTransmission();
  if (err == 0) {
    if (display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, false, false)) {
      oledReady = true;
      display.ssd1306_command(SSD1306_SETCONTRAST);
      display.ssd1306_command(0x60);
      display.clearDisplay();
      display.setTextColor(SSD1306_WHITE);
      display.setTextSize(1);
      display.setCursor(10, 12);
      display.println("TINYML + LASER TEST");
      display.setCursor(10, 28);
      display.println("Edge Impulse TFLite");
      display.setCursor(10, 44);
      display.printf("SDA:D%d | SCL:D%d", I2C_SDA_PIN, I2C_SCL_PIN);
      display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
      display.display();
      Serial.println("[OLED] SSD1306 san sang!");
      delay(600);
    } else {
      Serial.println("[OLED ERR] display.begin() tra ve false!");
    }
  } else {
    Serial.printf("[OLED ERR] Khong ket noi duoc 0x3C (i2c_err=%u)\n", err);
  }
}

static bool initLaserSensor() {
  Wire.beginTransmission(VL53L0X_I2C_ADDR);
  Wire.write(0xC0);
  uint8_t err = Wire.endTransmission();
  if (err != 0) {
    Serial.printf("[LASER ERR] Ghi thanh ghi 0xC0 that bai (i2c_err=%u)\n", err);
    return false;
  }
  uint8_t n = Wire.requestFrom((uint8_t)VL53L0X_I2C_ADDR, (uint8_t)1);
  if (n != 1) {
    Serial.printf("[LASER ERR] requestFrom(0x29) tra ve %u byte!\n", n);
    return false;
  }
  uint8_t id = Wire.read();
  if (id != 0xEE) {
    Serial.printf("[LASER ERR] Sai Model ID: 0x%02X (chuan 0xEE)\n", id);
    return false;
  }

  tofSensor.setBus(&Wire);
  tofSensor.setTimeout(500);
  if (!tofSensor.init()) {
    Serial.printf("[LASER ERR] tofSensor.init() that bai (last_status=%u)\n", tofSensor.last_status);
    return false;
  }

  // Che do chuan on dinh 33ms
  tofSensor.setMeasurementTimingBudget(33000);
  Serial.println("[LASER] VL53L0X SAN SANG (33ms Single-Shot)!");
  return true;
}

static void updateAlertOutputs(bool danger) {
  static unsigned long lastBlinkMs = 0;
  static bool blinkOn = false;

  if (!danger) {
    blinkOn = false;
    digitalWrite(BUZZER_PIN, LOW);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    rgbLedWrite(ONBOARD_LED_PIN, 0, 0, 0);
#else
    digitalWrite(ONBOARD_LED_PIN, LOW);
#endif
    return;
  }

  if (millis() - lastBlinkMs >= 150) {
    lastBlinkMs = millis();
    blinkOn = !blinkOn;
  }
  digitalWrite(BUZZER_PIN, blinkOn ? HIGH : LOW);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  rgbLedWrite(ONBOARD_LED_PIN, blinkOn ? 255 : 0, 0, 0);
#else
  digitalWrite(ONBOARD_LED_PIN, blinkOn ? HIGH : LOW);
#endif
}

static void renderOled(bool hasLaser, bool outOfRange, float distCm, uint16_t distMm) {
  if (!oledReady) return;
  if (millis() - lastOledMs < 150) return;
  lastOledMs = millis();

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(2, 2);
  display.print("TINYML + VL53L0X");
  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  if (!hasLaser) {
    display.setCursor(4, 22);
    display.println("LOI CAM BIEN 0x29!");
    display.setCursor(4, 36);
    display.println("Dang thu ket noi...");
  } else {
    display.setCursor(2, 16);
    if (outOfRange) {
      display.print("DIST: > 2.0 m (CLEAR)");
    } else {
      display.printf("DIST: %5.1f cm (%umm)", distCm, distMm);
    }

    display.setCursor(2, 30);
    if (sampleCount < TINYML_WINDOW_SIZE) {
      display.printf("AI: Thu mau %d/%d", sampleCount, TINYML_WINDOW_SIZE);
    } else {
      display.setTextSize(2);
      display.setCursor(2, 28);
      display.printf("%s", gatedStatus);
      display.setTextSize(1);
      display.setCursor(82, 34);
      display.printf("%3.0f%%", currentAiConf * 100.0f);
    }

    display.drawRect(4, 51, 120, 10, SSD1306_WHITE);
    int fillW = (sampleCount < TINYML_WINDOW_SIZE)
                  ? map(sampleCount, 0, TINYML_WINDOW_SIZE, 0, 116)
                  : map((int)constrain(distCm, 0, 100), 0, 100, 0, 116);
    display.fillRect(6, 53, fillW, 6, SSD1306_WHITE);
  }

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== TEST TINYML (CRASH / STUCK / NORMAL) TREN ESP32 DEVKIT ===");
  Serial.printf("I2C: SDA=GPIO%d, SCL=GPIO%d | Buzzer=GPIO%d | LED=GPIO%d\n",
                I2C_SDA_PIN, I2C_SCL_PIN, BUZZER_PIN, ONBOARD_LED_PIN);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
  pinMode(ONBOARD_LED_PIN, OUTPUT);
#endif
  updateAlertOutputs(false);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(50);
  Wire.setClock(100000);
  delay(300);

  scanI2C();
  delay(30);
  initOled();
  delay(50);
  sensorReady = initLaserSensor();
}

void loop() {
  static unsigned long lastRetryMs = 0;
  static uint8_t errorStreak = 0;

  if (!oledReady || !sensorReady) {
    if (millis() - lastRetryMs >= 2000) {
      lastRetryMs = millis();
      scanI2C();
      if (!oledReady) initOled();
      if (!sensorReady) sensorReady = initLaserSensor();
    }
    if (!sensorReady) {
      updateAlertOutputs(false);
      renderOled(false, false, 0, 0);
      delay(100);
      return;
    }
  }

  uint16_t distMm = tofSensor.readRangeSingleMillimeters();
  bool timeout = tofSensor.timeoutOccurred();
  uint8_t i2cStatus = tofSensor.last_status;

  if (timeout || i2cStatus != 0 || distMm == 0) {
    errorStreak++;
    updateAlertOutputs(false);
    if (errorStreak >= 2) {
      errorStreak = 0;
      sensorReady = initLaserSensor();
    }
    delay(20);
    return;
  }

  errorStreak = 0;
  bool outOfRange = (distMm > 2000);
  float distCm = outOfRange ? 200.0f : (distMm / 10.0f);
  pushSample(outOfRange ? 2000.0f : (float)distMm);

  // Buffer Flush: Neu vat can da rut ra ngoai tam (>2m) lien tuc 5 lan, xoa du am lich su crash cu
  static uint8_t clearStreak = 0;
  if (outOfRange) {
    clearStreak++;
    if (clearStreak >= 5 && sampleCount >= TINYML_WINDOW_SIZE && strcmp(currentAiLabel, "crash") == 0) {
      fillWindowConstant(2000.0f);
      currentAiLabel = "normal";
      gatedStatus = "normal";
      currentAiConf = 1.0f;
      Serial.println("[Buffer Flush] Vat can da ra xa -> Xoa lich su crash cu.");
    }
  } else {
    clearStreak = 0;
  }

  // Chay suy luan TinyML moi 250ms khi da du 100 mau
  if (sampleCount >= TINYML_WINDOW_SIZE && (millis() - lastInferMs >= 250)) {
    lastInferMs = millis();
    float conf = 0.0f;
    currentAiLabel = predict_accident_status(tofWindow, TINYML_WINDOW_SIZE, &conf);
    currentAiConf = conf;

    // Physics Gate + Safety Layering
    if (!outOfRange && distCm < DANGER_DISTANCE_CM) {
      gatedStatus = "DANGER";
    } else if (strcmp(currentAiLabel, "crash") == 0 && conf >= 0.80f) {
      if (!outOfRange && distCm < 70.0f && isApproaching()) {
        gatedStatus = "CRASH";
      } else {
        gatedStatus = "normal"; // Loc bo du am crash khi dang di ra xa hoac o >70cm
      }
    } else {
      gatedStatus = currentAiLabel;
    }

    Serial.printf("[TinyML] Dist: %5.1f cm | RawAI: %-6s (%5.1f%%) | Gate: %-6s\n",
                  distCm, currentAiLabel, currentAiConf * 100.0f, gatedStatus);
  } else if (sampleCount < TINYML_WINDOW_SIZE && (sampleCount % 20 == 0)) {
    Serial.printf("[TinyML] Dang thu thap du lieu nen: %d/%d mau...\n", sampleCount, TINYML_WINDOW_SIZE);
  }

  bool isDanger = (!outOfRange && distCm < DANGER_DISTANCE_CM) || (strcmp(gatedStatus, "CRASH") == 0);

  updateAlertOutputs(isDanger);
  renderOled(true, outOfRange, distCm, distMm);
}
