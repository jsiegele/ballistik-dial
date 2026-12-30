#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

struct Turn {
  int detents;  // im Uhrzeigersinn positiv
  bool fast;
};

// Touch-Ring am Displayrand: Winkeländerung des Fingers wird in Rasten gezählt.
struct Ring {
  static constexpr float CENTER = 232.5f;
  static constexpr float INNER_RADIUS = 165.0f;   // nur hier außen darf eine Drehung beginnen
  static constexpr float RELEASE_RADIUS = 60.0f;  // näher an der Mitte springt der Winkel
  static constexpr uint32_t FAST_DETENT_MS = 40;  // schneller als das: große Schritte

  float dotDeg = 0;  // Punkt im Ring: bewegt sich nur mit einer Raste, nicht schon beim Berühren
  float fingerDeg = 0;
  bool touching = false;
  bool turning = false;
  float restDeg = 0;
  uint32_t lastDetentMs = 0;

  static float radius(int x, int y) { return hypotf(x - CENTER, y - CENTER); }
  // 0° oben, im Uhrzeigersinn
  static float angle(int x, int y) { return atan2f(x - CENTER, CENTER - y) * 180.0f / (float)M_PI; }

  void release() {
    touching = false;
    turning = false;
  }

  Turn touch(int x, int y, float detentDeg, uint32_t nowMs) {
    float deg = angle(x, y);
    if (!touching) {
      touching = true;
      turning = radius(x, y) >= INNER_RADIUS;
      restDeg = 0;
      lastDetentMs = nowMs;
      fingerDeg = deg;
      return {0, false};
    }
    if (radius(x, y) < RELEASE_RADIUS) turning = false;
    if (!turning) return {0, false};

    float delta = deg - fingerDeg;
    if (delta > 180) delta -= 360;
    if (delta < -180) delta += 360;
    fingerDeg = deg;
    restDeg += delta;

    int detents = (int)(restDeg / detentDeg);
    if (detents == 0) return {0, false};
    restDeg -= detents * detentDeg;
    bool fast = (nowMs - lastDetentMs) / (uint32_t)abs(detents) < FAST_DETENT_MS;
    lastDetentMs = nowMs;
    dotDeg = deg;
    return {detents, fast};
  }
};
