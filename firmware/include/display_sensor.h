#ifndef DISPLAY_SENSOR_H
#define DISPLAY_SENSOR_H

#include <Arduino.h>

void sensorInit();
void sensorUpdate(const String& ipStr, const String& motionStr, int speedPct);
float sensorGetDistance();
bool sensorIsHardwareConnected();
bool displayIsHardwareConnected();
bool sensorIsTinymlCrash();
void sensorFlushTinymlWindow();
const char* sensorGetTinymlLabel();

#endif // DISPLAY_SENSOR_H
