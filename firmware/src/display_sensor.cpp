#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <LiquidCrystal_I2C.h>
#include <VL53L0X.h>
#include "display_sensor.h"
#include "tinyml_inference.h"
#include "web_portal.h"
#include "config.h"

// OLED dung Wire (400kHz), Laser VL53L0X dung Wire1 doc lap tren ESP32-S3 (100kHz)
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  #define TOF_WIRE Wire1
  static Adafruit_SSD1306 display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1, 400000UL, 400000UL);
#else
  #define TOF_WIRE Wire
  static Adafruit_SSD1306 display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1, 100000UL, 100000UL);
#endif
static LiquidCrystal_I2C* lcd1602 = nullptr;
static VL53L0X tofSensor;

static volatile bool hasDisplay = false;
static volatile bool hasLcd = false;
static volatile bool hasTof = false;
static volatile float currentDistanceCm = -1.0f;
static unsigned long lastDisplayUpdate = 0;
static unsigned long lastSensorRead = 0;
static unsigned long lastTofRetry = 0;
static uint8_t tofErrorStreak = 0;

// --- DONG BO DU LIEU AN TOAN GIUA CORE 0 (SensorTask) VA CORE 1 (Web/Motor) ---
static portMUX_TYPE sensorMux = portMUX_INITIALIZER_UNLOCKED;
static char sharedIp[24] = "";
static char sharedMotion[24] = "STOPPED";
static int sharedSpeed = 0;
static volatile bool flushRequested = false;

// --- BO DEM TINYML + PHYSICS GATE ---
static float tofWindow[TINYML_WINDOW_SIZE];
static int tofSampleCount = 0;
static unsigned long lastTinymlInferMs = 0;
static const char* tinymlRawLabel = "normal";
static float tinymlConf = 0.0f;
static volatile bool tinymlCrashGated = false;
static unsigned long lastApproachMs = 0;

static void pushTinymlSample(float distMm) {
  float clamped = constrain(distMm, 30.0f, 2000.0f);
  if (tofSampleCount < TINYML_WINDOW_SIZE) {
    tofWindow[tofSampleCount++] = clamped;
  } else {
    memmove(tofWindow, tofWindow + 1, (TINYML_WINDOW_SIZE - 1) * sizeof(float));
    tofWindow[TINYML_WINDOW_SIZE - 1] = clamped;
  }
}

static bool isObstacleApproaching() {
  if (tofSampleCount < 20) return false;
  float recentAvg = 0.0f;
  float prevAvg = 0.0f;
  for (int i = TINYML_WINDOW_SIZE - 8; i < TINYML_WINDOW_SIZE; i++) {
    recentAvg += tofWindow[i];
  }
  for (int i = TINYML_WINDOW_SIZE - 16; i < TINYML_WINDOW_SIZE - 8; i++) {
    prevAvg += tofWindow[i];
  }
  return (recentAvg / 8.0f) < (prevAvg / 8.0f - 10.0f);
}

void sensorFlushTinymlWindow() {
  portENTER_CRITICAL(&sensorMux);
  flushRequested = true;
  tinymlCrashGated = false;
  portEXIT_CRITICAL(&sensorMux);
}

static void executeFlushTinymlWindow() {
  float fillMm = (hasTof && currentDistanceCm > 0.0f)
                   ? constrain(currentDistanceCm * 10.0f, 0.0f, 2000.0f)
                   : 2000.0f;
  for (int i = 0; i < TINYML_WINDOW_SIZE; i++) {
    tofWindow[i] = fillMm;
  }
  tofSampleCount = TINYML_WINDOW_SIZE;
  tinymlRawLabel = "normal";
  tinymlConf = 0.0f;
  lastApproachMs = 0;
  portENTER_CRITICAL(&sensorMux);
  tinymlCrashGated = false;
  flushRequested = false;
  portEXIT_CRITICAL(&sensorMux);
}

static bool initTofSafe() {
  for (int i = 0; i < 2; i++) {
    TOF_WIRE.beginTransmission(VL53L0X_I2C_ADDR);
    TOF_WIRE.write(0xC0);
    if (TOF_WIRE.endTransmission() != 0 || TOF_WIRE.requestFrom((uint8_t)VL53L0X_I2C_ADDR, (uint8_t)1) != 1) {
      return false;
    }
    if (TOF_WIRE.read() != 0xEE) {
      return false;
    }
  }

  tofSensor.setBus(&TOF_WIRE);
  tofSensor.setTimeout(80);
  if (!tofSensor.init()) {
    return false;
  }
  tofSensor.setMeasurementTimingBudget(33000);
  return true;
}

