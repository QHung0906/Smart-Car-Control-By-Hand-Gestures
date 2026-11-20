#include "motor_controller.h"
#include "config.h"

static int currentDirection = DIR_STOP;
static int currentSpeed = 0;
static bool emergencyBrake = false;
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
  applyPwm(0, 0, 0, 0);
}

void motorSetCommand(int dir, int spd) {
  lastCommandTime = millis();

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
  int baseDuty = map(spd, 1, 100, 75, 255);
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
      applyPwm(innerDuty, 0, baseDuty, 0);
      break;

    case DIR_FORWARD_RIGHT:
      applyPwm(baseDuty, 0, innerDuty, 0);
      break;

    case DIR_BACKWARD_LEFT:
      applyPwm(0, innerDuty, 0, baseDuty);
      break;

    case DIR_BACKWARD_RIGHT:
      applyPwm(0, baseDuty, 0, innerDuty);
      break;

    default:
      motorStop();
      break;
  }
}

void motorUpdateWatchdog(float currentDistanceCm) {
  if (emergencyBrake) {
    applyPwm(0, 0, 0, 0);
    return;
  }

  // 1. Kiem tra Watchdog 400ms: Dung xe neu mat tin hieu tu truyen thong
  if (currentDirection != DIR_STOP) {
    if (millis() - lastCommandTime > WATCHDOG_TIMEOUT_MS) {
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
    case DIR_FORWARD: return "TIEN";
    case DIR_BACKWARD: return "LUI";
    case DIR_FORWARD_LEFT: return "TIEN_TRAI";
    case DIR_FORWARD_RIGHT: return "TIEN_PHAI";
    case DIR_BACKWARD_LEFT: return "LUI_TRAI";
    case DIR_BACKWARD_RIGHT: return "LUI_PHAI";
    default: return "DUNG";
  }
}
