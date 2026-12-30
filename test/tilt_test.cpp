// c++ -std=c++17 test/tilt_test.cpp -o /tmp/tilt_test && /tmp/tilt_test
#include <assert.h>
#include <stdio.h>
#include "../src/tilt.h"

static int settle(Tilt &t, float deg, float g = 1) {
  float rad = deg * (float)M_PI / 180;
  for (int i = 0; i < 5; i++) t.update(g * sinf(rad), g * cosf(rad));
  return t.turns;
}

static void testElevation() {
  Tilt t;
  assert(lroundf(t.elevationDeg(0, 0.5f, 0.866f)) == 30);
  assert(lroundf(t.elevationDeg(0, -0.5f, 0.866f)) == -30);
  t.turns = 1;
  assert(lroundf(t.elevationDeg(0.5f, 0, 0.866f)) == 30);
  t.turns = 2;
  assert(lroundf(t.elevationDeg(0, -0.5f, 0.866f)) == 30);
  t.turns = 3;
  assert(lroundf(t.elevationDeg(-0.5f, 0, 0.866f)) == 30);
}

int main() {
  testElevation();
  Tilt t;
  assert(settle(t, 0) == 0);
  assert(settle(t, 50) == 0);
  assert(settle(t, 70) == 1);
  assert(settle(t, 40) == 1);
  assert(settle(t, 180) == 2);
  assert(settle(t, -180) == 2);
  assert(settle(t, -90) == 3);
  assert(settle(t, 90, 0.2f) == 3);  // liegt flach
  assert(settle(t, 5) == 0);
  assert(!t.update(1, 0) && !t.update(1, 0) && !t.update(0, 1) && !t.update(1, 0));  // kurzer Ruck
  puts("ok");
}
