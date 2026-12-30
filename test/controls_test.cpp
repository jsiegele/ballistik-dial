// c++ -std=c++17 test/controls_test.cpp -o /tmp/controls_test && /tmp/controls_test
#include <cassert>
#include <cstdio>
#include "../src/controls.h"
#include "../src/press.h"

static void drag(Controls &c, float from, float to, float degPerSecond, float radius = 210) {
  Ring ring;
  int steps = lroundf(fabsf(to - from) / degPerSecond * 100);
  for (int i = 0; i <= steps; i++) {
    float rad = (from + (to - from) * i / steps) * (float)M_PI / 180;
    c.turn(ring.touch(lroundf(Ring::CENTER + radius * sinf(rad)), lroundf(Ring::CENTER - radius * cosf(rad)), c.detentDeg(), i * 10));
  }
}

static int distanceAfter(float from, float to, float degPerSecond, float radius = 210) {
  Controls c;
  drag(c, from, to, degPerSecond, radius);
  return c.distance;
}

static void testRing() {
  assert(distanceAfter(0, 63, 60) == 250);     // 5 Rasten im Uhrzeigersinn
  assert(distanceAfter(0, -63, 60) == 150);
  assert(distanceAfter(150, 213, 60) == 250);  // über den Sprung bei 180°
  assert(distanceAfter(0, 363, 90) == 500);    // eine Umdrehung = 300 m
  assert(distanceAfter(0, 63, 600) > 350);     // schnell: 50-m-Schritte
  assert(distanceAfter(0, 720, 600) == 1000);
  assert(distanceAfter(0, -720, 600) == 50);
  assert(distanceAfter(0, 90, 60, 120) == 200);  // Beginn in der Mitte verstellt nichts
}

static void testDot() {
  Ring ring;
  ring.touch(232, 400, DETENT_DEG, 0);  // Mitte
  ring.release();
  ring.touch(442, 232, DETENT_DEG, 100);  // Ring nur berührt
  ring.touch(442, 236, DETENT_DEG, 200);
  assert(ring.dotDeg == 0);
  ring.touch(420, 330, DETENT_DEG, 400);
  assert(ring.dotDeg > 90);
}

static void testSetup() {
  Controls c;
  c.selectProfile(0);
  c.taps(1);
  assert(c.step == Step::SHOOT);  // einmal tippen tut nichts
  c.taps(3);
  assert(c.step == Step::PROFILE && c.setup);
  drag(c, 0, 75, 60);
  assert(c.profile == 2 && c.pressure == 850);  // Luftdruck vom Einschießen des neuen Profils
  drag(c, 0, -111, 60);
  assert(c.profile == 3);  // rückwärts über den Anfang hinaus
  c.taps(1);
  assert(c.step == Step::PRESSURE);
  drag(c, 0, 63, 60);
  assert(c.pressure == 855);
  c.taps(1);
  assert(c.step == Step::DISTANCE);
  drag(c, 0, 63, 60);
  assert(c.distance == 250);
  c.taps(1);
  assert(c.step == Step::ANGLE);
  drag(c, 0, -63, 60);
  assert(c.angle == -5);
  c.hold(17);
  assert(c.angle == 17);
  c.taps(1);
  assert(c.step == Step::SUMMARY && c.mayRotate());
  c.taps(1);
  c.hold(5);
  drag(c, 0, 63, 60);
  assert(c.step == Step::SUMMARY && c.profile == 3 && c.pressure == 855 && c.distance == 250 && c.angle == 17);
  c.swipe(Swipe::LEFT);
  assert(c.step == Step::ANGLE);  // zurück zum Ändern
  c.swipe(Swipe::RIGHT);
  c.swipe(Swipe::RIGHT);
  assert(c.step == Step::SHOOT);
  drag(c, 0, 63, 60);
  assert(c.distance == 300 && c.angle == 17 && c.pressure == 855 && c.profile == 3);
  c.hold(0);
  assert(c.profile == 0 && c.pressure == 855 && c.angle == 17);  // eigener Luftdruck bleibt
}

