#include <Wire.h>
#include <VL53L0X.h>

// Định nghĩa chân I2C chuẩn cho ESP32-S3 Yolo Uno
#define I2C_SDA_PIN 11
#define I2C_SCL_PIN 12
#define VL53L0X_ADDR 0x29

VL53L0X tofSensor;

void setup() {
  Serial.begin(115200);
  delay(3000); // Chờ Windows reconnect cổng COM sau khi nhấn RST
  Serial.println("\n--- SMART CAR FIRMWARE S3 - OTA v2.0 ---");
  Serial.flush();

  Serial.println("\n==========================================");
  Serial.println("   KIEM TRA CAM BIEN LASER TOF VL53L0X    ");
  Serial.println("==========================================");

  // 1. Khởi tạo bus I2C với chân GPIO 11 & 12 ở tốc độ 100kHz ổn định
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(100);
  Wire.setClock(100000);

  // 2. Quét thử thiết bị tại 0x29; nếu lỗi thì in lặp lại mỗi 2s kèm quét toàn bộ bus
  while (true) {
    Serial.print("[1/3] Quet I2C bus tai dia chi 0x29... ");
    Wire.beginTransmission(VL53L0X_ADDR);
    if (Wire.endTransmission() == 0) {
      Serial.println("THANH CONG!");
      break;
    }

    Serial.println("THAT BAI!");
    Serial.print("      Cac dia chi I2C tim thay: ");
    int count = 0;
    for (uint8_t addr = 1; addr < 127; addr++) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) {
        Serial.printf("0x%02X ", addr);
        count++;
      }
    }
    if (count == 0) Serial.print("KHONG CO THIET BI NAO");
    Serial.println("\n-> Kiem tra lai day SDA (GPIO 11), SCL (GPIO 12), VCC (3.3V), GND, XSHUT.");
    delay(2000);
  }

  // 3. Khởi tạo cảm biến
  Serial.print("[2/3] Khoi tao thu vien VL53L0X... ");
  tofSensor.setBus(&Wire);
  tofSensor.setTimeout(500);

  while (!tofSensor.init()) {
    Serial.println("THAT BAI! (Co 0x29 nhung init() loi, thu lai sau 2s...)");
    delay(2000);
  }
  Serial.println("THANH CONG!");

  // 4. Bắt đầu đo liên tục 50ms
  Serial.println("[3/3] Bat dau che do do continuous (50ms)...");
  tofSensor.startContinuous(50);

  Serial.println("------------------------------------------");
  Serial.println(" -> HE THONG SAN SANG! DANG DOC DU LIEU... ");
  Serial.println("------------------------------------------\n");
}

void loop() {
  // Đọc khoảng cách trực tiếp từ cảm biến (mm)
  uint16_t distMm = tofSensor.readRangeContinuousMillimeters();

  // Kiểm tra lỗi Timeout hoặc vượt quá khoảng cách đo
  if (tofSensor.timeoutOccurred()) {
    Serial.println("[WARN] Timeout / Mat ket noi I2C!");
  } else if (distMm >= 8000 || distMm == 0) {
    Serial.println("Khoang cach: OUT OF RANGE (Vượt tầm đo)");
  } else {
    float distCm = distMm / 10.0f;

    // In kết quả đo trực tiếp ra Serial Monitor
    Serial.printf("Khoang cach: %4d mm  |  %5.1f cm", distMm, distCm);

    // Hiển thị cảnh báo trực quan theo khoảng cách
    if (distCm < 15.0f) {
      Serial.println("  <-- [NGUY HIEM - PHANH KHAN CAP]");
    } else if (distCm < 30.0f) {
      Serial.println("  <-- [CANH BAO VULNERABLE]");
    } else {
      Serial.println("  <-- [AN TOAN]");
    }
  }

  delay(100); // Cập nhật dữ liệu 10 lần/giây
}