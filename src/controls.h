#pragma once
#include "press.h"
#include "profiles.h"
#include "ring.h"

// Dreimal tippen: Profil, Luftdruck, Entfernung, Winkel, Zusammenfassung der Reihe nach. Zweimal tippen: nur Winkel.
// Im Ablauf: tippen oder nach rechts wischen = weiter, nach links wischen = zurück.
// Die Zusammenfassung bestätigt nur ein Wisch, damit ein Tipper zu viel sie nicht überspringt.
// Sonst stellt der Ring die Entfernung und langes Drücken wählt das nächste Profil.
enum class Step { SHOOT, PROFILE, PRESSURE, DISTANCE, ANGLE, SUMMARY };

struct Range {
  int min, max, slow, fast;
};
static const Range PRESSURE_RANGE = {600, 1060, 1, 10};
static const Range DISTANCE_RANGE = {50, 1000, 10, 50};
static const Range ANGLE_RANGE = {-60, 60, 1, 5};

static const float DETENT_DEG = 12;
static const float PROFILE_DETENT_DEG = 36;  // wenige Profile, sonst springt man leicht vorbei

struct Controls {
  Step step = Step::SHOOT;
  bool setup = false;  // ganzer Ablauf, nicht nur der Winkel
  int profile = 0;
  int pressure = 0;
  bool pressureSet = false;  // von Hand gestellt: gilt für den Ort und bleibt beim Profilwechsel
  int distance = 200;
  int angle = 0;

  void selectProfile(int index) {
    profile = index;
    if (!pressureSet) pressure = lroundf(PROFILES[index].zeroPressureHpa);
  }

  // Beim Winkelmessen bleibt die Anzeige stehen: nach unten gekippt würde sie sich sonst umdrehen und das Vorzeichen mit
  bool mayRotate() const { return step != Step::ANGLE; }

  float detentDeg() const { return step == Step::PROFILE ? PROFILE_DETENT_DEG : DETENT_DEG; }

  void taps(int count) {
    if (step == Step::SHOOT) {
      setup = count >= 3;
      if (count == 2) step = Step::ANGLE;
      if (setup) step = Step::PROFILE;
      return;
    }
    if (step != Step::SUMMARY) next();
  }

  void next() {
    bool last = step == Step::SUMMARY || (step == Step::ANGLE && !setup);
    step = last ? Step::SHOOT : (Step)((int)step + 1);
  }

  // Vor dem ersten Schritt liegt die Schussanzeige
  void back() { step = setup ? (Step)((int)step - 1) : Step::SHOOT; }

  void swipe(Swipe direction) {
    if (step == Step::SHOOT) return;
    if (direction == Swipe::RIGHT) next();
    if (direction == Swipe::LEFT) back();
  }

  void hold(int measuredDeg) {
    if (step == Step::SHOOT) selectProfile((profile + 1) % PROFILE_COUNT);
    if (step == Step::ANGLE) angle = limited(measuredDeg, ANGLE_RANGE);
  }

  void turn(const Turn &t) {
    switch (step) {
      case Step::PROFILE: selectProfile(((profile + t.detents) % PROFILE_COUNT + PROFILE_COUNT) % PROFILE_COUNT); break;
      case Step::PRESSURE:
        pressure = turned(pressure, PRESSURE_RANGE, t);
        pressureSet = true;
        break;
      case Step::ANGLE: angle = turned(angle, ANGLE_RANGE, t); break;
      case Step::SUMMARY: break;
      case Step::SHOOT:
      case Step::DISTANCE: distance = turned(distance, DISTANCE_RANGE, t); break;
    }
  }

  static int limited(int value, const Range &r) { return value < r.min ? r.min : value > r.max ? r.max : value; }
  static int turned(int value, const Range &r, const Turn &t) { return limited(value + t.detents * (t.fast ? r.fast : r.slow), r); }
};
