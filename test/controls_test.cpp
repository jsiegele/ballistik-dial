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

static void testList() {
  Controls c;
  c.selectProfile(0);
  c.taps(1, 0);
  c.scroll(-80);
  assert(c.page == Page::SHOOT && c.row == Row::PROFILE);  // einmal tippen und Ziehen tun nichts
  c.taps(3, 0);
  assert(c.page == Page::LIST && !c.ringActive());
  drag(c, 0, 75, 60);
  c.hold(9);
  assert(c.profile == 0 && c.angle == 0);  // in der Liste verstellt sich nichts
  c.scroll(80);
  assert(c.row == Row::PROFILE);  // Anfang
  c.scroll(-56);
  assert(c.row == Row::PRESSURE);  // kürzestes Ziehen: eine Zeile
  c.scroll(-250);
  assert(c.row == Row::ANGLE);  // weit gezogen: mehrere
  c.scroll(-400);
  assert(c.row == Row::DONE);  // Ende
  c.taps(1, 90);
  assert(c.page == Page::LIST);  // unter der letzten Zeile ist nichts
  c.taps(1, -90);
  assert(c.editing(Row::PHONE));  // auf die Nachbarzeile getippt
  c.taps(1, 0);
  c.scroll(-80);
  c.taps(1, 0);
  assert(c.page == Page::SUMMARY);  // Fertig
  c.taps(1, 0);
  assert(c.page == Page::SHOOT);
  c.taps(3, 0);
  c.taps(1, 0);
  assert(c.editing(Row::PROFILE));
  c.taps(1, 0);
  assert(c.page == Page::LIST);
  c.scroll(-600);
  c.taps(1, 0);
  assert(c.page == Page::SUMMARY);
  c.taps(1, 0);
  assert(c.page == Page::SHOOT);
}

static void testEdit() {
  Controls c;
  c.taps(3, 0);
  c.taps(1, 0);
  assert(c.editing(Row::PROFILE) && c.ringActive() && c.scrollable());
  drag(c, 0, 39, 60);
  assert(c.profile == 1 && c.pressure == 850);  // Luftdruck vom Einschießen des neuen Profils
  drag(c, 0, 360, 60);
  assert(c.profile == 2);  // am Ende bleibt es stehen
  c.scroll(80);
  assert(c.editing(Row::PROFILE) && c.profile == 1);  // blättern wie in der Liste
  c.scroll(80);
  c.scroll(80);
  assert(c.profile == 0);
  c.taps(1, -90);
  assert(c.editing(Row::PROFILE) && c.profile == 0);  // darüber ist nichts
  c.taps(1, 140);
  assert(c.page == Page::LIST && c.row == Row::PROFILE && c.profile == 2);  // antippen wählt und bestätigt
  c.openRow((int)Row::PRESSURE);
  drag(c, 0, 63, 60);
  c.hold(5);
  assert(c.pressure == 855 && c.profile == 2 && c.angle == 0);  // lang drücken wirkt nur beim Winkel
  c.taps(1, 0);
  c.openRow((int)Row::TEMPERATURE);
  drag(c, 0, -273, 60);
  assert(c.temperature == -7);
  drag(c, 0, -720, 600);
  assert(c.temperature == -30);
  c.taps(1, 0);
  c.openRow((int)Row::DISTANCE);
  drag(c, 0, 63, 60);
  assert(c.distance == 250 && c.mayRotate());
  c.taps(1, 0);
  c.openRow((int)Row::BRIGHTNESS);
  drag(c, 0, -30, 60);
  assert(c.brightness == 2);  // kleine Bewegung verstellt nichts
  drag(c, 0, -39, 60);
  assert(c.brightness == 1);
  drag(c, 0, -300, 600);
  assert(c.brightness == 0);
  c.taps(1, 0);
  c.openRow((int)Row::DONE);
  c.taps(1, 0);
  assert(c.page == Page::SHOOT);
  drag(c, 0, 63, 60);
  assert(c.distance == 300);
  c.selectProfile(0);
  assert(c.pressure == 855 && c.temperature == -30);  // eigene Werte bleiben
}

