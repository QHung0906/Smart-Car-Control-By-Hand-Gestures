#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <VL53L0X.h>
#include "display_sensor.h"
#include "tinyml_inference.h"
#include "web_portal.h"
#include "config.h"

// Separate Wire (400kHz) for OLED and Wire1 (100kHz) for VL53L0X to avoid I2C contention
static Adafruit_SSD1306 display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1, 400000UL, 400000UL);
static VL53L0X tofSensor;

static volatile bool hasDisplay = false;
static volatile bool hasTof = false;
static volatile float currentDistanceCm = -1.0f;
static unsigned long lastDisplayUpdate = 0;
static unsigned long lastSensorRead = 0;
static unsigned long lastTofRetry = 0;
static uint8_t tofErrorStreak = 0;

static portMUX_TYPE sensorMux = portMUX_INITIALIZER_UNLOCKED;
static char sharedIp[24] = "";
static char sharedMotion[24] = "STOPPED";
static int sharedSpeed = 0;
static volatile bool flushRequested = false;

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
  // Fill with current distance instead of 2000mm so stationary objects do not look like a sudden approach drop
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
    Wire1.beginTransmission(VL53L0X_I2C_ADDR);
    Wire1.write(0xC0);
    if (Wire1.endTransmission() != 0 || Wire1.requestFrom((uint8_t)VL53L0X_I2C_ADDR, (uint8_t)1) != 1) {
      return false;
    }
    if (Wire1.read() != 0xEE) {
      return false;
    }
  }

  tofSensor.setBus(&Wire1);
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
  return true;
}

static void sensorTask(void* pvParameters);

void sensorInit() {
#if !ENABLE_SENSOR_AND_TINYML
  return;
#else
  delay(200);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(25);
  Wire.setClock(400000);

  Wire1.begin(TOF_I2C_SDA_PIN, TOF_I2C_SCL_PIN);
  Wire1.setTimeOut(25);
  Wire1.setClock(100000);

  initOledSafe();
  hasTof = initTofSafe();
  if (!hasTof) {
    Serial.println("[LASER] VL53L0X not detected at boot, retrying in background.");
  }

  // Run I2C sensors, OLED, and TinyML on Core 0 so Core 1 stays non-blocking for Web and Motor control
  xTaskCreatePinnedToCore(sensorTask, "SensorTask", 8192, NULL, 1, NULL, 0);
#endif
}

static bool tofMeasuring = false;
static unsigned long tofMeasureStartMs = 0;

static void handleTofError(const char* reason, uint16_t raw, uint8_t i2cStatus) {
  tofMeasuring = false;
  tofErrorStreak++;
  Serial.printf("[LASER ERROR] %s (raw=%u, i2c=%u, streak=%u)\n",
                reason, raw, i2cStatus, tofErrorStreak);
  if (tofErrorStreak >= 2) {
    tofErrorStreak = 0;
    hasTof = initTofSafe();
    if (!hasTof) {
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
      }
    }
    return;
  }

  // Non-blocking 3-step single-shot state machine avoids busy-waiting on measurement completion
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

    if (!hasDisplay && (millis() - lastOledRetry >= 2000)) {
      lastOledRetry = millis();
      initOledSafe();
    }
    if (hasDisplay) {
      renderOled(String(ipSnap), String(motionSnap), spdSnap);
    }

    vTaskDelay(pdMS_TO_TICKS(15));
  }
}

void sensorUpdate(const String& ipStr, const String& motionStr, int speedPct) {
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
  bool ok = hasDisplay;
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
