#include "motor_controller.h"
#include "config.h"

static int currentDirection = DIR_STOP;
static int currentSpeed = 0;
static bool emergencyBrake = false;
static bool isManualControl = false;
static unsigned long lastCommandTime = 0;

static void applyPwm(int in1Duty, int in2Duty, int in3Duty, int in4Duty) {
  analogWrite(MOTOR_IN1_PIN, constrain(in1Duty, 0, 255));
  analogWrite(MOTOR_IN2_PIN, constrain(in2Duty, 0, 255));
  analogWrite(MOTOR_IN3_PIN, constrain(in3Duty, 0, 255));
  analogWrite(MOTOR_IN4_PIN, constrain(in4Duty, 0, 255));
}

void motorInit() {
  pinMode(MOTOR_IN1_PIN, OUTPUT);
  pinMode(MOTOR_IN2_PIN, OUTPUT);
  pinMode(MOTOR_IN3_PIN, OUTPUT);
  pinMode(MOTOR_IN4_PIN, OUTPUT);
  motorStop();
}

void motorStop() {
  currentDirection = DIR_STOP;
  currentSpeed = 0;
  isManualControl = false;
  applyPwm(0, 0, 0, 0);
}

void motorSetCommand(int dir, int spd, bool isStream) {
  lastCommandTime = millis();
  isManualControl = !isStream;

  if (emergencyBrake) {
    motorStop();
    return;
  }

  spd = constrain(spd, 0, 100);

  if (spd == 0 || dir == DIR_STOP) {
    motorStop();
    return;
  }

  // Tinh toan duty PWM voi nguong khoi dong toi thieu cho dong co giam toc TT
  int baseDuty = map(spd, 1, 100, 100, 255);
  int innerDuty = (int)(baseDuty * TURN_INNER_RATIO);

  currentDirection = dir;
  currentSpeed = spd;

  switch (dir) {
    case DIR_FORWARD:
      applyPwm(baseDuty, 0, baseDuty, 0);
      break;

    case DIR_BACKWARD:
      applyPwm(0, baseDuty, 0, baseDuty);
      break;

    case DIR_FORWARD_LEFT:
      // Re trai kieu xe tang/4WD: Banh phai tien 100%, banh trai dung lam truc xoay
      applyPwm(0, 0, baseDuty, 0);
      break;

    case DIR_FORWARD_RIGHT:
      // Re phai kieu xe tang/4WD: Banh trai tien 100%, banh phai dung lam truc xoay
      applyPwm(baseDuty, 0, 0, 0);
      break;

    case DIR_BACKWARD_LEFT:
      // Lui trai: Banh phai lui 100%, banh trai dung
      applyPwm(0, 0, 0, baseDuty);
      break;

    case DIR_BACKWARD_RIGHT:
      // Lui phai: Banh trai lui 100%, banh phai dung
      applyPwm(0, baseDuty, 0, 0);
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

  // 2. Kiem tra phanh khan cap phia truoc theo cam bien ToF
  if (currentDistanceCm > 0.0f && currentDistanceCm < DANGER_DISTANCE_CM) {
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