static bool swiped(int dx, int dy, int turns, bool inCenter = true) {
  CenterPress p;
  p.touch(230, 230, inCenter, 0);
  p.touch(230 + dx, 230 + dy, inCenter, 150);
  bool result = p.release(turns, 200);
  assert(p.finishedTaps(1000) == 0);
  return result;
}

static void testSwipe() {
  assert(swiped(10, -90, 0));
  assert(swiped(0, 57, 0));
  assert(!swiped(90, 10, 0));  // seitlich: ohne Wirkung, auch kein Tipper
  assert(!swiped(-90, 10, 2));
  assert(!swiped(90, 60, 0));  // schräg
  assert(swiped(90, 0, 1));
  assert(!swiped(0, 90, 3));
  assert(!swiped(0, 90, 0, false));  // im Ring begonnen
  assert(toView(0, 90, 0).down == 90 && toView(-90, 0, 1).down == 90);
  assert(toView(0, -90, 2).down == 90 && toView(90, 0, 3).down == 90);
}

static void testSummary() {
  Controls c;
  c.hold(17);
  assert(c.page == Page::SUMMARY && c.angle == 0 && c.profile == 0);
  drag(c, 0, 63, 60);
  c.scroll(-80);
  assert(c.page == Page::SUMMARY && c.distance == 200);  // hier verstellt sich nichts
  c.taps(1, 0);
  assert(c.page == Page::SHOOT);
  c.taps(3, 0);
  c.openRow((int)Row::PRESSURE);
  c.taps(1, 0);
  c.openRow((int)Row::DONE);
  c.taps(1, 0);
  c.hold(0);
  c.taps(2, 0);
  assert(c.page == Page::SHOOT);  // nach einem Besuch in der Liste ebenso
}

static void testFineSteps() {
  Controls c;
  c.scroll(-80);
  assert(c.distance == 205 && c.page == Page::SHOOT);
  c.scroll(80);
  assert(c.distance == 200);
  c.page = Page::SUMMARY;
  c.scroll(-80);
  assert(c.distance == 200);
  c.edit(Row::DISTANCE);
  c.scroll(-80);
  assert(c.distance == 205 && c.editing(Row::DISTANCE));
  c.turn({1, false});
  assert(c.distance == 215);
  c.scroll(200);  // auch ein langer Wischer ist nur ein Schritt
  assert(c.distance == 210);
  c.distance = 1000;
  c.scroll(-80);
  assert(c.distance == 1000);
  c.distance = 50;
  c.scroll(80);
  assert(c.distance == 50);
  c.edit(Row::PRESSURE);
  c.setPressure(850);
  c.scroll(-80);
  assert(c.pressure == 851 && c.distance == 50 && c.editing(Row::PRESSURE));
  c.edit(Row::TEMPERATURE);
  c.scroll(80);
  assert(c.temperature == 14);
  c.selectProfile(1);
  assert(c.pressure == 851 && c.temperature == 14);  // auch gewischt gilt als von Hand gestellt
  c.edit(Row::ANGLE);
  c.scroll(80);
  assert(c.angle == -1);
  c.edit(Row::BRIGHTNESS);
  c.scroll(-80);
  assert(c.brightness == 2);
  c.scroll(80);
  assert(c.brightness == 1);
  c.edit(Row::PHONE);
  drag(c, 0, 39, 60);
  assert(c.phone == 1);
  c.scroll(80);
  assert(c.phone == 0);
}

static void testAngleShortcut() {
  Controls c;
  c.taps(2, 0);
  assert(c.editing(Row::ANGLE) && !c.mayRotate());
  drag(c, 0, 63, 60);
  assert(c.angle == 5 && c.distance == 200);
  c.hold(17);
  assert(c.angle == 17);
  c.taps(1, 0);
  assert(c.page == Page::SHOOT && c.mayRotate());  // ohne Umweg über die Liste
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
  assert(!rolling.release(2, 100));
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
  testList();
  testEdit();
  testSwipe();
  testSummary();
  testFineSteps();
  testAngleShortcut();
  testTaps();
  puts("Bedienung: alles ok");
}
