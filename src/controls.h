#pragma once
#include "press.h"
#include "profiles.h"
#include "ring.h"

// Schussanzeige: Ring = Entfernung, lang drücken = nächstes Profil, dreimal tippen = Liste, zweimal = Liste beim Winkel.
// Liste: wischen wählt die Zeile, der Ring stellt ihren Wert, tippen = fertig.
enum class Row { PROFILE, PRESSURE, DISTANCE, ANGLE, BRIGHTNESS, DONE };
static const int ROW_COUNT = 6;

struct Range {
  int min, max, slow, fast;
};
static const Range PRESSURE_RANGE = {600, 1060, 1, 10};
static const Range DISTANCE_RANGE = {50, 1000, 10, 50};
static const Range ANGLE_RANGE = {-60, 60, 1, 5};
static const Range BRIGHTNESS_RANGE = {0, 2, 1, 1};  // dunkel, mittel, hell

static const float DETENT_DEG = 12;
static const float COARSE_DETENT_DEG = 36;  // bei wenigen Möglichkeiten, sonst springt man leicht vorbei

struct Controls {
  bool listOpen = false;
  Row row = Row::PROFILE;
  int profile = 0;
  int pressure = 0;
  bool pressureSet = false;  // von Hand gestellt: gilt für den Ort und bleibt beim Profilwechsel
  int distance = 200;
  int angle = 0;
  int brightness = BRIGHTNESS_RANGE.max;  // wird nicht gespeichert: Neustart macht immer hell

  void selectProfile(int index) {
    profile = index;
    if (!pressureSet) pressure = lroundf(PROFILES[index].zeroPressureHpa);
  }

  // Beim Winkelmessen bleibt die Anzeige stehen: nach unten gekippt würde sie sich sonst umdrehen und das Vorzeichen mit
  bool mayRotate() const { return !angleSelected(); }

  bool angleSelected() const { return listOpen && row == Row::ANGLE; }

  bool ringActive() const { return !listOpen || row != Row::DONE; }

  float detentDeg() const {
    bool coarse = listOpen && (row == Row::PROFILE || row == Row::BRIGHTNESS);
    return coarse ? COARSE_DETENT_DEG : DETENT_DEG;
  }

  void taps(int count) {
    if (listOpen) {
      listOpen = false;
      return;
    }
    if (count < 2) return;
    listOpen = true;
    row = count == 2 ? Row::ANGLE : Row::PROFILE;
  }

  // Die Liste folgt dem Finger: nach oben gewischt kommt die nächste Zeile
  void swipe(Swipe direction) {
    if (!listOpen) return;
    if (direction == Swipe::UP && row != Row::DONE) row = (Row)((int)row + 1);
    if (direction == Swipe::DOWN && row != Row::PROFILE) row = (Row)((int)row - 1);
  }

  void hold(int measuredDeg) {
    if (!listOpen) selectProfile((profile + 1) % PROFILE_COUNT);
    if (angleSelected()) angle = limited(measuredDeg, ANGLE_RANGE);
  }

  void turn(const Turn &t) {
    if (!listOpen) {
      distance = turned(distance, DISTANCE_RANGE, t);
      return;
    }
    switch (row) {
      case Row::PROFILE: selectProfile(((profile + t.detents) % PROFILE_COUNT + PROFILE_COUNT) % PROFILE_COUNT); break;
      case Row::PRESSURE:
        pressure = turned(pressure, PRESSURE_RANGE, t);
        pressureSet = true;
        break;
      case Row::DISTANCE: distance = turned(distance, DISTANCE_RANGE, t); break;
      case Row::ANGLE: angle = turned(angle, ANGLE_RANGE, t); break;
      case Row::BRIGHTNESS: brightness = turned(brightness, BRIGHTNESS_RANGE, t); break;
      case Row::DONE: break;
    }
  }

  static int limited(int value, const Range &r) { return value < r.min ? r.min : value > r.max ? r.max : value; }
  static int turned(int value, const Range &r, const Turn &t) { return limited(value + t.detents * (t.fast ? r.fast : r.slow), r); }
};
