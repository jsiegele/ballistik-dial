#pragma once
#include "ballistics.h"
#include "controls.h"

void screenBegin();
void showRing(float fingerDeg, bool turning);
void showShot(const Controls &controls, const Shot &shot);
void showList(const Controls &controls);
void showTilt(int deg, bool sensorOk);  // gemessene Neigung in der Winkel-Zeile