static bool initOledSafe() {
  if (hasDisplay) return true;
  Wire.beginTransmission(OLED_I2C_ADDR);
  if (Wire.endTransmission() != 0) return false;
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, false, false)) return false;

  hasDisplay = true;
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(0x60);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(16, 12);
  display.println("SMART CAR S3");
  display.display();
  Serial.println("OLED SSD1306 san sang.");
  return true;
}

static void sensorTask(void* pvParameters);

void sensorInit() {
#if !ENABLE_SENSOR_AND_TINYML
  Serial.println("[SENSOR] Tam tat I2C (OLED + Laser) va TinyML theo cau hinh.");
  return;
#else
  delay(200); // Cho chip ToF on dinh dien ap sau khi boot
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(25);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Wire.setClock(400000); // OLED chay rieng 400kHz nhanh gap 4 lan (~25ms/frame)
  Wire1.begin(TOF_I2C_SDA_PIN, TOF_I2C_SCL_PIN);
  Wire1.setTimeOut(25);
  Wire1.setClock(100000); // Laser chay doc lap 100kHz tren D6/D7
  Serial.printf("\n[I2C INIT] OLED Wire(SDA=%d,SCL=%d @400kHz) | Laser Wire1(SDA=%d,SCL=%d @100kHz)\n",
                I2C_SDA_PIN, I2C_SCL_PIN, TOF_I2C_SDA_PIN, TOF_I2C_SCL_PIN);
#else
  Wire.setClock(100000);
  Serial.printf("\n[I2C INIT] Wire(SDA=%d,SCL=%d @100kHz)\n", I2C_SDA_PIN, I2C_SCL_PIN);
#endif

  // 1. Khoi tao OLED SSD1306 (neu co cam)
  if (!initOledSafe()) {
    Serial.println("Chua cam OLED SSD1306 (se tu dong thu lai...).");
  }

  // 2. Khoi tao Cam bien Laser ToF VL53L0X (Single-Shot Mode an toan)
  if (initTofSafe()) {
    hasTof = true;
    Serial.println("[LASER] VL53L0X SAN SANG (Wire1 / Single-Shot)!");
  } else {
    Serial.println("[LASER] Chua thay VL53L0X! Se tu dong thu lai sau 2 giay...");
  }

  // Chay OLED + Laser + TinyML tren Task rieng o Core 0 de Core 1 phuc vu Web/Motor <1ms
  xTaskCreatePinnedToCore(sensorTask, "SensorTask", 8192, NULL, 1, NULL, 0);
  Serial.println("[SENSOR] Da khoi tao SensorTask doc lap tren Core 0!");
#endif
}

static bool tofMeasuring = false;
static unsigned long tofMeasureStartMs = 0;

static void handleTofError(const char* reason, uint16_t raw, uint8_t i2cStatus) {
  tofMeasuring = false;
  tofErrorStreak++;
  Serial.printf("[LASER ERROR] %s (raw=%u, i2c_status=%u, streak=%u)\n",
                reason, raw, i2cStatus, tofErrorStreak);
  if (tofErrorStreak >= 2) {
    tofErrorStreak = 0;
    hasTof = initTofSafe();
    if (hasTof) {
      Serial.println("[AUTO-RECOVER] Da khoi phuc VL53L0X thanh cong!");
    } else {
      currentDistanceCm = -1.0f;
      tinymlCrashGated = false;
    }
  }
}

