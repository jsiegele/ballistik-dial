#pragma once
#include "ballistics.h"
#include "controls.h"

void screenBegin();
void showRing(float fingerDeg, bool turning);
void showShot(const Controls &controls, const Shot &shot);
void showSummary(const Controls &controls);
void showList(const Controls &controls, int draggedDown);
void showProfiles(const Controls &controls, int draggedDown);
void showEdit(const Controls &controls);
void showTilt(int deg, bool sensorOk);  // gemessene Neigung beim Einstellen des Winkels
void showAsk();  // darf sich das Handy verbinden?
void showPhone(bool on, bool connected);
