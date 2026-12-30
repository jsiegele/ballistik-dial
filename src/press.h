#pragma once
#include <stdint.h>
#include <stdlib.h>

enum class Swipe { NONE, SIDEWAYS, VERTICAL };

struct Offset {
  int right, down;
};

// Vom Panel in die um quarterTurns im Uhrzeigersinn gedrehte Anzeige
static Offset toView(int dx, int dy, int quarterTurns) {
  const int along[] = {dx, dy, -dx, -dy};
  return {along[quarterTurns], along[(quarterTurns + 1) % 4]};
}

// Tippen, langes Drücken, Ziehen und Wischen, jeweils in der Mitte begonnen.
struct CenterPress {
  static const uint32_t HOLD_MS = 700;
  static const uint32_t TAP_GAP_MS = 350;  // so lange wird auf den nächsten Tipper gewartet
  static const int MAX_MOVE = 55;  // gemessen: beim Tippen rollt der Finger bis zu 45 Bildpunkte
  static const int MIN_SWIPE = 70;

  bool armed = false;
  bool touching = false;
  bool fromCenter = false;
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
      fromCenter = inCenter;
      startX = x;
      startY = y;
      startMs = nowMs;
      return false;
    }
    if (abs(x - startX) > MAX_MOVE || abs(y - startY) > MAX_MOVE) armed = false;
    if (!armed || nowMs - startMs < HOLD_MS) return false;
    armed = false;
    taps = 0;
    return true;
  }

  Swipe release(int quarterTurns, uint32_t nowMs) {
    Swipe swipe = touching && fromCenter ? swipeDirection(quarterTurns) : Swipe::NONE;
    if (touching && armed) {
      taps++;
      lastTapMs = nowMs;
    }
    touching = false;
    armed = false;
    return swipe;
  }

  Offset dragged(int quarterTurns) const { return toView(lastX - startX, lastY - startY, quarterTurns); }

  Swipe swipeDirection(int quarterTurns) const {
    Offset d = dragged(quarterTurns);
    int right = abs(d.right), down = abs(d.down);
    if (right >= MIN_SWIPE && right >= 2 * down) return Swipe::SIDEWAYS;
    if (down > MAX_MOVE && down >= right) return Swipe::VERTICAL;
    return Swipe::NONE;
  }

  // Anzahl der Tipper, sobald die Folge zu Ende ist, sonst 0
  int finishedTaps(uint32_t nowMs) {
    if (touching || taps == 0 || nowMs - lastTapMs < TAP_GAP_MS) return 0;
    int count = taps;
    taps = 0;
    return count;
  }
};