static void readTofSensor() {
  unsigned long now = millis();
  if (!hasTof) {
    tofMeasuring = false;
    currentDistanceCm = -1.0f;
    tinymlCrashGated = false;
    if (now - lastTofRetry > 2000) {
      lastTofRetry = now;
      if (initTofSafe()) {
        hasTof = true;
        tofErrorStreak = 0;
        Serial.println("\n[AUTO-RECONNECT] VL53L0X SAN SANG!");
      }
    }
    return;
  }

  // Buoc 1: Kich phat do don (khong chan) moi 60ms
  if (!tofMeasuring) {
    if (now - lastSensorRead < 60) return;
    tofSensor.writeReg(VL53L0X::SYSRANGE_START, 0x01);
    if (tofSensor.last_status != 0) {
      handleTofError("START_ERR", 0, tofSensor.last_status);
      return;
    }
    tofMeasuring = true;
    tofMeasureStartMs = now;
    return;
  }

  // Buoc 2: Kiem tra co xong chua (0ms blocking -> nhuong CPU ngay cho Web Portal)
  uint8_t irqStatus = tofSensor.readReg(VL53L0X::RESULT_INTERRUPT_STATUS);
  if (tofSensor.last_status != 0) {
    handleTofError("IRQ_I2C_ERR", 0, tofSensor.last_status);
    return;
  }
  if ((irqStatus & 0x07) == 0) {
    if (now - tofMeasureStartMs >= 120) {
      handleTofError("TIMEOUT", 65535, 0);
    }
    return;
  }

  // Buoc 3: Doc ket qua da san sang
  uint16_t distMm = tofSensor.readReg16Bit(VL53L0X::RESULT_RANGE_STATUS + 10);
  uint8_t i2cStatus = tofSensor.last_status;
  tofSensor.writeReg(VL53L0X::SYSTEM_INTERRUPT_CLEAR, 0x01);
  tofMeasuring = false;
  lastSensorRead = now;

  if (i2cStatus != 0 || distMm == 0) {
    handleTofError("READ_ERR", distMm, i2cStatus);
    return;
  }

  tofErrorStreak = 0;
  bool outOfRange = (distMm > 2000);
  currentDistanceCm = outOfRange ? 200.0f : ((float)distMm / 10.0f);
  pushTinymlSample(outOfRange ? 2000.0f : (float)distMm);

  if (isObstacleApproaching()) {
    lastApproachMs = now;
  }
  bool approachingLatched = (lastApproachMs != 0) && (now - lastApproachMs <= 600);

  // Chay suy luan TinyML moi 250ms khi du 100 mau
  if (tofSampleCount >= TINYML_WINDOW_SIZE && (now - lastTinymlInferMs >= 250)) {
    lastTinymlInferMs = now;
    float conf = 0.0f;
    tinymlRawLabel = predict_accident_status(tofWindow, TINYML_WINDOW_SIZE, &conf);
    tinymlConf = conf;

    tinymlCrashGated = (!outOfRange &&
                        currentDistanceCm < 70.0f &&
                        strcmp(tinymlRawLabel, "crash") == 0 &&
                        tinymlConf >= 0.75f &&
                        approachingLatched);
  }
}

