#ifndef MOTOR_CONTROLLER_H
#define MOTOR_CONTROLLER_H

#include <Arduino.h>

void motorInit();
void motorSetCommand(int dir, int spd, bool isStream = true);
void motorSetManualCommand(int dir, int spd);
void motorStop();
void motorUpdateWatchdog(float currentDistanceCm);
void motorSetEmergencyBrake(bool brake);
bool motorIsEmergencyBrake();
bool motorIsManualControl();
bool motorIsAutoAvoiding();
bool motorIsAutoLocked();
int motorGetDirection();
int motorGetSpeed();
String motorGetStateName();

#endif // MOTOR_CONTROLLER_H
