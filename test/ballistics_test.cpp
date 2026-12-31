// c++ -std=c++17 test/ballistics_test.cpp src/ballistics.cpp -o /tmp/ballistics_test && /tmp/ballistics_test
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../src/profiles.h"

static void compareWithApp() {
  FILE *file = fopen("test/cases.txt", "r");
  assert(file);
  int model, rows = 0;
  float bc, v0, sight, zeroRange, zeroHeight, temp, pressure, look, now, nowTemp, distance, mrad, mach;
  float worstMrad = 0, worstCm = 0;
  while (fscanf(file, "%d %f %f %f %f %f %f %f %f %f %f %f %f %f", &model, &bc, &v0, &sight, &zeroRange, &zeroHeight, &temp, &pressure, &look, &now, &nowTemp, &distance, &mrad, &mach) == 14) {
    Profile p = {"", model == 7 ? DragModel::G7 : DragModel::G1, bc, v0, sight, zeroRange, zeroHeight, temp, pressure, ClickUnit::MRAD, 0.1f};
    Shot shot = solve(p, zeroAngle(p), {distance, look, now, nowTemp});
    rows++;
    assert(shot.reached == (mrad != 9999));
    if (!shot.reached) continue;
    float diff = fabsf(shot.elevationMrad - mrad);
    if (diff > worstMrad) worstMrad = diff;
    if (diff * distance / 10 > worstCm) worstCm = diff * distance / 10;
    assert(fabsf(shot.mach - mach) < 0.001f);
  }
  printf("%d Vergleiche mit der App, größte Abweichung %.4f mrad, %.2f cm\n", rows, worstMrad, worstCm);
  assert(rows > 1000 && worstMrad < 0.01f);
}

// Abgelesen von Strelok Pro, siehe test/strelok.test.mjs der App
static void compareWithStrelok() {
  struct { int profile; float distance, look, cm, clicks; } cases[] = {
      {0, 437, -3, 64, 29}, {0, 500, 16, 91, 36}, {1, 500, 16, 106, 29}, {2, 500, 16, 83, 23}};
  for (auto &c : cases) {
    const Profile &p = BUILT_IN.items[c.profile];
    Shot shot = solve(p, zeroAngle(p), {c.distance, c.look, 850, 15});
    printf("%s %.0f m %.0f°: %.1f cm, %.1f Klicks (Strelok %.0f, %.0f)\n", p.name, c.distance, c.look, -shot.dropCm, toClicks(p, shot.elevationMrad), c.cm, c.clicks);
    assert(fabsf(-shot.dropCm - c.cm) < 1 && lroundf(toClicks(p, shot.elevationMrad)) == c.clicks);
  }
}

// Wärmeres Pulver schießt wie eine höhere v0; der Einschuss verschiebt sich entsprechend mit
static void checkPowder() {
  Profile p = BUILT_IN.items[0], same = p;
  p.v0 = 950;  // bei 5 °C gemessen, 1 m/s je °C: beim Einschießen (15 °C) also 960
  p.v0TempC = 5;
  p.powderSens = 1;
  assert(zeroAngle(p) == zeroAngle(same));
  same.v0 = 980;
  float zero = zeroAngle(p);
  assert(solve(p, zero, {500, 0, 850, 35}).dropCm == solve(same, zero, {500, 0, 850, 35}).dropCm);
}

int main() {
  checkPowder();
  compareWithApp();
  compareWithStrelok();
  assert(fabsf(altitudeFromPressure(898.75f) - 1000) < 1);
}
