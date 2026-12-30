#include "screen.h"
#include <lvgl.h>
#include <initializer_list>
#include <math.h>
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
static lv_obj_t *stepPage, *titleLabel, *nameLabel, *numberLabel, *unitLabel, *hintLabel, *nextLabel;
static lv_obj_t *summaryPage, *summaryNameLabel, *summaryLabel;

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

static void buildStepPage() {
  stepPage = addCircle(374);
  titleLabel = addLabel(stepPage, &text_28, WHITE, -118);
  nameLabel = addLabel(stepPage, &text_48, AMBER, -24);
  numberLabel = addLabel(stepPage, &digits_120, AMBER, -24);
  unitLabel = addLabel(stepPage, &text_28, AMBER, 46);
  hintLabel = addLabel(stepPage, &text_20, GREY, 90);
  nextLabel = addLabel(stepPage, &text_20, WHITE, 138);
}

static void buildSummaryPage() {
  summaryPage = addCircle(374);
  lv_label_set_text(addLabel(summaryPage, &text_28, WHITE, -118), "Passt alles?");
  summaryNameLabel = addLabel(summaryPage, &text_48, AMBER, -62);
  summaryLabel = addLabel(summaryPage, &text_28, AMBER, 32);
  lv_obj_set_style_text_line_space(summaryLabel, 8, 0);
  lv_label_set_text(addLabel(summaryPage, &text_20, WHITE, 138), "< ändern    OK >");
}

void screenBegin() {
  lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
  lv_obj_clear_flag(lv_scr_act(), LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *track = addCircle(464);
  lv_obj_set_style_border_width(track, 44, 0);
  lv_obj_set_style_border_color(track, lv_color_hex(0x26302A), 0);
  buildShotPage();
  buildStepPage();
  buildSummaryPage();
  dot = addCircle(40);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
}

static void showPage(lv_obj_t *page) {
  for (lv_obj_t *other : {shotPage, stepPage, summaryPage}) lv_obj_add_flag(other, LV_OBJ_FLAG_HIDDEN);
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

static void showNumber(int value, const char *unit) {
  lv_label_set_text(nameLabel, "");
  lv_label_set_text_fmt(numberLabel, "%d", value);
  lv_label_set_text(unitLabel, unit);
}

void showStep(const Controls &c) {
  static const char *TITLES[] = {"", "Profil", "Luftdruck", "Entfernung", "Winkel"};
  int number = (int)c.step;
  showPage(stepPage);
  if (c.setup) lv_label_set_text_fmt(titleLabel, "%d/4  %s", number, TITLES[number]);
  else lv_label_set_text(titleLabel, TITLES[number]);
  if (!c.setup) lv_label_set_text(nextLabel, "Tippen = fertig");
  else if (c.step == Step::PROFILE) lv_label_set_text(nextLabel, "< Ende    weiter >");
  else lv_label_set_text(nextLabel, "< zurück    weiter >");
  lv_label_set_text(hintLabel, "");
  if (c.step == Step::PROFILE) {
    const Profile &p = PROFILES[c.profile];
    lv_label_set_text(numberLabel, "");
    lv_label_set_text(nameLabel, p.name);
    lv_label_set_text_fmt(unitLabel, "%d von %d", c.profile + 1, PROFILE_COUNT);
    lv_label_set_text_fmt(hintLabel, "Einschuss %d m", (int)lroundf(p.zeroRangeM));
  }
  if (c.step == Step::PRESSURE) {
    showNumber(c.pressure, "hPa am Standort");
    // Fängt den typischen Fehler ab: Wetterdienste nennen den Druck auf Meereshöhe
    int altitude = lroundf(altitudeFromPressure(c.pressure) / 50) * 50;
    lv_label_set_text_fmt(hintLabel, "entspricht %d m Seehöhe", altitude);
  }
  if (c.step == Step::DISTANCE) showNumber(c.distance, "Meter");
  if (c.step == Step::ANGLE) showNumber(c.angle, "Grad");
}

void showSummary(const Controls &c) {
  showPage(summaryPage);
  lv_label_set_text(summaryNameLabel, PROFILES[c.profile].name);
  lv_label_set_text_fmt(summaryLabel, "%d hPa\n%d m\nWinkel %d°", c.pressure, c.distance, c.angle);
}

void showTilt(int deg, bool sensorOk) {
  if (sensorOk) lv_label_set_text_fmt(hintLabel, "Neigung %d°\nlang drücken = übernehmen", deg);
  else lv_label_set_text(hintLabel, "Winkelsensor fehlt");
}
