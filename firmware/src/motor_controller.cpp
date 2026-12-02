#include "motor_controller.h"
#include "display_sensor.h"
#include "config.h"

static int currentDirection = DIR_STOP;
static int currentSpeed = 0;
static bool emergencyBrake = false;
static volatile bool isManualControl = false;
static bool collisionWarningActive = false;
static unsigned long lastCommandTime = 0;

enum AvoidPhase {
  AVOID_IDLE = 0,
  AVOID_STOP_BRAKE,
  AVOID_BACKWARD,
  AVOID_TURN_BACK,
  AVOID_COOLDOWN
};

static volatile AvoidPhase avoidPhase = AVOID_IDLE;
static unsigned long avoidPhaseStartMs = 0;
static bool avoidTurnLeftNext = false;
static portMUX_TYPE motorMux = portMUX_INITIALIZER_UNLOCKED;

static void setOnboardLed(uint8_t r, uint8_t g, uint8_t b) {
  static int16_t lastR = -1;
  static int16_t lastG = -1;
  static int16_t lastB = -1;
  if (lastR == r && lastG == g && lastB == b) {
    return; // Chi cap nhat RMT khi mau thuc su thay doi
  }
  lastR = r;
  lastG = g;
  lastB = b;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  rgbLedWrite(ONBOARD_LED_PIN, r, g, b);
#else
  digitalWrite(ONBOARD_LED_PIN, (r > 0 || g > 0 || b > 0) ? HIGH : LOW);
#endif
}

static void applyPwm(int in1Duty, int in2Duty, int in3Duty, int in4Duty) {
  analogWrite(MOTOR_IN1_PIN, constrain(in1Duty, 0, 255));
  analogWrite(MOTOR_IN2_PIN, constrain(in2Duty, 0, 255));
  analogWrite(MOTOR_IN3_PIN, constrain(in3Duty, 0, 255));
  analogWrite(MOTOR_IN4_PIN, constrain(in4Duty, 0, 255));
}

void motorInit() {
  const int motorPins[] = {MOTOR_IN1_PIN, MOTOR_IN2_PIN, MOTOR_IN3_PIN, MOTOR_IN4_PIN};
  for (int pin : motorPins) {
    pinMode(pin, OUTPUT);
    analogWriteFrequency(pin, PWM_FREQUENCY);
    analogWriteResolution(pin, PWM_RESOLUTION);
  }
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
  pinMode(ONBOARD_LED_PIN, OUTPUT);
#endif
  setOnboardLed(0, 0, 0);
  motorStop();
}

void motorStop() {
  currentDirection = DIR_STOP;
  currentSpeed = 0;
  isManualControl = false;
  applyPwm(0, 0, 0, 0);
  if (!collisionWarningActive && !emergencyBrake && !motorIsAutoAvoiding()) {
    setOnboardLed(0, 0, 0);
  }
}

static bool isHardDangerNow(float distCm) {
  return sensorIsHardwareConnected() && distCm > 0.0f && distCm < DANGER_DISTANCE_CM;
}

static bool isAutoDangerActive(float distCm) {
  return isHardDangerNow(distCm) || sensorIsTinymlCrash();
}

static bool applyDriveCommand(int dir, int spd, bool sharpPivot = false) {
  spd = constrain(spd, 0, 100);
  if (spd == 0 || dir == DIR_STOP) {
    return false;
  }

  currentDirection = dir;
  currentSpeed = spd;

  // Map 1..100% into MOTOR_MIN_PWM_DUTY..255 so L298N + TT gearbox can overcome static friction at low speed.
  int duty = map(spd, 1, 100, MOTOR_MIN_PWM_DUTY, 255);
  int innerDuty = sharpPivot ? 0 : (int)(duty * TURN_INNER_RATIO);

  switch (dir) {
    case DIR_FORWARD:
      applyPwm(duty, 0, duty, 0);
      break;
    case DIR_BACKWARD:
      applyPwm(0, duty, 0, duty);
      break;
    case DIR_FORWARD_LEFT:
      applyPwm(innerDuty, 0, duty, 0);
      break;
    case DIR_FORWARD_RIGHT:
      applyPwm(duty, 0, innerDuty, 0);
      break;
    case DIR_BACKWARD_LEFT:
      applyPwm(0, innerDuty, 0, duty);
      break;
    case DIR_BACKWARD_RIGHT:
      applyPwm(0, duty, 0, innerDuty);
      break;
    default:
      return false;
  }
  return true;
}

