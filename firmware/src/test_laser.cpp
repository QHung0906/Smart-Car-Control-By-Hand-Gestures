#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <VL53L0X.h>
#include "config.h"

// --- THIET BI I2C (Khoa cung 100kHz cho ca OLED va Laser) ---
static Adafruit_SSD1306 display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1, 100000UL, 100000UL);
static VL53L0X tofSensor;

static bool oledReady = false;
static bool sensorReady = false;

static void scanI2C() {
  Serial.printf("\n[I2C SCAN] Quet bus I2C (SDA=GPIO%d, SCL=GPIO%d)...\n", I2C_SDA_PIN, I2C_SCL_PIN);
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  -> Tim thay thiet bi tai dia chi: 0x%02X", addr);
      if (addr == VL53L0X_I2C_ADDR) Serial.print(" (VL53L0X Laser ToF)");
      if (addr == OLED_I2C_ADDR) Serial.print(" (OLED SSD1306)");
      Serial.println();
      found++;
    }
  }
  if (found == 0) {
    Serial.println("  [!] Khong tim thay thiet bi I2C nao! Kiem tra lai nguon 3.3V, GND, SDA, SCL.");
  }
}

static void initOled() {
  if (oledReady) return;
  Wire.beginTransmission(OLED_I2C_ADDR);
  uint8_t err = Wire.endTransmission();
  if (err == 0) {
    if (display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, false, false)) {
      oledReady = true;
      // Giam nhe do tuong phan de tranh sut ap dinh khi bat nhieu pixel
      display.ssd1306_command(SSD1306_SETCONTRAST);
      display.ssd1306_command(0x60);

      display.clearDisplay();
      display.setTextColor(SSD1306_WHITE);
      
      // Man hinh chao
      display.setTextSize(1);
      display.setCursor(10, 8);
      display.println("I2C BENCH TEST");
      display.setCursor(10, 24);
      display.println("Laser VL53L0X + OLED");
      display.setCursor(10, 40);
      display.printf("SDA:D%d | SCL:D%d", I2C_SDA_PIN, I2C_SCL_PIN);
      display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
      display.display();
      Serial.println("[OLED] SSD1306 khoi tao thanh cong!");
      delay(800);
      return;
    }
    Serial.println("[OLED] display.begin() that bai (co the thieu RAM hoac loi cap nguon).");
  } else {
    Serial.printf("[OLED] Chua nhan thay OLED SSD1306 (0x3C, i2c_err=%u).\n", err);
  }
}

static bool initLaserSensor() {
  // Kiem tra Model ID (0xC0 -> phai tra ve 0xEE) de tranh loi chia cho 0 khi bus nhieu
  Wire.beginTransmission(VL53L0X_I2C_ADDR);
  Wire.write(0xC0);
  if (Wire.endTransmission() != 0 || Wire.requestFrom((uint8_t)VL53L0X_I2C_ADDR, (uint8_t)1) != 1) {
    Serial.println("[LASER] Khong doc duoc thanh ghi Model ID (0x29)!");
    return false;
  }
  uint8_t modelId = Wire.read();
  if (modelId != 0xEE) {
    Serial.printf("[LASER] Sai Model ID: 0x%02X (chuan la 0xEE) -> Bus I2C bi nhieu!\n", modelId);
    return false;
  }

  tofSensor.setBus(&Wire);
  tofSensor.setTimeout(500);

  if (!tofSensor.init()) {
    Serial.println("[LASER] Khoi tao VL53L0X THAT BAI! Kiem tra chan cam...");
    return false;
  }

  // Che do do tung phat (Single-shot 33ms) de khong xung dot bus/nguon voi OLED
  tofSensor.setMeasurementTimingBudget(33000);
  Serial.println("[LASER] VL53L0X SAN SANG (Single-Shot Mode)! Bat dau doc khoang cach...");
  return true;
}

