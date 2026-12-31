#pragma once
#include <stdio.h>
#include <string.h>
#include "profiles.h"

// Befehle der App als Textzeilen, Gegenstück in core/dial.js der App:
//   hello <Kennung>              anmelden, muss am Gerät bestätigt werden
//   put <Platz> <Profil> <Name>  Profil bereitlegen
//   commit <Anzahl>              bereitgelegte Profile ersetzen die bisherigen

static bool within(float value, float min, float max) { return value >= min && value <= max; }  // NaN fällt durch

// Gleiche Grenzen wie im Profilformular der App
static bool plausible(const Profile &p) {
  return within(p.bc, 0.03f, 1.5f) && within(p.v0, 150, 1500) && within(p.v0TempC, -40, 60) && within(p.powderSens, -5, 5) &&
         within(p.sightHeightCm, 0, 20) && within(p.zeroRangeM, 10, 600) && within(p.zeroHeightCm, -30, 30) &&
         within(p.zeroTempC, -40, 60) && within(p.zeroPressureHpa, 500, 1100) && within(p.clickValue, 0.01f, 1);
}

static bool validName(const char *name) {
  if (name[0] == 0 || strlen(name) >= sizeof(Profile::name)) return false;
  for (const char *c = name; *c; c++) {
    if ((unsigned char)*c < 0x20 || *c == '"' || *c == '\\') return false;  // würde die Meldung an die App zerstören
  }
  return true;
}

static bool parsePut(const char *line, int *slot, Profile *profile) {
  Profile p = {};
  char model[3], unit[5];
  int nameAt = 0;
  int read = sscanf(line, "put %d %2s %f %f %f %f %f %f %f %f %f %4s %f %n", slot, model, &p.bc, &p.v0, &p.v0TempC, &p.powderSens,
                    &p.sightHeightCm, &p.zeroRangeM, &p.zeroHeightCm, &p.zeroTempC, &p.zeroPressureHpa, unit, &p.clickValue, &nameAt);
  if (read != 13 || nameAt == 0 || *slot < 0 || *slot >= MAX_PROFILES || !validName(line + nameAt)) return false;
  bool g7 = strcmp(model, "G7") == 0, moa = strcmp(unit, "moa") == 0;
  if ((!g7 && strcmp(model, "G1") != 0) || (!moa && strcmp(unit, "mrad") != 0)) return false;
  p.dragModel = g7 ? DragModel::G7 : DragModel::G1;
  p.clickUnit = moa ? ClickUnit::MOA : ClickUnit::MRAD;
  strcpy(p.name, line + nameAt);
  if (!plausible(p)) return false;
  *profile = p;
  return true;
}

// Sammelt die Profile, bis alle da sind. So bleibt bei einem Abbruch die alte Liste gültig.
struct ProfileUpload {
  ProfileList list = {};
  bool filled[MAX_PROFILES] = {};

  void put(const char *line) {
    int slot;
    Profile p;
    if (!parsePut(line, &slot, &p)) return;
    list.items[slot] = p;
    filled[slot] = true;
  }

  bool commit(const char *line, ProfileList *target) {
    bool complete = sscanf(line, "commit %d", &list.count) == 1 && list.count >= 1 && list.count <= MAX_PROFILES;
    for (int i = 0; complete && i < list.count; i++) complete = filled[i];
    if (complete) *target = list;
    *this = {};
    return complete;
  }
};