void motorSetCommand(int dir, int spd, bool isStream) {
  float distSnapshot = sensorGetDistance();
  bool dangerNow = isAutoDangerActive(distSnapshot);

  portENTER_CRITICAL(&motorMux);
  if (isStream && (isManualControl ||
                   emergencyBrake ||
                   dangerNow ||
                   avoidPhase == AVOID_STOP_BRAKE ||
                   avoidPhase == AVOID_BACKWARD ||
                   avoidPhase == AVOID_TURN_BACK)) {
    portEXIT_CRITICAL(&motorMux);
    return;
  }

  // Che do Auto: neu vua ne xong ma phia truoc van vuong <25cm thi chan lenh tien (tranh lap Forward/Backward)
  bool isFwd = (dir == DIR_FORWARD || dir == DIR_FORWARD_LEFT || dir == DIR_FORWARD_RIGHT);
  if (isStream && isFwd && avoidPhase == AVOID_COOLDOWN &&
      sensorIsHardwareConnected() && distSnapshot > 0.0f && distSnapshot < 25.0f) {
    portEXIT_CRITICAL(&motorMux);
    motorStop();
    return;
  }

  lastCommandTime = millis();
  isManualControl = !isStream;
  if (!isStream && avoidPhase != AVOID_IDLE) {
    avoidPhase = AVOID_IDLE; // Manual luon huy ngay moi pha Auto-Avoid
  }
  bool braked = emergencyBrake;
  portEXIT_CRITICAL(&motorMux);

  if (braked) {
    Serial.println("[MOTOR CANH BAO] emergencyBrake DANG BAT! Xe bi tu choi chay!");
    motorStop();
    return;
  }

  if (!applyDriveCommand(dir, spd)) {
    motorStop();
    return;
  }

  Serial.printf("[MOTOR] Dir=%s | Speed=%d%%\n", motorGetStateName().c_str(), currentSpeed);
  if (!collisionWarningActive) {
    setOnboardLed(0, 120, 0); // Sang xanh la khi xe dang chay an toan
  }
}

void motorSetManualCommand(int dir, int spd) {
  motorSetCommand(dir, spd, false);
}

static void updateAlertBlink(bool active) {
  static unsigned long lastAlertBlinkMs = 0;
  static bool alertBlinkOn = false;

  if (!active) {
    alertBlinkOn = false;
    digitalWrite(BUZZER_PIN, LOW);
    return;
  }

  if (millis() - lastAlertBlinkMs >= 150) {
    lastAlertBlinkMs = millis();
    alertBlinkOn = !alertBlinkOn;
    digitalWrite(BUZZER_PIN, alertBlinkOn ? HIGH : LOW);
    setOnboardLed(alertBlinkOn ? 255 : 0, 0, 0); // Chop nhay do canh bao nguy hiem
  }
}

static void finishAutoAvoid() {
  applyPwm(0, 0, 0, 0);
  currentDirection = DIR_STOP;
  currentSpeed = 0;
  collisionWarningActive = false;
  updateAlertBlink(false);
  setOnboardLed(0, 0, 0);
  sensorFlushTinymlWindow(); // Xoa lich su crash cu tranh vong lap lui vo tan
  avoidPhase = AVOID_COOLDOWN;
  avoidPhaseStartMs = millis();
  Serial.println("[AUTO-AVOID] Hoan tat ne vat can -> Xoa buffer TinyML & Cooldown 1.5s.");
}

