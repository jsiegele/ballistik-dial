// Bedienung siehe controls.h
#include <Arduino.h>
#include <Preferences.h>
#include <lvgl.h>
#include "board.h"
#include "controls.h"
#include "display.h"
#include "other_app.h"
#include "phone.h"
#include "press.h"
#include "screen.h"
#include "tilt.h"
#include "upload.h"

static Preferences storage;
static Ring ring;
static CenterPress center;
static Controls controls;
static Tilt tilt;
static float barrelAngle = 0;  // zum Profil appliedProfile
static int appliedProfile = -1;
static int appliedBrightness = -1;
static ProfileUpload upload;
static String savedProfile;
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

static void updatePhone() {
  if (controls.editing(Row::PHONE)) showPhone(controls.phone, phoneConnected());
}

static Shot calculate() {
  const Profile &profile = profiles.items[controls.profile];
  if (controls.profile != appliedProfile) {
    appliedProfile = controls.profile;
    barrelAngle = zeroAngle(profile);
  }
  return solve(profile, barrelAngle, {(float)controls.distance, (float)controls.angle, (float)controls.pressure, (float)controls.temperature});
}

static void applyBrightness() {
  static const uint8_t LEVELS[] = {80, 140, 255};  // auch die dunkelste bleibt bei Tag lesbar
  if (controls.brightness == appliedBrightness) return;
  appliedBrightness = controls.brightness;
  setBrightness(LEVELS[appliedBrightness]);
}

static int findProfile(const char *name) {
  for (int i = 0; i < profiles.count; i++) {
    if (strcmp(name, profiles.items[i].name) == 0) return i;
  }
  return 0;
}

static void loadProfiles() {
  ProfileList saved;
  if (storage.getBytes("profile1", &saved, sizeof(saved)) == sizeof(saved)) profiles = saved;
  savedProfile = storage.getString("profilname", "");
  controls.selectProfile(findProfile(savedProfile.c_str()));
}

static void saveProfile() {
  const char *name = profiles.items[controls.profile].name;
  if (savedProfile == name) return;
  savedProfile = name;
  storage.putString("profilname", name);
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
  phoneSwitch(controls.phone);
  if (controls.page != Page::EDIT) {  // erst bestätigt, nicht bei jeder Raste
    savePressure();
    saveProfile();
  }
  Shot shot = calculate();
  phoneSend({controls, shot});
  if (controls.scrollable()) {
    showScrolled(0);
    return;
  }
  switch (controls.page) {
    case Page::ASK: showAsk(); break;
    case Page::SUMMARY: showSummary(controls); break;
    case Page::EDIT:
      showEdit(controls);
      updateTilt();
      updatePhone();
      break;
    default:
      showShot(controls, shot);
      Serial.printf("%s, %d m, %d Grad, %d hPa, %d C: %.2f Klicks, %.1f cm\n", profiles.items[controls.profile].name, controls.distance, controls.angle,
                    controls.pressure, controls.temperature, toClicks(profiles.items[controls.profile], shot.elevationMrad), shot.dropCm);
  }
}

static void replaceProfiles(const char *command) {
  String current = profiles.items[controls.profile].name;
  if (upload.commit(command, &profiles)) {
    storage.putBytes("profile1", &profiles, sizeof(profiles));
    appliedProfile = -1;
    controls.selectProfile(findProfile(current.c_str()));
  }
  phoneSendProfiles();  // auch nach einem Fehler: die App sieht, was wirklich gespeichert ist
  updateScreen();
}

static void handlePhone() {
  char command[COMMAND_SIZE];
  if (phoneReceive(command)) {
    if (strncmp(command, "put ", 4) == 0) upload.put(command);
    if (strncmp(command, "commit ", 7) == 0) replaceProfiles(command);
  }
  if (phoneAsking() != (controls.page == Page::ASK)) {
    controls.page = phoneAsking() ? Page::ASK : Page::SHOOT;
    updateScreen();
  }
  phoneLoop();
}

static void finishTaps(int count, int below) {
  if (controls.page == Page::ASK) {
    phoneAnswer(true);
    return;  // handlePhone() schließt die Frage
  }
  controls.taps(count, below);
  updateScreen();
}

static void finishSwipe(int draggedDown) {
  if (controls.page == Page::ASK) {
    phoneAnswer(false);
    return;
  }
  controls.scroll(draggedDown);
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
    if (center.release(tilt.turns, now)) finishSwipe(center.dragged(tilt.turns).down);
    else if (controls.scrollable()) showScrolled(0);  // angefangenes Ziehen zurücknehmen
  }
  int count = center.finishedTaps(now);
  if (count > 0) finishTaps(count, toView(center.lastX - Ring::CENTER, center.lastY - Ring::CENTER, tilt.turns).down);
  showRing(ring.dotDeg - tilt.turns * 90, ring.turning);
}

// Prüft die Rechnung auf dem Chip selbst; Sollwerte aus Strelok Pro: 29, 36, 29, 23 Klicks
static void printSelfTest() {
  struct { int profile; float distance, look; } shots[] = {{0, 437, -3}, {0, 500, 16}, {1, 500, 16}, {2, 500, 16}};
  for (auto &s : shots) {
    const Profile &p = BUILT_IN.items[s.profile];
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

// Fernbedienung zum Prüfen: 1-3 = so oft tippen, + und - = eine Raste, H = lang drücken, O und U = nach oben und unten wischen, Z = Liste halb gezogen, B = andere App, S = Foto
static void handleSerial() {
  if (!Serial.available()) return;
  char command = Serial.read();
  if (command >= '1' && command <= '3') finishTaps(command - '0', 0);
  if (command == 'H') finishHold();
  if (command == 'O') finishSwipe(-80);
  if (command == 'U') finishSwipe(80);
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
  loadProfiles();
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
    updatePhone();
  }
#ifdef SCREENSHOT
  handleSerial();
#endif
  handlePhone();
  lv_timer_handler();
  delay(1);
}