static void testBack() {
  Controls c;
  c.swipe(Swipe::RIGHT);
  assert(c.step == Step::SHOOT);  // Wischen wirkt nur im Ablauf
  c.taps(3);
  c.swipe(Swipe::RIGHT);
  c.swipe(Swipe::RIGHT);
  assert(c.step == Step::DISTANCE);
  c.swipe(Swipe::LEFT);
  assert(c.step == Step::PRESSURE);
  c.swipe(Swipe::LEFT);
  c.swipe(Swipe::LEFT);
  assert(c.step == Step::SHOOT);
  c.taps(2);
  c.swipe(Swipe::LEFT);
  assert(c.step == Step::SHOOT);
}

static Swipe swipe(int dx, int dy, int turns, bool inCenter = true) {
  CenterPress p;
  p.touch(230, 230, inCenter, 0);
  p.touch(230 + dx, 230 + dy, inCenter, 150);
  Swipe result = p.release(turns, 200);
  assert(p.finishedTaps(1000) == 0);
  return result;
}

static void testSwipe() {
  assert(swipe(-90, 10, 0) == Swipe::LEFT);
  assert(swipe(90, -10, 0) == Swipe::RIGHT);
  assert(swipe(0, 90, 0) == Swipe::NONE);  // senkrecht
  assert(swipe(63, 0, 0) == Swipe::NONE);  // zu kurz, aber zu weit für einen Tipper
  assert(swipe(0, 90, 1) == Swipe::RIGHT);
  assert(swipe(90, 0, 2) == Swipe::LEFT);
  assert(swipe(0, 90, 3) == Swipe::LEFT);
  assert(swipe(90, 0, 0, false) == Swipe::NONE);  // im Ring begonnen
}

static void testAngleOnly() {
  Controls c;
  c.hold(17);
  assert(c.angle == 0 && c.profile == 1 && c.pressure == 850);  // lang drücken: nächstes Profil
  c.taps(2);
  assert(c.step == Step::ANGLE && !c.setup);
  drag(c, 0, 63, 60);
  assert(c.angle == 5 && c.distance == 200);
  c.taps(1);
  assert(c.step == Step::SHOOT);
}

static void tap(CenterPress &p, uint32_t ms) {
  p.touch(230, 230, true, ms);
  p.touch(231, 230, true, ms + 60);
  p.release(0, ms + 80);
}

static void testTaps() {
  CenterPress rolling;  // am Gerät aufgezeichneter Tipper
  rolling.touch(266, 255, true, 0);
  rolling.touch(252, 214, true, 80);
  assert(rolling.release(2, 100) == Swipe::NONE);
  assert(rolling.finishedTaps(500) == 1);
  CenterPress p;
  tap(p, 0);
  tap(p, 250);
  assert(p.finishedTaps(400) == 0);
  tap(p, 500);
  assert(p.finishedTaps(700) == 0);
  assert(p.finishedTaps(931) == 3);
  assert(p.finishedTaps(2000) == 0);
  tap(p, 3000);
  p.touch(230, 230, true, 3300);
  assert(p.finishedTaps(3900) == 0);  // Finger liegt noch auf
  assert(p.touch(230, 230, true, 4000));
  assert(!p.touch(230, 230, true, 4800));  // nur einmal je Druck
  p.release(0, 4900);
  assert(p.finishedTaps(6000) == 0);
  p.touch(230, 230, true, 7000);
  p.touch(290, 230, true, 7100);
  p.release(0, 7200);  // Wischer
  p.touch(440, 230, false, 8000);
  p.release(0, 8100);  // Ring
  assert(p.finishedTaps(9000) == 0);
}

int main() {
  testRing();
  testDot();
  testSetup();
  testBack();
  testSwipe();
  testAngleOnly();
  testTaps();
  puts("Bedienung: alles ok");
}
