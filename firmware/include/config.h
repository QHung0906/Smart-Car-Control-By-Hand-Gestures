#ifndef CONFIG_H
#define CONFIG_H

// --- CAU HINH WI-FI ---
#define WIFI_SSID "."
#define WIFI_PASSWORD "qwertyuiop123"

// --- CAU HINH CHAN DONG CO L298N (Hang Digital D2 - D5 lien tiep) ---
#define MOTOR_IN1_PIN 5  // Chan D2 tren bo Yolo UNO
#define MOTOR_IN2_PIN 6  // Chan D3 tren bo Yolo UNO
#define MOTOR_IN3_PIN 7  // Chan D4 tren bo Yolo UNO
#define MOTOR_IN4_PIN 8  // Chan D5 tren bo Yolo UNO

// --- CAU HINH PWM DONG CO ---
#define PWM_FREQUENCY 1000
#define PWM_RESOLUTION 8
#define TURN_INNER_RATIO 0.35f

// --- DINH NGHIA TRANG THAI HUONG CHUYEN DONG ---
#define DIR_STOP 0
#define DIR_FORWARD 1
#define DIR_BACKWARD 2
#define DIR_FORWARD_LEFT 3
#define DIR_FORWARD_RIGHT 4
#define DIR_BACKWARD_LEFT 5
#define DIR_BACKWARD_RIGHT 6

// --- CAU HINH BUS I2C DUNG CHUNG CHUAN YOLO UNO ---
#define I2C_SDA_PIN 11   // Chan SDA tren header / cong Grove I2C (A4)
#define I2C_SCL_PIN 12   // Chan SCL tren header / cong Grove I2C (A5)
#define OLED_I2C_ADDR 0x3C
#define OLED_SCREEN_WIDTH 128
#define OLED_SCREEN_HEIGHT 64
#define VL53L0X_I2C_ADDR 0x29

// --- CAU HINH THIET BI CANH BAO ---
#define BUZZER_PIN 18
#define LED_PIN 2
#define YOLO_UNO_LED_PIN 48

// --- THONG SO AN TOAN VA WATCHDOG ---
#define WATCHDOG_TIMEOUT_MS 400       // Timeout mac dinh cho luong AI Camera (Stream lien tuc)
#define MANUAL_WATCHDOG_TIMEOUT_MS 2500 // Timeout cho nut bam Web Manual (giu xe chay muot 2.5s)
#define SAFE_DISTANCE_CM 30.0f
#define DANGER_DISTANCE_CM 15.0f

// --- CAU HINH MQTT BROKER VA TOPIC ---
#define MQTT_BROKER_HOST "10.183.191.219"  // Dia chi IP Wi-Fi hien tai cua Laptop
#define MQTT_BROKER_PORT 1883
#define MQTT_CLIENT_ID "SmartCar_ESP32"
#define MQTT_TOPIC_COMMAND "smartcar/command"
#define MQTT_TOPIC_TELEMETRY "smartcar/telemetry"
#define MQTT_TELEMETRY_INTERVAL_MS 500

#endif // CONFIG_H
