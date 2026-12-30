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
static int savedPressure = 0;  // 0 = noch nie von Hand gestellt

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
  storage.putString("profilname", PROFILES[appliedProfile].name);
}

static void applyBrightness() {
  static const uint8_t LEVELS[] = {80, 140, 255};  // auch die dunkelste bleibt bei Tag lesbar
  if (controls.brightness == appliedBrightness) return;
  appliedBrightness = controls.brightness;
  setBrightness(LEVELS[appliedBrightness]);
}

static int savedProfile() {
  String name = storage.getString("profilname", "");
  for (int i = 0; i < PROFILE_COUNT; i++) {
    if (name == PROFILES[i].name) return i;
  }
  return 0;
}

static void loadPressure() {
  savedPressure = storage.getInt("luftdruck", 0);
  if (savedPressure != 0) controls.setPressure(savedPressure);
}

static void savePressure() {
  if (!controls.pressureSet || controls.pressure == savedPressure) return;
  savedPressure = controls.pressure;
  storage.putInt("luftdruck", savedPressure);
}

static void showScrolled(int draggedDown) {
  if (controls.page == Page::LIST) showList(controls, draggedDown);
  else showProfiles(controls, draggedDown);
}

static void updateScreen() {
  applyBrightness();
  if (controls.page != Page::EDIT) savePressure();  // erst bestätigt, nicht bei jeder Raste
  if (controls.page == Page::SUMMARY) {
    showSummary(controls);
    return;
  }
  if (controls.scrollable()) {
    showScrolled(0);
    return;
  }
  if (controls.page == Page::EDIT) {
    showEdit(controls);
    updateTilt();
    return;
  }
  applyProfile();
  const Profile &profile = PROFILES[controls.profile];
  Shot shot = solve(profile, barrelAngle, {(float)controls.distance, (float)controls.angle, (float)controls.pressure, (float)controls.temperature});
  showShot(controls, shot);
  Serial.printf("%s, %d m, %d Grad, %d hPa, %d C: %.2f Klicks, %.1f cm\n", profile.name, controls.distance, controls.angle,
                controls.pressure, controls.temperature, toClicks(profile, shot.elevationMrad), shot.dropCm);
}

static void finishTaps(int count, int below) {
  controls.taps(count, below);
  updateScreen();
}

static void finishSwipe(Swipe direction, int draggedDown) {
  if (direction == Swipe::SIDEWAYS) controls.swipeSideways();
  if (direction == Swipe::VERTICAL) controls.scroll(draggedDown);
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
    if (controls.ringActive()) {  // wo es nichts zu stellen gibt, soll auch der Punkt stehen bleiben
      Turn turn = ring.touch(x, y, controls.detentDeg(), now);
      if (turn.detents != 0) {
        controls.turn(turn);
        updateScreen();
      }
    }
    if (center.touch(x, y, Ring::radius(x, y) < Ring::INNER_RADIUS, now)) finishHold();
    if (controls.scrollable() && center.fromCenter) {
      Offset d = center.dragged(tilt.turns);
      showScrolled(abs(d.down) >= abs(d.right) ? d.down : 0);
    }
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
    if (swipe == Swipe::NONE && controls.scrollable()) showScrolled(0);  // angefangenes Ziehen zurücknehmen
    if (swipe != Swipe::NONE) {
      finishSwipe(swipe, center.dragged(tilt.turns).down);
      Serial.printf("Wisch %s, Seite %d, Zeile %d\n", swipe == Swipe::SIDEWAYS ? "seitlich" : "senkrecht", (int)controls.page, (int)controls.row);
    }
  }
  int count = center.finishedTaps(now);
  if (count > 0) finishTaps(count, toView(center.lastX - Ring::CENTER, center.lastY - Ring::CENTER, tilt.turns).down);
  showRing(ring.dotDeg - tilt.turns * 90, ring.turning);
}

// Prüft die Rechnung auf dem Chip selbst; Sollwerte aus Strelok Pro: 29, 36, 29, 23 Klicks
static void printSelfTest() {
  struct { int profile; float distance, look; } shots[] = {{0, 437, -3}, {0, 500, 16}, {1, 500, 16}, {2, 500, 16}};
  for (auto &s : shots) {
    const Profile &p = PROFILES[s.profile];
    Shot shot = solve(p, zeroAngle(p), {s.distance, s.look, 850, 15});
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

// Fernbedienung zum Prüfen: 1-3 = so oft tippen, + und - = eine Raste, H = lang drücken, O und U = nach oben und unten wischen, W = seitlich, Z = Liste halb gezogen, B = andere App, S = Foto
static void handleSerial() {
  if (!Serial.available()) return;
  char command = Serial.read();
  if (command >= '1' && command <= '3') finishTaps(command - '0', 0);
  if (command == 'H') finishHold();
  if (command == 'O') finishSwipe(Swipe::VERTICAL, -80);
  if (command == 'U') finishSwipe(Swipe::VERTICAL, 80);
  if (command == 'W') finishSwipe(Swipe::SIDEWAYS, 0);
  if (command == 'Z') showScrolled(-32);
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
  controls.selectProfile(savedProfile());
  loadPressure();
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
