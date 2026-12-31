// c++ -std=c++17 test/phone_test.cpp src/ballistics.cpp -o /tmp/t && /tmp/t
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "../src/live_state.h"
#include "../src/upload.h"

// Wie die App sie schickt, siehe test/dial.test.mjs dort
static const char *PUT = "put 0 G7 0.223 790 15 0.6 4.5 100 4 10 950 moa 0.25 .308 Win Öffi 1";

static void testUpload() {
  ProfileUpload upload;
  ProfileList list = BUILT_IN;
  upload.put(PUT);
  assert(!upload.commit("commit 2", &list) && list.count == 3);  // unvollständig: alte Liste bleibt
  assert(!upload.commit("commit 1", &list));                     // nach einem Fehler wieder von vorn
  upload.put(PUT);
  upload.put("put 1 G1 0.5 800 15 0 5 200 0 15 850 mrad 0.1 B");
  assert(upload.commit("commit 2", &list) && list.count == 2);
  const Profile &p = list.items[0];
  assert(strcmp(p.name, ".308 Win Öffi 1") == 0 && p.dragModel == DragModel::G7 && p.clickUnit == ClickUnit::MOA);
  assert(p.bc == 0.223f && p.v0 == 790 && p.v0TempC == 15 && p.powderSens == 0.6f && p.sightHeightCm == 4.5f && p.zeroRangeM == 100);
  assert(p.zeroHeightCm == 4 && p.zeroTempC == 10 && p.zeroPressureHpa == 950 && p.clickValue == 0.25f);
  assert(!upload.commit("commit 0", &list) && !upload.commit("commit 99", &list) && !upload.commit("commit", &list));
}

static void testRejected() {
  int slot;
  Profile p;
  assert(parsePut(PUT, &slot, &p));
  for (const char *line : {
           "put 8 G7 0.223 790 15 0 4.5 100 4 10 950 moa 0.25 Platz",
           "put -1 G7 0.223 790 15 0 4.5 100 4 10 950 moa 0.25 Platz",
           "put 0 G2 0.223 790 15 0 4.5 100 4 10 950 moa 0.25 Modell",
           "put 0 G7 0.223 790 15 0 4.5 100 4 10 950 cm 0.25 Einheit",
           "put 0 G7 0 790 15 0 4.5 100 4 10 950 moa 0.25 BC",
           "put 0 G7 nan 790 15 0 4.5 100 4 10 950 moa 0.25 NaN",
           "put 0 G7 0.223 9000 15 0 4.5 100 4 10 950 moa 0.25 V0",
           "put 0 G7 0.223 790 15 0 4.5 100 4 10 950 moa 0.25 ",
           "put 0 G7 0.223 790 15 0 4.5 100 4 10 950 moa 0.25 An\"führung",
           "put 0 G7 0.223 790 15 0 4.5 100 4 10 950 moa 0.25 ein Name mit mehr als einunddreißig Bytes",
           "put 0 G7 0.223", "put", ""}) assert(!parsePut(line, &slot, &p));
}

static void testMessages() {
  char text[MESSAGE_SIZE];
  LiveState s = {Controls(), {}};
  s.shown.distance = 437;
  s.shown.angle = -3;
  s.shown.pressure = 850;
  s.shot = solve(profiles.items[0], zeroAngle(profiles.items[0]), {437, -3, 850, 15});
  formatLiveState(s, text);
  puts(text);  // beide Zeilen sind die Beispiele im Test der App
  formatProfile(0, text);
  puts(text);
  Profile longest = {"1234567890123456789012345678901", DragModel::G7, 1.5, 1500, 20, 600, -30, -40, 1100, ClickUnit::MRAD, 1, -40, -5};
  profiles.items[0] = longest;
  formatProfile(0, text);
  assert(strlen(text) < 300 && text[strlen(text) - 1] == '}');
  profiles = BUILT_IN;
}

int main() {
  testUpload();
  testRejected();
  testMessages();
  puts("Handy: alles ok");
}