static void renderOled(const String& ipStr, const String& motionStr, int speedPct) {
  if (!hasDisplay) return;
  unsigned long now = millis();
  if (now - lastDisplayUpdate < 250) return;

  static String prevIp = "";
  static String prevMotion = "";
  static int prevSpeed = -1;
  static int prevDistHalfCm = -999;
  static unsigned long lastForceRefresh = 0;

  int curDistHalfCm = hasTof ? (int)(currentDistanceCm * 2.0f) : -100;
  bool changed = (ipStr != prevIp) || (motionStr != prevMotion) ||
                 (speedPct != prevSpeed) || (curDistHalfCm != prevDistHalfCm);
  if (!changed && (now - lastForceRefresh < 1000)) return;

  lastDisplayUpdate = now;
  lastForceRefresh = now;
  prevIp = ipStr;
  prevMotion = motionStr;
  prevSpeed = speedPct;
  prevDistHalfCm = curDistHalfCm;

  display.clearDisplay();

  display.drawRect(0, 0, 128, 14, SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(14, 3);
  display.print("SMART CAR - S3");

  display.setCursor(0, 18);
  display.print("IP: ");
  display.print(ipStr.length() > 0 ? ipStr : "Dang ket noi...");

  display.setCursor(0, 31);
  display.print("DIR: ");
  display.print(motionStr);
  display.print(" | ");
  display.print(speedPct);
  display.print("%");

  display.setCursor(0, 44);
  if (!hasTof || currentDistanceCm < 0.0f) {
    display.print("TOF: MAT KET NOI");
    display.drawRect(0, 56, 128, 8, SSD1306_WHITE);
  } else {
    display.print("TOF: ");
    display.print(currentDistanceCm, 1);
    display.print(" cm ");

    if (currentDistanceCm < g_dangerDistanceCm) {
      display.print("[NGUY HIEM]");
    } else if (currentDistanceCm < SAFE_DISTANCE_CM) {
      display.print("[CANH BAO]");
    } else {
      display.print("[AN TOAN]");
    }

    int barWidth = map((int)constrain(currentDistanceCm, 0, 80), 0, 80, 0, 126);
    display.drawRect(0, 56, 128, 8, SSD1306_WHITE);
    display.fillRect(1, 57, barWidth, 6, SSD1306_WHITE);
  }

  display.display();
}

static void renderLcd1602(const String& ipStr, const String& motionStr, int speedPct) {
  if (!hasLcd || lcd1602 == nullptr) return;
  if (millis() - lastDisplayUpdate < 250) return;
  lastDisplayUpdate = millis();

  char line1[17];
  char line2[17];

  String shortDir = motionStr;
  if (shortDir == "FORWARD") shortDir = "FWD";
  else if (shortDir == "REVERSE") shortDir = "REV";
  else if (shortDir == "STOPPED") shortDir = "STOP";
  else if (shortDir == "PHANH_KHAN_CAP") shortDir = "BRAKE";

  snprintf(line1, sizeof(line1), "%-5s %3d%% %4.1f", shortDir.c_str(), speedPct, currentDistanceCm);
  if (currentDistanceCm < g_dangerDistanceCm) {
    snprintf(line2, sizeof(line2), "!! NGUY HIEM !! ");
  } else {
    String ipText = ipStr.length() > 0 ? ipStr : "Connecting...";
    snprintf(line2, sizeof(line2), "IP:%-13s", ipText.c_str());
  }

  lcd1602->setCursor(0, 0);
  lcd1602->print(line1);
  lcd1602->setCursor(0, 1);
  lcd1602->print(line2);
}

static void sensorTask(void* pvParameters) {
  static unsigned long lastOledRetry = 0;
  while (true) {
    bool doFlush = false;
    char ipSnap[24];
    char motionSnap[24];
    int spdSnap = 0;

    portENTER_CRITICAL(&sensorMux);
    doFlush = flushRequested;
    strncpy(ipSnap, sharedIp, sizeof(ipSnap) - 1);
    ipSnap[sizeof(ipSnap) - 1] = '\0';
    strncpy(motionSnap, sharedMotion, sizeof(motionSnap) - 1);
    motionSnap[sizeof(motionSnap) - 1] = '\0';
    spdSnap = sharedSpeed;
    portEXIT_CRITICAL(&sensorMux);

    if (doFlush) {
      executeFlushTinymlWindow();
    }

    readTofSensor();

    if (!hasDisplay && !hasLcd && (millis() - lastOledRetry >= 2000)) {
      lastOledRetry = millis();
      initOledSafe();
    }
    if (hasDisplay) {
      renderOled(String(ipSnap), String(motionSnap), spdSnap);
    } else if (hasLcd) {
      renderLcd1602(String(ipSnap), String(motionSnap), spdSnap);
    }

    vTaskDelay(pdMS_TO_TICKS(15));
  }
}

void sensorUpdate(const String& ipStr, const String& motionStr, int speedPct) {
  // Core 1 chi cap nhat snapshot nhanh <0.01ms, khong cho I2C/OLED/TinyML
  portENTER_CRITICAL(&sensorMux);
  strncpy(sharedIp, ipStr.c_str(), sizeof(sharedIp) - 1);
  sharedIp[sizeof(sharedIp) - 1] = '\0';
  strncpy(sharedMotion, motionStr.c_str(), sizeof(sharedMotion) - 1);
  sharedMotion[sizeof(sharedMotion) - 1] = '\0';
  sharedSpeed = speedPct;
  portEXIT_CRITICAL(&sensorMux);
}

float sensorGetDistance() {
  portENTER_CRITICAL(&sensorMux);
  float d = currentDistanceCm;
  portEXIT_CRITICAL(&sensorMux);
  return d;
}

bool sensorIsHardwareConnected() {
  portENTER_CRITICAL(&sensorMux);
  bool ok = hasTof;
  portEXIT_CRITICAL(&sensorMux);
  return ok;
}

bool displayIsHardwareConnected() {
  portENTER_CRITICAL(&sensorMux);
  bool ok = hasDisplay || hasLcd;
  portEXIT_CRITICAL(&sensorMux);
  return ok;
}

bool sensorIsTinymlCrash() {
  portENTER_CRITICAL(&sensorMux);
  bool crash = hasTof && tinymlCrashGated;
  portEXIT_CRITICAL(&sensorMux);
  return crash;
}

const char* sensorGetTinymlLabel() {
  return tinymlCrashGated ? "CRASH" : tinymlRawLabel;
}