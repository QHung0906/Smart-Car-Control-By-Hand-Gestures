#ifndef CONFIG_H
#define CONFIG_H

// --- CAU HINH WI-FI ---
#define WIFI_SSID "."
#define WIFI_PASSWORD "qwertyuiop123"
#define USE_STATIC_IP 1
#define STATIC_IP_ADDR 192, 168, 137, 100
#define STATIC_GW_ADDR 192, 168, 137, 1
#define STATIC_SUBNET_ADDR 255, 255, 255, 0
#define STATIC_DNS_ADDR 192, 168, 137, 1

// --- CAU HINH CHAN DONG CO L298N (Hang Digital D2 - D5 lien tiep) ---
#define MOTOR_IN1_PIN 5  // Chan D2 tren bo Yolo UNO
#define MOTOR_IN2_PIN 6  // Chan D3 tren bo Yolo UNO
#define MOTOR_IN3_PIN 7  // Chan D4 tren bo Yolo UNO
#define MOTOR_IN4_PIN 8  // Chan D5 tren bo Yolo UNO

// --- CAU HINH PWM DONG CO ---
#define PWM_FREQUENCY 1000
#define PWM_RESOLUTION 8
#define TURN_INNER_RATIO 0.35f
#define MOTOR_MIN_PWM_DUTY 120

// --- DINH NGHIA TRANG THAI HUONG CHUYEN DONG ---
#define DIR_STOP 0
#define DIR_FORWARD 1
#define DIR_BACKWARD 2
#define DIR_FORWARD_LEFT 3
#define DIR_FORWARD_RIGHT 4
#define DIR_BACKWARD_LEFT 5
#define DIR_BACKWARD_RIGHT 6

// --- CHE DO BAT/TAT CUM CAM BIEN I2C & TINYML (1 = Bat day du, 0 = Tam tat) ---
#define ENABLE_SENSOR_AND_TINYML 1

// --- CAU HINH BUS I2C TACH BIET ---
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  #define I2C_SDA_PIN 11     // Bo Yolo UNO: Wire (OLED) SDA = GPIO11 (A4/SDA)
  #define I2C_SCL_PIN 12     // Bo Yolo UNO: Wire (OLED) SCL = GPIO12 (A5/SCL)
  #define TOF_I2C_SDA_PIN 9  // Bo Yolo UNO: Wire1 (Laser VL53L0X) SDA = GPIO9 (D6)
  #define TOF_I2C_SCL_PIN 10 // Bo Yolo UNO: Wire1 (Laser VL53L0X) SCL = GPIO10 (D7)
#else
  #define I2C_SDA_PIN 21     // Bo ESP32 DevKit V1: SDA = GPIO21 (D21)
  #define I2C_SCL_PIN 22     // Bo ESP32 DevKit V1: SCL = GPIO22 (D22)
  #define TOF_I2C_SDA_PIN 21
  #define TOF_I2C_SCL_PIN 22
#endif
#define OLED_I2C_ADDR 0x3C
#define OLED_SCREEN_WIDTH 128
#define OLED_SCREEN_HEIGHT 64
#define VL53L0X_I2C_ADDR 0x29

// --- CAU HINH THIET BI CANH BAO ---
#define BUZZER_PIN 18
#define LED_PIN 2
#define YOLO_UNO_LED_PIN 45 // Chan Neopixel RGB tich hop tren Yolo UNO (GPIO45)
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  #define ONBOARD_LED_PIN YOLO_UNO_LED_PIN
#else
  #define ONBOARD_LED_PIN LED_PIN
#endif

// --- THONG SO AN TOAN VA WATCHDOG ---
#define WATCHDOG_TIMEOUT_MS 400       // Timeout mac dinh cho luong AI Camera (Stream lien tuc)
#define MANUAL_WATCHDOG_TIMEOUT_MS 2500 // Timeout cho nut bam Web Manual (giu xe chay muot 2.5s)
#define SAFE_DISTANCE_CM 30.0f
#define DANGER_DISTANCE_CM 15.0f

// --- CAU HINH MQTT BROKER VA TOPIC ---
#define MQTT_BROKER_HOST "192.168.137.1"  
#define MQTT_BROKER_PORT 1883
#define MQTT_CLIENT_ID "SmartCar_ESP32"
#define MQTT_TOPIC_COMMAND "smartcar/command"
#define MQTT_TOPIC_TELEMETRY "smartcar/telemetry"
#define MQTT_TELEMETRY_INTERVAL_MS 500

#endif // CONFIG_H
