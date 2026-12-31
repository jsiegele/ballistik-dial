#include "screen.h"
#include <lvgl.h>
#include <initializer_list>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LV_FONT_DECLARE(digits_120);
LV_FONT_DECLARE(text_20);
LV_FONT_DECLARE(text_28);
LV_FONT_DECLARE(text_48);

static const int DOT_RADIUS = 210;
static const uint32_t AMBER = 0xF2B544, GREY = 0x9FB0A5, RED = 0xFF7A66, WHITE = 0xFFFFFF;
static const float TRANSONIC_MACH = 1.2f;  // darunter wird die Rechnung ungenau

static lv_obj_t *dot;
static lv_obj_t *shotPage, *profileBadge, *distanceLabel, *clicksLabel, *directionLabel, *detailLabel, *basisLabel;
static_assert(MAX_PROFILES <= ROW_COUNT, "Profile nutzen die Zeilen der Liste mit");
static lv_obj_t *listPage, *rowNames[ROW_COUNT], *rowValues[ROW_COUNT];
static lv_obj_t *editPage, *titleLabel, *wordLabel, *numberLabel, *unitLabel, *hintLabel, *keysLabel;
static lv_obj_t *summaryPage, *summaryProfile, *summaryValues;

static const char *NAMES[] = {"Profil", "Luftdruck", "Temperatur", "Entfernung", "Winkel", "Helligkeit", "Handy", "Fertig"};
static const char *BRIGHTNESS_NAMES[] = {"dunkel", "mittel", "hell"};
static const char *PHONE_NAMES[] = {"aus", "an"};

static lv_obj_t *addCircle(int size) {
  lv_obj_t *circle = lv_obj_create(lv_scr_act());
  lv_obj_remove_style_all(circle);
  lv_obj_set_size(circle, size, size);
  lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
  lv_obj_center(circle);
  return circle;
}

static lv_obj_t *addLabel(lv_obj_t *page, const lv_font_t *font, uint32_t color, int y) {
  lv_obj_t *label = lv_label_create(page);
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(label, LV_ALIGN_CENTER, 0, y);
  lv_label_set_text(label, "");
  return label;
}

// Eigene Profilnamen können lang sein: die größte Schrift, mit der der Text hineinpasst
static const lv_font_t *fittingFont(const char *text, int width, std::initializer_list<const lv_font_t *> fonts) {
  const lv_font_t *chosen = nullptr;
  for (const lv_font_t *font : fonts) {
    chosen = font;
    if (lv_txt_get_width(text, strlen(text), font, 0, LV_TEXT_FLAG_NONE) <= width) break;
  }
  return chosen;
}

static void setColor(lv_obj_t *label, uint32_t color) { lv_obj_set_style_text_color(label, lv_color_hex(color), 0); }