static void updateOled(bool hasLaser, bool outOfRange, bool timeout, float distCm, uint16_t distMm) {
  if (!oledReady) return;

  display.clearDisplay();

  // 1. Header tren cung
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2);
  display.print("I2C TEST: D21/D22");
  display.setCursor(100, 2);
  display.print(hasLaser ? "ToF:OK" : "ToF:ERR");
  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  // 2. Vung hien thi khoang cach chinh
  if (!hasLaser || timeout) {
    display.setCursor(4, 20);
    display.println("CAM BIEN: LOI / MAT DAY");
    display.setCursor(4, 34);
    display.println("Kiem tra day VL53L0X");
    display.setCursor(4, 48);
    display.println("0x29 khong phan hoi");
  } else if (outOfRange) {
    display.setTextSize(2);
    display.setCursor(16, 20);
    display.print("> 2.0 m");

    display.setTextSize(1);
    display.setCursor(12, 40);
    display.print("AN TOAN (KHONG CO VAT)");

    // Khung tien trinh rong khi khong co vat can
    display.drawRect(8, 52, 112, 9, SSD1306_WHITE);
  } else {
    // Khoang cach do that 100% tu sensor
    display.setTextSize(2);
    display.setCursor(8, 18);
    display.printf("%5.1f cm", distCm);

    display.setTextSize(1);
    display.setCursor(10, 38);
    display.printf("%4u mm", distMm);

    // Canh bao nguy hiem (<15cm)
    if (distCm < 15.0f) {
      display.setCursor(68, 38);
      display.print("! NGUY HIEM");
    } else {
      display.setCursor(76, 38);
      display.print("[ AN TOAN ]");
    }

    // Thanh tien trinh truc quan (Progress Bar: 0cm - 100cm)
    display.drawRect(8, 52, 112, 9, SSD1306_WHITE);
    int barWidth = (int)((distCm / 100.0f) * 108.0f);
    if (barWidth > 108) barWidth = 108;
    if (barWidth < 2 && distCm > 0) barWidth = 2;
    display.fillRect(10, 54, barWidth, 5, SSD1306_WHITE);
  }

  display.display();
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

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== TEST DONG THOI LASER VL53L0X + OLED + BUZZER + LED ===");
  Serial.printf("Cau hinh I2C: SDA=GPIO%d, SCL=GPIO%d (Standard 100kHz)\n", I2C_SDA_PIN, I2C_SCL_PIN);
  Serial.printf("Cau hinh Canh bao: Buzzer=GPIO%d, LED Onboard=GPIO%d\n", BUZZER_PIN, ONBOARD_LED_PIN);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
  pinMode(ONBOARD_LED_PIN, OUTPUT);
#endif
  updateAlertOutputs(false);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(50);
  Wire.setClock(100000); // 100kHz Standard Mode on dinh tren breadboard
  delay(300);            // Cho 2 module on dinh dien ap sau khi cap nguon

  scanI2C();
  delay(50);
  initOled();
  delay(50);
  sensorReady = initLaserSensor();
}

void loop() {
  static unsigned long lastRetryMs = 0;
  static uint8_t errorStreak = 0;

  // Thu khoi tao lai OLED hoac Laser moi 2 giay neu bi hut luc boot
  if (!oledReady || !sensorReady) {
    if (millis() - lastRetryMs >= 2000) {
      lastRetryMs = millis();
      scanI2C();
      delay(30);
      if (!oledReady) initOled();
      delay(30);
      if (!sensorReady) sensorReady = initLaserSensor();
    }
    if (!sensorReady) {
      updateAlertOutputs(false);
      updateOled(false, false, false, 0, 0);
      delay(150);
      return;
    }
  }

  // Do tung phat (Single-Shot) de khong ban laser trong luc OLED dang ve
  uint16_t distMm = tofSensor.readRangeSingleMillimeters();
  bool timeout = tofSensor.timeoutOccurred();
  uint8_t i2cStatus = tofSensor.last_status;

  delay(10); // Tach nhip I2C giua Laser va OLED

  if (timeout || i2cStatus != 0 || distMm == 0) {
    errorStreak++;
    updateAlertOutputs(false);
    Serial.printf("[LASER ERROR] Doc that bai (%s, raw=%u, i2c_status=%u, streak=%u)\n",
                  timeout ? "TIMEOUT" : "ERR", distMm, i2cStatus, errorStreak);
    updateOled(true, false, true, 0, 0);

    // Tu dong phuc hoi neu cam bien bi reset ngam / mat dong bo 2 lan lien tiep
    if (errorStreak >= 2) {
      Serial.println("[AUTO-RECOVER] Dang khoi tao lai VL53L0X...");
      errorStreak = 0;
      delay(50);
      sensorReady = initLaserSensor();
    }
  } else if (distMm > 8000) {
    errorStreak = 0;
    updateAlertOutputs(false);
    Serial.printf("[LASER] Ngoai tam do (raw=%u mm, i2c_status=%u) -> AN TOAN\n", distMm, i2cStatus);
    updateOled(true, true, false, 200.0f, distMm);
  } else {
    errorStreak = 0;
    float distCm = distMm / 10.0f;
    bool isDanger = (distCm < DANGER_DISTANCE_CM);
    updateAlertOutputs(isDanger);
    const char* alert = isDanger ? " [!] NGUY HIEM (<15cm) -> COI/LED NHAY" : "";
    Serial.printf("[LASER] Khoang cach: %5.1f cm (%4u mm, i2c_status=%u)%s\n", distCm, distMm, i2cStatus, alert);
    updateOled(true, false, false, distCm, distMm);
  }

  delay(80);
}
