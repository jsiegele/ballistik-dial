#pragma once
#include <stdint.h>
#include <stdlib.h>

enum class Swipe { NONE, LEFT, RIGHT };

// Tippen, langes Drücken und seitliches Wischen, jeweils in der Mitte begonnen.
struct CenterPress {
  static const uint32_t HOLD_MS = 700;
  static const uint32_t TAP_GAP_MS = 350;  // so lange wird auf den nächsten Tipper gewartet
  static const int MAX_MOVE = 55;  // gemessen: beim Tippen rollt der Finger bis zu 45 Bildpunkte
  static const int MIN_SWIPE = 70;

  bool armed = false;
  bool touching = false;
  bool maySwipe = false;
  int startX = 0, startY = 0, lastX = 0, lastY = 0;
  uint32_t startMs = 0;
  int taps = 0;
  uint32_t lastTapMs = 0;

  // true, sobald lang genug gedrückt wurde (einmal je Druck)
  bool touch(int x, int y, bool inCenter, uint32_t nowMs) {
    lastX = x;
    lastY = y;
    if (!touching) {
      touching = true;
      armed = inCenter;
      maySwipe = inCenter;
      startX = x;
      startY = y;
      startMs = nowMs;
      return false;
    }
    if (abs(x - startX) > MAX_MOVE || abs(y - startY) > MAX_MOVE) armed = false;
    if (!armed || nowMs - startMs < HOLD_MS) return false;
    armed = false;
    maySwipe = false;
    taps = 0;
    return true;
  }

  // quarterTurns: so weit ist die Anzeige im Uhrzeigersinn gedreht
  Swipe release(int quarterTurns, uint32_t nowMs) {
    Swipe swipe = touching && maySwipe ? swipeDirection(quarterTurns) : Swipe::NONE;
    if (touching && armed) {
      taps++;
      lastTapMs = nowMs;
    }
    touching = false;
    armed = false;
    return swipe;
  }

  Swipe swipeDirection(int quarterTurns) const {
    int dx = lastX - startX, dy = lastY - startY;
    const int along[] = {dx, dy, -dx, -dy};
    int right = along[quarterTurns];
    int across = quarterTurns % 2 == 0 ? dy : dx;
    if (abs(right) < MIN_SWIPE || abs(right) < 2 * abs(across)) return Swipe::NONE;
    return right > 0 ? Swipe::RIGHT : Swipe::LEFT;
  }

  // Anzahl der Tipper, sobald die Folge zu Ende ist, sonst 0
  int finishedTaps(uint32_t nowMs) {
    if (touching || taps == 0 || nowMs - lastTapMs < TAP_GAP_MS) return 0;
    int count = taps;
    taps = 0;
    return count;
  }
};
