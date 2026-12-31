#pragma once
#include "ballistics.h"

// Vor dem Schießen am Stand bestätigen. Gespeichert wird die Auswahl nach Namen, die Reihenfolge ist also frei.
static const int MAX_PROFILES = 8;

struct ProfileList {
  Profile items[MAX_PROFILES];
  int count;
};

// Gilt, bis die App eigene Profile schickt
static const ProfileList BUILT_IN = {{
    {".300 Win Mag", DragModel::G1, 0.535f, 960, 5, 200, 0, 15, 850, ClickUnit::MRAD, 0.05f},
    {".338 Lapua", DragModel::G1, 0.775f, 860, 5, 200, 0, 15, 850, ClickUnit::MOA, 0.25f},
    {".300 RUM", DragModel::G1, 0.67f, 970, 5, 200, 0, 15, 850, ClickUnit::MOA, 0.25f},
}, 3};

inline ProfileList profiles = BUILT_IN;
