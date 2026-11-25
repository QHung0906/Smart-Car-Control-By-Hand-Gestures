#include "motor_controller.h"
#include "display_sensor.h"
#include "config.h"

static int currentDirection = DIR_STOP;
static int currentSpeed = 0;
static bool emergencyBrake = false;
static bool isManualControl = false;
static unsigned long lastCommandTime = 0;

static void applyPwm(int in1Duty, int in2Duty, int in3Duty, int in4Duty) {
  // Dung digitalWrite truc tiep 100% cong suat giong het code test tu dong da chay tot
  digitalWrite(MOTOR_IN1_PIN, in1Duty > 0 ? HIGH : LOW);
  digitalWrite(MOTOR_IN2_PIN, in2Duty > 0 ? HIGH : LOW);
  digitalWrite(MOTOR_IN3_PIN, in3Duty > 0 ? HIGH : LOW);
  digitalWrite(MOTOR_IN4_PIN, in4Duty > 0 ? HIGH : LOW);
}

void motorInit() {
  pinMode(MOTOR_IN1_PIN, OUTPUT);
  pinMode(MOTOR_IN2_PIN, OUTPUT);
  pinMode(MOTOR_IN3_PIN, OUTPUT);
  pinMode(MOTOR_IN4_PIN, OUTPUT);
  pinMode(YOLO_UNO_LED_PIN, OUTPUT);
  motorStop();
}

void motorStop() {
  currentDirection = DIR_STOP;
  currentSpeed = 0;
  isManualControl = false;
  applyPwm(0, 0, 0, 0);
  digitalWrite(YOLO_UNO_LED_PIN, LOW);
}

void motorSetCommand(int dir, int spd, bool isStream) {
  lastCommandTime = millis();
  isManualControl = !isStream;

  if (emergencyBrake) {
    Serial.println("[MOTOR CANH BAO] emergencyBrake DANG BAT! Xe bi tu choi chay!");
    motorStop();
    return;
  }

  spd = constrain(spd, 0, 100);

  if (spd == 0 || dir == DIR_STOP) {
    motorStop();
    return;
  }

  currentDirection = dir;
  currentSpeed = spd;

  switch (dir) {
    case DIR_FORWARD:
      applyPwm(255, 0, 255, 0);
      digitalWrite(YOLO_UNO_LED_PIN, HIGH);
      Serial.println("[MOTOR] >>> DANG CHAY TIEN 100% (IN1=1, IN2=0, IN3=1, IN4=0)");
      break;

    case DIR_BACKWARD:
      applyPwm(0, 255, 0, 255);
      digitalWrite(YOLO_UNO_LED_PIN, HIGH);
      Serial.println("[MOTOR] <<< DANG CHAY LUI 100% (IN1=0, IN2=1, IN3=0, IN4=1)");
      break;

    case DIR_FORWARD_LEFT:
      applyPwm(0, 0, 255, 0);
      digitalWrite(YOLO_UNO_LED_PIN, HIGH);
      Serial.println("[MOTOR] <-> RE TRAI (Banh phai tien, banh trai dung)");
      break;

    case DIR_FORWARD_RIGHT:
      applyPwm(255, 0, 0, 0);
      digitalWrite(YOLO_UNO_LED_PIN, HIGH);
      Serial.println("[MOTOR] <+> RE PHAI (Banh trai tien, banh phai dung)");
      break;

    case DIR_BACKWARD_LEFT:
      applyPwm(0, 0, 0, 255);
      digitalWrite(YOLO_UNO_LED_PIN, HIGH);
      Serial.println("[MOTOR] <-. LUI TRAI");
      break;

    case DIR_BACKWARD_RIGHT:
      applyPwm(0, 255, 0, 0);
      digitalWrite(YOLO_UNO_LED_PIN, HIGH);
      Serial.println("[MOTOR] .-> LUI PHAI");
      break;

    default:
      motorStop();
      break;
  }
}

void motorSetManualCommand(int dir, int spd) {
  motorSetCommand(dir, spd, false);
}

void motorUpdateWatchdog(float currentDistanceCm) {
  if (emergencyBrake) {
    applyPwm(0, 0, 0, 0);
    return;
  }

  // 1. Kiem tra Watchdog:
  // - Stream (Camera AI): ngat sau 400ms neu khong co goi tin tiep theo
  // - Manual (Web Portal): cho phep chay toi 15 giay an toan neu quen bam STOP
  if (currentDirection != DIR_STOP) {
    unsigned long timeout = isManualControl ? 15000 : WATCHDOG_TIMEOUT_MS;
    if (millis() - lastCommandTime > timeout) {
      motorStop();
      return;
    }
  }

  // 2. Kiem tra phanh khan cap phia truoc theo cam bien ToF (CHI phanh khi co phan cung cam bien that)
  if (sensorIsHardwareConnected() && currentDistanceCm > 0.0f && currentDistanceCm < DANGER_DISTANCE_CM) {
    if (currentDirection == DIR_FORWARD || 
        currentDirection == DIR_FORWARD_LEFT || 
        currentDirection == DIR_FORWARD_RIGHT) {
      motorStop();
      digitalWrite(BUZZER_PIN, HIGH);
      digitalWrite(LED_PIN, HIGH);
      digitalWrite(YOLO_UNO_LED_PIN, HIGH);
    }
  } else {
    // Khong o trong vung nguy hiem
    if (digitalRead(BUZZER_PIN) == HIGH && !emergencyBrake) {
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
}

void motorSetEmergencyBrake(bool brake) {
  emergencyBrake = brake;
  if (emergencyBrake) {
    motorStop();
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }
}

bool motorIsEmergencyBrake() {
  return emergencyBrake;
}

int motorGetDirection() {
  return currentDirection;
}

int motorGetSpeed() {
  return currentSpeed;
}

String motorGetStateName() {
  if (emergencyBrake) return "PHANH_KHAN_CAP";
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
