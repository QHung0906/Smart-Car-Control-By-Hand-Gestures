#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include <Arduino.h>

void webPortalInit();
void webPortalHandle();
void webPortalSetDistance(float cm);
float webPortalGetDistance();
bool webPortalIsEmergencyBrake();
String getLocalIP();

#endif // WEB_PORTAL_H
