#include "ballistics.h"
#include <math.h>
#include "drag_tables.h"

static const float PI_F = 3.14159265f;
static const float GRAVITY = 9.80665f;
static const float LB_PER_IN2_TO_KG_PER_M2 = 703.0696f;
static const float MOA_IN_MRAD = 0.2908882f;
static const float DT = 0.001f;
static const int MAX_STEPS = 10000;

struct State {
  float x, y, vx, vy;
};

struct Air {
  float k;  // Luftdichte und BC zusammengefasst
  float tempC;
  const DragPoint *table;
  int tableSize;
};

struct Hit {
  bool reached;
  float height, v;
};

static float airDensity(float tempC, float pressureHpa, float humidityPct) {
  float tK = tempC + 273.15f;
  float vaporHpa = 6.1078f * powf(10, 7.5f * tempC / (tempC + 237.3f)) * humidityPct / 100;
  return (pressureHpa - vaporHpa) * 100 / (287.058f * tK) + vaporHpa * 100 / (461.495f * tK);
}

static float speedOfSound(float tempC) { return 20.0467f * sqrtf(tempC + 273.15f); }

static float dragCoefficient(const Air &air, float mach) {
  int low = 0, high = air.tableSize - 1;
  if (mach >= air.table[high].mach) return air.table[high].cd;
  while (high - low > 1) {
    int mid = (low + high) / 2;
    if (air.table[mid].mach < mach) low = mid; else high = mid;
  }
  const DragPoint &a = air.table[low], &b = air.table[high];
  return a.cd + (b.cd - a.cd) * (mach - a.mach) / (b.mach - a.mach);
}

static Air airFor(const Profile &p, float tempC, float pressureHpa, float humidityPct) {
  Air air;
  air.k = airDensity(tempC, pressureHpa, humidityPct) * PI_F / (8 * p.bc * LB_PER_IN2_TO_KG_PER_M2);
  air.tempC = tempC;
  bool g7 = p.dragModel == DragModel::G7;
  air.table = g7 ? G7 : G1;
  air.tableSize = g7 ? sizeof(G7) / sizeof(G7[0]) : sizeof(G1) / sizeof(G1[0]);
  return air;
}

static State derivative(const Air &air, const State &s) {
  float speed = sqrtf(s.vx * s.vx + s.vy * s.vy);
  float mach = speed / speedOfSound(air.tempC - 0.0065f * s.y);
  float f = air.k * expf(-s.y / 10400) * dragCoefficient(air, mach) * speed;
  return {s.vx, s.vy, -f * s.vx, -f * s.vy - GRAVITY};
}

static State add(const State &a, const State &b, float f) {
  return {a.x + b.x * f, a.y + b.y * f, a.vx + b.vx * f, a.vy + b.vy * f};
}

static State rk4Step(const Air &air, const State &s) {
  State k1 = derivative(air, s);
  State k2 = derivative(air, add(s, k1, DT / 2));
  State k3 = derivative(air, add(s, k2, DT / 2));
  State k4 = derivative(air, add(s, k3, DT));
  State sum = add(add(add(k1, k2, 2), k3, 2), k4, 1);
  return add(s, sum, DT / 6);
}

// Höhe über der Visierlinie in der Schrägentfernung distance
static Hit fly(const Profile &p, float v0, const Air &air, float barrelAngle, float lookAngle, float distance) {
  float h = p.sightHeightCm / 100;
  float cosL = cosf(lookAngle), sinL = sinf(lookAngle);
  State s = {h * sinL, -h * cosL, v0 * cosf(barrelAngle), v0 * sinf(barrelAngle)};
  float slant = 0;
  for (int i = 0; i < MAX_STEPS; i++) {
    State next = rk4Step(air, s);
    float nextSlant = next.x * cosL + next.y * sinL;
    if (nextSlant >= distance) {
      float f = (distance - slant) / (nextSlant - slant);
      State at = add(s, add(next, s, -1), f);
      return {true, -at.x * sinL + at.y * cosL, sqrtf(at.vx * at.vx + at.vy * at.vy)};
    }
    s = next;
    slant = nextSlant;
  }
  return {false, 0, 0};
}

static float muzzleVelocity(const Profile &p, float powderTempC) { return p.v0 + p.powderSens * (powderTempC - p.v0TempC); }

float zeroAngle(const Profile &p) {
  Air air = airFor(p, p.zeroTempC, p.zeroPressureHpa, 0);  // wie die App: beim Einschießen ohne Luftfeuchte
  float v0 = muzzleVelocity(p, p.zeroTempC);
  float angle = 0;
  for (int i = 0; i < 20; i++) {
    float miss = fly(p, v0, air, angle, 0, p.zeroRangeM).height - p.zeroHeightCm / 100;
    if (fabsf(miss) < 1e-5f) break;
    angle -= miss / p.zeroRangeM;
  }
  return angle;
}

Shot solve(const Profile &p, float zeroAngle, const Conditions &c) {
  float lookAngle = c.lookAngleDeg * PI_F / 180;
  Hit hit = fly(p, muzzleVelocity(p, c.tempC), airFor(p, c.tempC, c.pressureHpa, 50), lookAngle + zeroAngle, lookAngle, c.distance);
  if (!hit.reached) return {false, 0, 0, 0};
  return {true, -hit.height / c.distance * 1000, hit.height * 100, hit.v / speedOfSound(c.tempC)};
}

float toClicks(const Profile &p, float mrad) {
  return mrad / (p.clickUnit == ClickUnit::MOA ? p.clickValue * MOA_IN_MRAD : p.clickValue);
}

float altitudeFromPressure(float pressureHpa) { return (1 - powf(pressureHpa / 1013.25f, 1 / 5.255876f)) * 288.15f / 0.0065f; }
