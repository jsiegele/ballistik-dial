#include "screen.h"
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

LV_FONT_DECLARE(digits_120);
LV_FONT_DECLARE(text_20);
LV_FONT_DECLARE(text_28);
LV_FONT_DECLARE(text_48);

static const int DOT_RADIUS = 210;
static const uint32_t AMBER = 0xF2B544, GREY = 0x9FB0A5, RED = 0xFF7A66, WHITE = 0xFFFFFF;
static const float TRANSONIC_MACH = 1.2f;  // darunter wird die Rechnung ungenau

static lv_obj_t *dot;
static lv_obj_t *shotPage, *profileBadge, *distanceLabel, *clicksLabel, *directionLabel, *detailLabel, *basisLabel;
static lv_obj_t *listPage, *rowLabels[ROW_COUNT], *nameLabel, *valueLabel, *hintLabel;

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
  for (lv_obj_t *&label : rowLabels) label = addLabel(listPage, &text_20, GREY, 0);
  nameLabel = addLabel(listPage, &text_28, WHITE, -44);
  valueLabel = addLabel(listPage, &text_48, AMBER, 0);
  hintLabel = addLabel(listPage, &text_20, GREY, 0);
  lv_obj_align(hintLabel, LV_ALIGN_TOP_MID, 0, 374 / 2 + 30);  // wächst nach unten, beim Winkel zweizeilig
}

void screenBegin() {
  lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
  lv_obj_clear_flag(lv_scr_act(), LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *track = addCircle(464);
  lv_obj_set_style_border_width(track, 44, 0);
  lv_obj_set_style_border_color(track, lv_color_hex(0x26302A), 0);
  buildShotPage();
  buildListPage();
  dot = addCircle(40);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
}

static void showPage(lv_obj_t *page) {
  lv_obj_add_flag(page == shotPage ? listPage : shotPage, LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(page, LV_OBJ_FLAG_HIDDEN);
}

void showRing(float fingerDeg, bool turning) {
  float rad = fingerDeg * (float)M_PI / 180;
  lv_obj_align(dot, LV_ALIGN_CENTER, lroundf(DOT_RADIUS * sinf(rad)), lroundf(-DOT_RADIUS * cosf(rad)));
  lv_obj_set_style_bg_color(dot, lv_color_hex(turning ? AMBER : 0x5E7A68), 0);
}

void showShot(const Controls &c, const Shot &shot) {
  const Profile &profile = PROFILES[c.profile];
  showPage(shotPage);
  lv_label_set_text(profileBadge, profile.name);
  lv_label_set_text_fmt(distanceLabel, "%d m", c.distance);
  lv_label_set_text_fmt(basisLabel, "%d°   %d hPa", c.angle, c.pressure);
  setColor(basisLabel, c.angle == 0 ? GREY : AMBER);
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

static const char *BRIGHTNESS_NAMES[] = {"dunkel", "mittel", "hell"};

static void formatValue(const Controls &c, Row row, char *text, size_t size) {
  switch (row) {
    case Row::PROFILE: snprintf(text, size, "%s", PROFILES[c.profile].name); break;
    case Row::PRESSURE: snprintf(text, size, "%d hPa", c.pressure); break;
    case Row::DISTANCE: snprintf(text, size, "%d m", c.distance); break;
    case Row::ANGLE: snprintf(text, size, "%d°", c.angle); break;
    case Row::BRIGHTNESS: snprintf(text, size, "%s", BRIGHTNESS_NAMES[c.brightness]); break;
    case Row::DONE: snprintf(text, size, "Fertig"); break;
  }
}

static void showHint(const Controls &c) {
  lv_label_set_text(hintLabel, "");
  if (c.row == Row::PROFILE) lv_label_set_text_fmt(hintLabel, "Einschuss %d m", (int)lroundf(PROFILES[c.profile].zeroRangeM));
  if (c.row == Row::DONE) lv_label_set_text(hintLabel, "tippen");
  // Fängt den typischen Fehler ab: Wetterdienste nennen den Druck auf Meereshöhe
  int altitude = lroundf(altitudeFromPressure(c.pressure) / 50) * 50;
  if (c.row == Row::PRESSURE) lv_label_set_text_fmt(hintLabel, "entspricht %d m Seehöhe", altitude);
}

void showList(const Controls &c) {
  static const char *NAMES[] = {"Profil", "Luftdruck", "Entfernung", "Winkel", "Helligkeit", ""};
  static const int ROW_HEIGHT = 26;
  static const int LOWEST_ROW_Y = 160;  // weiter außen läge die Zeile unter dem Ring
  int firstRowY = c.row == Row::DONE ? 54 : 86;  // ohne Namen über dem Wert ist mehr Platz
  int selected = (int)c.row;
  char value[32];
  showPage(listPage);
  for (int i = 0; i < ROW_COUNT; i++) {
    formatValue(c, (Row)i, value, sizeof(value));
    if (i == selected) {
      lv_label_set_text(rowLabels[i], "");
      lv_label_set_text(nameLabel, NAMES[i]);
      lv_label_set_text(valueLabel, value);
      continue;
    }
    int away = abs(i - selected);
    int y = firstRowY + (away - 1) * ROW_HEIGHT;
    if (c.row == Row::ANGLE && i > selected) y += 22;  // Platz für den zweizeiligen Hinweis
    if (y > LOWEST_ROW_Y) lv_label_set_text(rowLabels[i], "");
    else if (i == (int)Row::PROFILE || i == (int)Row::DONE) lv_label_set_text(rowLabels[i], value);  // erklärt sich selbst
    else lv_label_set_text_fmt(rowLabels[i], "%s  %s", NAMES[i], value);
    lv_obj_align(rowLabels[i], LV_ALIGN_CENTER, 0, i < selected ? -y : y);
  }
  showHint(c);
}

void showTilt(int deg, bool sensorOk) {
  if (sensorOk) lv_label_set_text_fmt(hintLabel, "Neigung %d°\nlang drücken = übernehmen", deg);
  else lv_label_set_text(hintLabel, "Winkelsensor fehlt");
}
