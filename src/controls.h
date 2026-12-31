#pragma once
#include "press.h"
#include "profiles.h"
#include "ring.h"

// Schussanzeige: Ring = Entfernung, hoch und runter wischen = Entfernung fein,
// lang drücken = Zusammenfassung, dreimal tippen = Liste, zweimal = Winkel stellen.
// Liste: senkrecht ziehen = blättern, tippen = Zeile einstellen. Fertig zeigt die Zusammenfassung.
// Profile sind selbst eine solche Liste, dort wählt tippen gleich aus.
// Einstellen: Ring = Wert, hoch und runter wischen = Wert fein, tippen = bestätigen und zurück.
enum class Page { SHOOT, SUMMARY, LIST, EDIT, ASK };  // ASK: ein Handy will sich verbinden
enum class Row { PROFILE, PRESSURE, TEMPERATURE, DISTANCE, ANGLE, BRIGHTNESS, PHONE, DONE };
static const int ROW_COUNT = 8;

struct Range {
  int min, max;
  int fine;        // je Wischer
  int slow, fast;  // je Raste am Ring
};
static const Range PRESSURE_RANGE = {600, 1060, 1, 1, 10};
static const Range TEMPERATURE_RANGE = {-30, 40, 1, 1, 5};
static const Range DISTANCE_RANGE = {50, 1000, 5, 10, 50};
static const Range ANGLE_RANGE = {-60, 60, 1, 1, 5};
static const Range BRIGHTNESS_RANGE = {0, 2, 1, 1, 1};  // dunkel, mittel, hell
static const Range PHONE_RANGE = {0, 1, 1, 1, 1};       // Bluetooth aus, an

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
  int phone = 0;  // Bluetooth bleibt aus, bis man es braucht

  void selectProfile(int index) {
    profile = index;
    if (!pressureSet) pressure = lroundf(profiles.items[index].zeroPressureHpa);
    if (!temperatureSet) temperature = lroundf(profiles.items[index].zeroTempC);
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
  float detentDeg() const { return editing(Row::PROFILE) || editing(Row::BRIGHTNESS) || editing(Row::PHONE) ? COARSE_DETENT_DEG : DETENT_DEG; }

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

  void openRow(int index) {
    if (index < 0 || index >= ROW_COUNT) return;
    if ((Row)index == Row::DONE) page = Page::SUMMARY;
    else edit((Row)index);
  }

  void chooseProfile(int index) {
    if (index < 0 || index >= profiles.count) return;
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
    else if (editing(Row::PROFILE)) selectProfile(lroundf(scrolled(profile, profiles.count, draggedDown)));
    else if (ringActive()) add(draggedDown < 0 ? range().fine : -range().fine);
  }

  void confirm() { page = page == Page::EDIT && editFromList ? Page::LIST : Page::SHOOT; }

  void hold(int measuredDeg) {
    if (page == Page::SHOOT) page = Page::SUMMARY;
    if (angleSelected()) angle = limited(measuredDeg, ANGLE_RANGE);
  }

  void turn(const Turn &t) {
    if (ringActive()) add(t.detents * (t.fast ? range().fast : range().slow));
  }

  Row adjustable() const { return page == Page::SHOOT ? Row::DISTANCE : row; }

  Range range() const {
    switch (adjustable()) {
      case Row::PRESSURE: return PRESSURE_RANGE;
      case Row::TEMPERATURE: return TEMPERATURE_RANGE;
      case Row::DISTANCE: return DISTANCE_RANGE;
      case Row::ANGLE: return ANGLE_RANGE;
      case Row::BRIGHTNESS: return BRIGHTNESS_RANGE;
      case Row::PHONE: return PHONE_RANGE;
      default: return {0, profiles.count - 1, 1, 1, 1};
    }
  }

  void add(int change) {
    switch (adjustable()) {
      case Row::PROFILE: selectProfile(limited(profile + change, range())); break;
      case Row::PRESSURE: setPressure(pressure + change); break;
      case Row::TEMPERATURE:
        temperature = limited(temperature + change, TEMPERATURE_RANGE);
        temperatureSet = true;
        break;
      case Row::DISTANCE: distance = limited(distance + change, DISTANCE_RANGE); break;
      case Row::ANGLE: angle = limited(angle + change, ANGLE_RANGE); break;
      case Row::BRIGHTNESS: brightness = limited(brightness + change, BRIGHTNESS_RANGE); break;
      case Row::PHONE: phone = limited(phone + change, PHONE_RANGE); break;
      case Row::DONE: break;
    }
  }

  static int limited(int value, const Range &r) { return value < r.min ? r.min : value > r.max ? r.max : value; }
};
