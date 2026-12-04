#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include <Arduino.h>

void webPortalInit();
void webPortalHandle();
void webPortalSetDistance(float cm);
float webPortalGetDistance();
bool webPortalIsEmergencyBrake();
String getLocalIP();

extern float g_dangerDistanceCm;
extern float g_turnInnerRatio;
extern unsigned long g_watchdogTimeoutMs;
extern int g_manualSpeed;

#endif // WEB_PORTAL_H