void motorUpdateWatchdog(float currentDistanceCm) {
  if (emergencyBrake) {
    avoidPhase = AVOID_IDLE;
    applyPwm(0, 0, 0, 0);
    updateAlertBlink(false);
    setOnboardLed(255, 0, 0); // Phanh khan cap (Manual): Sang DO lien tuc, khong nhap nhay
    return;
  }

  unsigned long now = millis();

  // --- TRANG THAI TU LUI NE VAT CAN (KHONG CHAN) ---
  if (motorIsAutoAvoiding()) {
    unsigned long elapsed = now - avoidPhaseStartMs;
    updateAlertBlink(true);

    if (avoidPhase == AVOID_STOP_BRAKE) {
      if (elapsed >= 150) {
        portENTER_CRITICAL(&motorMux);
        avoidPhase = AVOID_BACKWARD;
        avoidPhaseStartMs = now;
        portEXIT_CRITICAL(&motorMux);
        applyDriveCommand(DIR_BACKWARD, 75);
        Serial.println("[AUTO-AVOID] Pha 2: Lui thang 75% tao khoang ho (600ms)...");
      }
    } else if (avoidPhase == AVOID_BACKWARD) {
      if (elapsed >= 600) {
        int turnDir = avoidTurnLeftNext ? DIR_BACKWARD_LEFT : DIR_BACKWARD_RIGHT;
        avoidTurnLeftNext = !avoidTurnLeftNext; // Luan phien trai/phai de thoat goc tuong
        portENTER_CRITICAL(&motorMux);
        avoidPhase = AVOID_TURN_BACK;
        avoidPhaseStartMs = now;
        portEXIT_CRITICAL(&motorMux);
        applyDriveCommand(turnDir, 80, true);
        Serial.printf("[AUTO-AVOID] Pha 3: %s 80%% (xoay gat) do duong thoang...\n",
                      (turnDir == DIR_BACKWARD_LEFT) ? "Lui Re Trai" : "Lui Re Phai");
      }
    } else if (avoidPhase == AVOID_TURN_BACK) {
      bool frontClear = !sensorIsHardwareConnected() || (currentDistanceCm > 35.0f);
      if ((elapsed >= 550 && frontClear) || elapsed >= 800) {
        finishAutoAvoid();
      }
    }
    return;
  }

  if (avoidPhase == AVOID_COOLDOWN && (now - avoidPhaseStartMs >= 1500)) {
    portENTER_CRITICAL(&motorMux);
    avoidPhase = AVOID_IDLE;
    portEXIT_CRITICAL(&motorMux);
  }

  // 1. Kiem tra Watchdog binh thuong
  if (currentDirection != DIR_STOP) {
    unsigned long timeout = isManualControl ? 15000 : WATCHDOG_TIMEOUT_MS;
    if (now - lastCommandTime > timeout) {
      motorStop();
      return;
    }
  }

  // 2. Kiem tra nguy hiem phia truoc (Cam bien cung <15cm HOAC TinyML CRASH qua Physics Gate)
  bool hardDanger = isHardDangerNow(currentDistanceCm);
  bool mlDanger = (avoidPhase == AVOID_IDLE) && sensorIsTinymlCrash();
  bool isReversing = (currentDirection == DIR_BACKWARD ||
                      currentDirection == DIR_BACKWARD_LEFT ||
                      currentDirection == DIR_BACKWARD_RIGHT);

  // Che do Auto: Khi co canh bao thi khoa cung Auto va ep chay tron chu trinh lui tranh vat can
  if (!isManualControl && !isReversing && (hardDanger || mlDanger)) {
    portENTER_CRITICAL(&motorMux);
    collisionWarningActive = true;
    avoidPhase = AVOID_STOP_BRAKE;
    avoidPhaseStartMs = now;
    currentDirection = DIR_STOP;
    currentSpeed = 0;
    portEXIT_CRITICAL(&motorMux);
    applyPwm(0, 0, 0, 0);
    updateAlertBlink(true);
    Serial.printf("[AUTO-AVOID] Khoa Auto (%s | dist=%.1f cm) -> Pha 1: Phanh khan!\n",
                  hardDanger ? "HARD <15cm" : "TinyML CRASH", currentDistanceCm);
    return;
  }

  // Che do Manual la quyen cao nhat: KHONG khoa cung dong co khi <15cm, chi nhay DO + coi canh bao
  if (hardDanger || (!isManualControl && mlDanger)) {
    collisionWarningActive = true;
    updateAlertBlink(true);
  } else if (collisionWarningActive) {
    collisionWarningActive = false;
    updateAlertBlink(false);
    if (currentDirection == DIR_STOP) {
      setOnboardLed(0, 0, 0);
    } else {
      setOnboardLed(0, 120, 0);
    }
  }
}

void motorSetEmergencyBrake(bool brake) {
  emergencyBrake = brake;
  if (emergencyBrake) {
    avoidPhase = AVOID_IDLE;
    motorStop();
    updateAlertBlink(false);
    setOnboardLed(255, 0, 0); // Sang DO lien tuc khi bat Emergency Brake
  } else {
    updateAlertBlink(false);
    setOnboardLed(0, currentDirection == DIR_STOP ? 0 : 120, 0);
  }
}

bool motorIsEmergencyBrake() {
  return emergencyBrake;
}

bool motorIsManualControl() {
  return isManualControl;
}

bool motorIsAutoAvoiding() {
  return (avoidPhase == AVOID_STOP_BRAKE ||
          avoidPhase == AVOID_BACKWARD ||
          avoidPhase == AVOID_TURN_BACK);
}

bool motorIsAutoLocked() {
  return isManualControl || emergencyBrake || motorIsAutoAvoiding() || isAutoDangerActive(sensorGetDistance());
}

int motorGetDirection() {
  return currentDirection;
}

int motorGetSpeed() {
  return currentSpeed;
}

String motorGetStateName() {
  if (emergencyBrake) return "PHANH_KHAN_CAP";
  if (avoidPhase == AVOID_STOP_BRAKE) return "AVOID-STOP";
  if (avoidPhase == AVOID_BACKWARD) return "AVOID-BACK";
  if (avoidPhase == AVOID_TURN_BACK) return "AVOID-TURN";
  switch (currentDirection) {
    case DIR_FORWARD: return "FORWARD";
    case DIR_BACKWARD: return "REVERSE";
    case DIR_FORWARD_LEFT: return "FWD-LEFT";
    case DIR_FORWARD_RIGHT: return "FWD-RIGHT";
    case DIR_BACKWARD_LEFT: return "BWD-LEFT";
    case DIR_BACKWARD_RIGHT: return "BWD-RIGHT";
    default: return "STOPPED";
  }
}
