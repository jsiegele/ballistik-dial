#pragma once
#include <math.h>

// Macht aus dem Lagesensor Vierteldrehungen: erst wenn die neue Lage deutlich ist und kurz anhält.
struct Tilt {
  static constexpr float MIN_G = 0.4f;     // flacher liegend ist "oben" nicht erkennbar
  static constexpr float SWITCH_DEG = 60;  // mehr als 45, damit es an der Grenze nicht flattert
  static const int STEADY_SAMPLES = 3;

  int turns = 0;
  int samples = 0;

  // right/up: Beschleunigung zum rechten und oberen Rand des ungedrehten Displays. true: turns ist neu
  bool update(float right, float up) {
    float deg = atan2f(right, up) * 180 / (float)M_PI;
    bool tilted = hypotf(right, up) >= MIN_G && fabsf(remainderf(deg - turns * 90, 360)) > SWITCH_DEG;
    samples = tilted ? samples + 1 : 0;
    if (samples < STEADY_SAMPLES) return false;
    samples = 0;
    turns = ((int)lroundf(deg / 90) + 4) % 4;
    return true;
  }

  // Neigung der gedrehten Anzeige: positiv, wenn ihr oberer Rand höher liegt als der untere
  float elevationDeg(float right, float up, float out) const {
    const float along[] = {up, right, -up, -right};
    const float across[] = {right, up, right, up};
    return atan2f(along[turns], hypotf(across[turns], out)) * 180 / (float)M_PI;
  }
};
