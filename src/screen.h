#pragma once
#include "ballistics.h"
#include "controls.h"

void screenBegin();
void showRing(float fingerDeg, bool turning);
void showShot(const Controls &controls, const Shot &shot);
// Einer der Schritte Profil, Luftdruck, Entfernung, Winkel
void showStep(const Controls &controls);
void showSummary(const Controls &controls);
void showTilt(int deg, bool sensorOk);  // gemessene Neigung im Winkel-Schritt
