#pragma once
#include "press.h"
#include "profiles.h"
#include "ring.h"

// Schussanzeige: Ring = Entfernung, lang drücken = Zusammenfassung, dreimal tippen = Liste, zweimal = Winkel stellen.
// Liste: senkrecht ziehen = blättern, tippen oder seitlich wischen = Zeile einstellen. Fertig zeigt die Zusammenfassung.
// Profile sind selbst eine solche Liste, dort wählt tippen gleich aus.
// Einstellen: Ring = Wert, tippen oder seitlich wischen = bestätigen und zurück.
enum class Page { SHOOT, SUMMARY, LIST, EDIT };
enum class Row { PROFILE, PRESSURE, TEMPERATURE, DISTANCE, ANGLE, BRIGHTNESS, DONE };
static const int ROW_COUNT = 7;

struct Range {
  int min, max, slow, fast;
};
static const Range PROFILE_RANGE = {0, PROFILE_COUNT - 1, 1, 1};
static const Range PRESSURE_RANGE = {600, 1060, 1, 10};
static const Range TEMPERATURE_RANGE = {-30, 40, 1, 5};
static const Range DISTANCE_RANGE = {50, 1000, 10, 50};
static const Range ANGLE_RANGE = {-60, 60, 1, 5};
static const Range BRIGHTNESS_RANGE = {0, 2, 1, 1};  // dunkel, mittel, hell

static const float DETENT_DEG = 12;
static const float COARSE_DETENT_DEG = 36;  // bei wenigen Möglichkeiten, sonst springt man leicht vorbei

static const float DRAG_PER_ROW = 80;  // Bildpunkte

struct Controls {
  Page page = Page::SHOOT;
  bool editFromList = false;  // sonst führt Bestätigen gleich zur Schussanzeige
  Row row = Row::PROFILE;
  int profile = 0;
  int pressure = 0;
  bool pressureSet = false;  // von Hand gestellt: gilt für den Ort und bleibt beim Profilwechsel
  int temperature = 15;
  bool temperatureSet = false;
  int distance = 200;
  int angle = 0;
  int brightness = BRIGHTNESS_RANGE.max;  // wird nicht gespeichert: Neustart macht immer hell

  void selectProfile(int index) {
    profile = index;
    if (!pressureSet) pressure = lroundf(PROFILES[index].zeroPressureHpa);
    if (!temperatureSet) temperature = lroundf(PROFILES[index].zeroTempC);
  }

  void setPressure(int hpa) {
    pressure = limited(hpa, PRESSURE_RANGE);
    pressureSet = true;
  }

  // Beim Winkelmessen bleibt die Anzeige stehen: nach unten gekippt würde sie sich sonst umdrehen und das Vorzeichen mit
  bool mayRotate() const { return !angleSelected(); }

  bool angleSelected() const { return editing(Row::ANGLE); }
  bool editing(Row which) const { return page == Page::EDIT && row == which; }
  bool ringActive() const { return page == Page::SHOOT || page == Page::EDIT; }
  float detentDeg() const { return editing(Row::PROFILE) || editing(Row::BRIGHTNESS) ? COARSE_DETENT_DEG : DETENT_DEG; }

  void edit(Row which) {
    editFromList = page == Page::LIST;
    row = which;
    page = Page::EDIT;
  }

  // below: Abstand des Tippers unter der Mitte
  void taps(int count, int below) {
    if (page == Page::SHOOT && count == 2) edit(Row::ANGLE);
    else if (page == Page::SHOOT && count >= 3) {
      page = Page::LIST;
      row = Row::PROFILE;
    } else if (page == Page::LIST) openRow((int)row + rowsBelow(below));
    else if (editing(Row::PROFILE)) chooseProfile(profile + rowsBelow(below));
    else confirm();
  }

  void swipeSideways() {
    if (page == Page::LIST) openRow((int)row);
    else confirm();
  }

  void openRow(int index) {
    if (index < 0 || index >= ROW_COUNT) return;
    if ((Row)index == Row::DONE) page = Page::SUMMARY;
    else edit((Row)index);
  }

  void chooseProfile(int index) {
    if (index < 0 || index >= PROFILE_COUNT) return;
    selectProfile(index);
    confirm();
  }

  // Passt zur Lage der Zeilen in placeRow
  static int rowsBelow(int pixels) {
    int rows = abs(pixels) < 48 ? 0 : abs(pixels) < 118 ? 1 : 2;
    return pixels < 0 ? -rows : rows;
  }

  // Die Liste folgt dem Finger: nach oben gezogen kommen die nächsten Zeilen
  static float scrolled(int from, int count, int draggedDown) {
    return fminf(fmaxf(from - draggedDown / DRAG_PER_ROW, 0), count - 1);
  }

  bool scrollable() const { return page == Page::LIST || editing(Row::PROFILE); }

  void scroll(int draggedDown) {
    if (page == Page::LIST) row = (Row)lroundf(scrolled((int)row, ROW_COUNT, draggedDown));
    if (editing(Row::PROFILE)) selectProfile(lroundf(scrolled(profile, PROFILE_COUNT, draggedDown)));
  }

  void confirm() { page = page == Page::EDIT && editFromList ? Page::LIST : Page::SHOOT; }

  void hold(int measuredDeg) {
    if (page == Page::SHOOT) page = Page::SUMMARY;
    if (angleSelected()) angle = limited(measuredDeg, ANGLE_RANGE);
  }

  void turn(const Turn &t) {
    if (!ringActive()) return;
    if (page == Page::SHOOT) {
      distance = turned(distance, DISTANCE_RANGE, t);
      return;
    }
    switch (row) {
      case Row::PROFILE: selectProfile(turned(profile, PROFILE_RANGE, t)); break;
      case Row::PRESSURE:
        setPressure(turned(pressure, PRESSURE_RANGE, t));
        break;
      case Row::TEMPERATURE:
        temperature = turned(temperature, TEMPERATURE_RANGE, t);
        temperatureSet = true;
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
