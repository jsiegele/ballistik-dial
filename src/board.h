#pragma once
#include <stdint.h>

void sensorsBegin();
bool readTouch(int *x, int *y);
// Beschleunigung in g, Achsen wie am Sensor
bool readAcceleration(float g[3]);