static void buildShotPage() {
  shotPage = addCircle(374);
  profileBadge = addLabel(shotPage, &text_28, 0x000000, -128);
  lv_obj_set_style_bg_color(profileBadge, lv_color_hex(WHITE), 0);
  lv_obj_set_style_bg_opa(profileBadge, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(profileBadge, 10, 0);
  lv_obj_set_style_pad_hor(profileBadge, 10, 0);
  lv_obj_set_style_pad_ver(profileBadge, 2, 0);
  distanceLabel = addLabel(shotPage, &text_48, WHITE, -78);
  clicksLabel = addLabel(shotPage, &digits_120, AMBER, 6);
  directionLabel = addLabel(shotPage, &text_28, AMBER, 76);
  detailLabel = addLabel(shotPage, &text_20, GREY, 109);
  basisLabel = addLabel(shotPage, &text_20, GREY, 138);
}

static void buildListPage() {
  listPage = addCircle(374);
  for (int i = 0; i < ROW_COUNT; i++) {
    rowNames[i] = addLabel(listPage, &text_20, GREY, 0);
    rowValues[i] = addLabel(listPage, &text_28, GREY, 0);
  }
}

static void buildEditPage() {
  editPage = addCircle(374);
  titleLabel = addLabel(editPage, &text_28, WHITE, -118);
  wordLabel = addLabel(editPage, &text_48, AMBER, -24);
  numberLabel = addLabel(editPage, &digits_120, AMBER, -24);
  unitLabel = addLabel(editPage, &text_28, AMBER, 46);
  hintLabel = addLabel(editPage, &text_20, GREY, 90);
  keysLabel = addLabel(editPage, &text_20, WHITE, 138);
}

static void buildSummaryPage() {
  summaryPage = addCircle(374);
  lv_label_set_text(addLabel(summaryPage, &text_28, WHITE, -110), "Eingestellt");
  summaryProfile = addLabel(summaryPage, &text_48, AMBER, -58);
  summaryValues = addLabel(summaryPage, &text_28, WHITE, 40);
  lv_label_set_text(addLabel(summaryPage, &text_20, WHITE, 138), "tippen = OK");
}

void screenBegin() {
  lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
  lv_obj_clear_flag(lv_scr_act(), LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *track = addCircle(464);
  lv_obj_set_style_border_width(track, 44, 0);
  lv_obj_set_style_border_color(track, lv_color_hex(0x26302A), 0);
  buildShotPage();
  buildListPage();
  buildEditPage();
  buildSummaryPage();
  dot = addCircle(40);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
}

static void showPage(lv_obj_t *page) {
  lv_obj_t *pages[] = {shotPage, listPage, editPage, summaryPage};
  for (lv_obj_t *other : pages) if (other != page) lv_obj_add_flag(other, LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(page, LV_OBJ_FLAG_HIDDEN);
}

void showRing(float fingerDeg, bool turning) {
  float rad = fingerDeg * (float)M_PI / 180;
  lv_obj_align(dot, LV_ALIGN_CENTER, lroundf(DOT_RADIUS * sinf(rad)), lroundf(-DOT_RADIUS * cosf(rad)));
  lv_obj_set_style_bg_color(dot, lv_color_hex(turning ? AMBER : 0x5E7A68), 0);
}

void showShot(const Controls &c, const Shot &shot) {
  const Profile &profile = profiles.items[c.profile];
  showPage(shotPage);
  lv_label_set_text(profileBadge, profile.name);
  lv_obj_set_style_text_font(profileBadge, fittingFont(profile.name, 220, {&text_28, &text_20}), 0);
  lv_label_set_text_fmt(distanceLabel, "%d m", c.distance);
  lv_label_set_text_fmt(basisLabel, "%d°   %d hPa   %d °C", c.angle, c.pressure, c.temperature);
  // gelb = nicht waagrecht oder andere Luft als beim Einschießen, also ein anderes Ergebnis als in der einfachen Ansicht der App
  bool standard = c.angle == 0 && c.pressure == lroundf(profile.zeroPressureHpa) && c.temperature == lroundf(profile.zeroTempC);
  setColor(basisLabel, standard ? GREY : AMBER);
  if (!shot.reached) {
    lv_label_set_text(clicksLabel, "--");
    lv_label_set_text(directionLabel, "nicht erreicht");
    lv_label_set_text(detailLabel, "");
    return;
  }
  int clicks = lroundf(toClicks(profile, shot.elevationMrad));
  int cm = lroundf(shot.dropCm);
  lv_label_set_text_fmt(clicksLabel, "%d", abs(clicks));
  lv_label_set_text_fmt(directionLabel, "%s %s", abs(clicks) == 1 ? "Klick" : "Klicks", clicks == 0 ? "– passt" : clicks > 0 ? "hoch" : "tief");
  bool transonic = shot.mach < TRANSONIC_MACH;
  if (transonic) lv_label_set_text(detailLabel, "nahe Schall, ungenau");
  else lv_label_set_text_fmt(detailLabel, "trifft %d cm %s", abs(cm), cm >= 0 ? "hoch" : "tief");
  setColor(detailLabel, transonic ? RED : GREY);
}

static void formatValue(const Controls &c, Row row, char *text, size_t size) {
  switch (row) {
    case Row::PROFILE: snprintf(text, size, "%s", profiles.items[c.profile].name); break;
    case Row::PRESSURE: snprintf(text, size, "%d hPa", c.pressure); break;
    case Row::TEMPERATURE: snprintf(text, size, "%d °C", c.temperature); break;
    case Row::DISTANCE: snprintf(text, size, "%d m", c.distance); break;
    case Row::ANGLE: snprintf(text, size, "%d°", c.angle); break;
    case Row::BRIGHTNESS: snprintf(text, size, "%s", BRIGHTNESS_NAMES[c.brightness]); break;
    case Row::PHONE: snprintf(text, size, "%s", PHONE_NAMES[c.phone]); break;
    case Row::DONE: snprintf(text, size, "%s", NAMES[(int)row]); break;
  }
}

static void placeRowLabel(lv_obj_t *label, const char *text, const lv_font_t *font, uint32_t color, lv_opa_t opacity, int y) {
  lv_label_set_text(label, text);
  lv_obj_set_style_text_font(label, font, 0);
  setColor(label, color);
  lv_obj_set_style_text_opa(label, opacity, 0);
  lv_obj_align(label, LV_ALIGN_CENTER, 0, y);
}

// Zeilen wie auf einem Zylinder: zum Rand hin enger, kleiner und blasser. away: Zeilen unter der Mitte
static void placeRow(int i, float away, const char *name, const char *value) {
  static const float CYLINDER_RADIUS = 150, RAD_PER_ROW = 0.63f;
  int y = lroundf(CYLINDER_RADIUS * sinf(away * RAD_PER_ROW));
  lv_opa_t opacity = lroundf(255 * (0.6f + 0.4f * fmaxf(cosf(away * RAD_PER_ROW), 0)));
  bool valueOnly = name[0] == 0;
  if (fabsf(away) < 0.5f) {
    placeRowLabel(rowNames[i], name, &text_28, WHITE, opacity, y - 32);
    placeRowLabel(rowValues[i], value, fittingFont(value, 350, {&text_48, &text_28}), AMBER, opacity, valueOnly ? y : y + 10);
  } else if (fabsf(away) < 1.5f) {
    placeRowLabel(rowNames[i], name, &text_20, GREY, opacity, y - 14);
    placeRowLabel(rowValues[i], value, &text_28, GREY, opacity, valueOnly ? y : y + 12);
  } else {
    const char *text = fabsf(away) > 2.4f ? "" : valueOnly ? value : name;
    placeRowLabel(rowNames[i], text, &text_20, GREY, opacity, y);
    lv_label_set_text(rowValues[i], "");
  }
}

void showList(const Controls &c, int draggedDown) {
  float position = Controls::scrolled((int)c.row, ROW_COUNT, draggedDown);
  showPage(listPage);
  for (int i = 0; i < ROW_COUNT; i++) {
    char value[32];
    formatValue(c, (Row)i, value, sizeof(value));
    placeRow(i, i - position, (Row)i == Row::DONE ? "" : NAMES[i], value);
  }
}

void showProfiles(const Controls &c, int draggedDown) {
  float position = Controls::scrolled(c.profile, profiles.count, draggedDown);
  showPage(listPage);
  for (int i = 0; i < ROW_COUNT; i++) {
    lv_label_set_text(rowNames[i], "");
    lv_label_set_text(rowValues[i], "");
  }
  for (int i = 0; i < profiles.count; i++) placeRow(i, i - position, "", profiles.items[i].name);
}

void showSummary(const Controls &c) {
  const Profile &p = profiles.items[c.profile];
  showPage(summaryPage);
  lv_label_set_text(summaryProfile, p.name);
  lv_obj_set_style_text_font(summaryProfile, fittingFont(p.name, 330, {&text_48, &text_28}), 0);
  lv_label_set_text_fmt(summaryValues, "Einschuss %d m\n%d hPa, %d °C\nEntfernung %d m\nWinkel %d°", (int)lroundf(p.zeroRangeM),
                        c.pressure, c.temperature, c.distance, c.angle);
}

static void clearEditPage(const char *title, const char *keys) {
  showPage(editPage);
  lv_label_set_text(titleLabel, title);
  lv_label_set_text(keysLabel, keys);
  for (lv_obj_t *label : {wordLabel, numberLabel, unitLabel, hintLabel}) lv_label_set_text(label, "");
}

void showAsk() {
  clearEditPage("Handy", "tippen = ja\nwischen = nein");
  lv_label_set_text(wordLabel, "verbinden?");
  lv_label_set_text(hintLabel, "Die App darf dann Profile senden");
}

static void showNumber(int value, const char *unit) {
  lv_label_set_text_fmt(numberLabel, "%d", value);
  lv_label_set_text(unitLabel, unit);
}

void showEdit(const Controls &c) {
  clearEditPage(NAMES[(int)c.row], "hoch / runter = fein\ntippen = OK");
  if (c.row == Row::PRESSURE) {
    showNumber(c.pressure, "hPa am Standort");
    // Fängt den typischen Fehler ab: Wetterdienste nennen den Druck auf Meereshöhe
    int altitude = lroundf(altitudeFromPressure(c.pressure) / 50) * 50;
    lv_label_set_text_fmt(hintLabel, "entspricht %d m Seehöhe", altitude);
  }
  if (c.row == Row::TEMPERATURE) {
    showNumber(c.temperature, "°C Luft");
    lv_label_set_text_fmt(hintLabel, "eingeschossen bei %d °C", (int)lroundf(profiles.items[c.profile].zeroTempC));
  }
  if (c.row == Row::DISTANCE) showNumber(c.distance, "Meter");
  if (c.row == Row::ANGLE) showNumber(c.angle, "Grad");
  if (c.row == Row::BRIGHTNESS) lv_label_set_text(wordLabel, BRIGHTNESS_NAMES[c.brightness]);
  if (c.row == Row::PHONE) lv_label_set_text(wordLabel, PHONE_NAMES[c.phone]);
}

void showPhone(bool on, bool connected) {
  lv_label_set_text(hintLabel, !on ? "" : connected ? "mit der App verbunden" : "wartet auf die App");
}

void showTilt(int deg, bool sensorOk) {
  if (sensorOk) lv_label_set_text_fmt(hintLabel, "Neigung %d°\nlang drücken = übernehmen", deg);
  else lv_label_set_text(hintLabel, "Winkelsensor fehlt");
}
