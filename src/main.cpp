// Bedienung siehe controls.h
#include <Arduino.h>
#include <Preferences.h>
#include <lvgl.h>
#include "board.h"
#include "controls.h"
#include "display.h"
#include "other_app.h"
#include "press.h"
#include "screen.h"
#include "tilt.h"

static Preferences storage;
static Ring ring;
static CenterPress center;
static Controls controls;
static Tilt tilt;
static float barrelAngle = 0;  // zum Profil appliedProfile
static int appliedProfile = -1;
static int appliedBrightness = -1;

static bool measureTilt(int *deg) {
  float g[3];
  if (!readAcceleration(g)) return false;
  *deg = lroundf(tilt.elevationDeg(g[0], -g[1], g[2]));
  return true;
}

static void updateRotation() {
  float g[3];
  if (!controls.mayRotate() || !readAcceleration(g) || !tilt.update(g[0], -g[1])) return;
  setRotation(tilt.turns);
}

static void updateTilt() {
  if (!controls.angleSelected()) return;
  int deg = 0;
  bool ok = measureTilt(&deg);
  showTilt(deg, ok);
}

static void applyProfile() {
  if (controls.profile == appliedProfile) return;
  appliedProfile = controls.profile;
  barrelAngle = zeroAngle(PROFILES[appliedProfile]);
  storage.putInt("profil", appliedProfile);
}

static void applyBrightness() {
  static const uint8_t LEVELS[] = {80, 140, 255};  // auch die dunkelste bleibt bei Tag lesbar
  if (controls.brightness == appliedBrightness) return;
  appliedBrightness = controls.brightness;
  setBrightness(LEVELS[appliedBrightness]);
}

static void updateScreen() {
  applyBrightness();
  if (controls.listOpen) {
    showList(controls);
    updateTilt();
    return;
  }
  applyProfile();
  const Profile &profile = PROFILES[controls.profile];
  Shot shot = solve(profile, barrelAngle, {(float)controls.distance, (float)controls.angle, (float)controls.pressure});
  showShot(controls, shot);
  Serial.printf("%s, %d m, %d Grad, %d hPa: %.2f Klicks, %.1f cm\n", profile.name, controls.distance, controls.angle,
                controls.pressure, toClicks(profile, shot.elevationMrad), shot.dropCm);
}

static void finishTaps(int count) {
  controls.taps(count);
  updateScreen();
}

static void finishSwipe(Swipe direction) {
  controls.swipe(direction);
  updateScreen();
}

static void finishHold() {
  int deg = controls.angle;  // ohne Sensor bleibt der Winkel, wie er ist
  measureTilt(&deg);
  controls.hold(deg);
  updateScreen();
}

static void handleTouch() {
  static int misses = 0;
  int x, y;
  uint32_t now = millis();
  if (readTouch(&x, &y)) {
    misses = 0;
    if (controls.ringActive()) {  // bei "Fertig" soll auch der Punkt stehen bleiben
      Turn turn = ring.touch(x, y, controls.detentDeg(), now);
      if (turn.detents != 0) {
        controls.turn(turn);
        updateScreen();
      }
    }
    if (center.touch(x, y, Ring::radius(x, y) < Ring::INNER_RADIUS, now)) finishHold();
  } else if (++misses == 3) {  // der Touch-Chip lässt vereinzelt eine Abfrage aus
    ring.release();
#ifdef SCREENSHOT
    if (center.touching) {
      float g[3] = {0, 0, 0};
      readAcceleration(g);
      Serial.printf("FINGER von %d,%d nach %d,%d Drehung %d, g %.2f %.2f %.2f\n", center.startX, center.startY, center.lastX, center.lastY, tilt.turns, g[0], g[1], g[2]);
    }
#endif
    Swipe swipe = center.release(tilt.turns, now);
    if (swipe != Swipe::NONE) {
      finishSwipe(swipe);
      Serial.printf("Wisch nach %s, Zeile %d\n", swipe == Swipe::UP ? "oben" : "unten", (int)controls.row);
    }
  }
  int count = center.finishedTaps(now);
  if (count > 0) finishTaps(count);
  showRing(ring.dotDeg - tilt.turns * 90, ring.turning);
}

// Prüft die Rechnung auf dem Chip selbst; Sollwerte aus Strelok Pro: 29, 36, 29, 23 Klicks
static void printSelfTest() {
  struct { int profile; float distance, look; } shots[] = {{1, 437, -3}, {1, 500, 16}, {2, 500, 16}, {3, 500, 16}};
  for (auto &s : shots) {
    const Profile &p = PROFILES[s.profile];
    Shot shot = solve(p, zeroAngle(p), {s.distance, s.look, 850});
    Serial.printf("Selbsttest %s %.0f m: %.2f Klicks\n", p.name, s.distance, toClicks(p, shot.elevationMrad));
  }
}

#ifdef SCREENSHOT
static void sendScreenshot() {
  uint32_t size = lv_snapshot_buf_size_needed(lv_scr_act(), LV_IMG_CF_TRUE_COLOR);
  uint8_t *pixels = (uint8_t *)ps_malloc(size);
  lv_img_dsc_t image;
  lv_snapshot_take_to_buf(lv_scr_act(), LV_IMG_CF_TRUE_COLOR, &image, pixels, size);
  Serial.printf("FOTO %lu\n", (unsigned long)size);
  for (uint32_t sent = 0; sent < size;) sent += Serial.write(pixels + sent, min(size - sent, (uint32_t)1024));
  free(pixels);
}

// Fernbedienung zum Prüfen: 1-3 = so oft tippen, + und - = eine Raste, H = lang drücken, O und U = nach oben und unten wischen, B = andere App, S = Foto
static void handleSerial() {
  if (!Serial.available()) return;
  char command = Serial.read();
  if (command >= '1' && command <= '3') finishTaps(command - '0');
  if (command == 'H') finishHold();
  if (command == 'O') finishSwipe(Swipe::UP);
  if (command == 'U') finishSwipe(Swipe::DOWN);
  if (command == '+' || command == '-') {
    controls.turn({command == '+' ? 1 : -1, false});
    updateScreen();
  }
  if (command == 'B') startOtherApp();
  if (command == 'S') sendScreenshot();
}
#endif

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BUTTON, INPUT_PULLUP);
  displayBegin();
  sensorsBegin();  // erst danach: der Display-Reset setzt auch den Touch-Chip zurück
  screenBegin();
  printSelfTest();
  storage.begin("ballistik");
  int saved = storage.getInt("profil", 0);
  controls.selectProfile(saved < PROFILE_COUNT ? saved : 0);
  updateScreen();
}

void loop() {
  static uint32_t lastMs = millis(), lastTouchMs = 0, lastTiltMs = 0;
  uint32_t now = millis();
  lv_tick_inc(now - lastMs);
  lastMs = now;
  if (now - lastTouchMs >= 10) {
    lastTouchMs = now;
    handleTouch();
    handleAppButton();
  }
  if (now - lastTiltMs >= 200) {
    lastTiltMs = now;
    updateRotation();
    updateTilt();
  }
#ifdef SCREENSHOT
  handleSerial();
#endif
  lv_timer_handler();
  delay(1);
}
