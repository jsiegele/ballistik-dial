#pragma once
#include "ballistics.h"

// Beispielwerte. Vor dem Schießen durch eigene, am Stand bestätigte Daten ersetzen.
static const Profile PROFILES[] = {
    {"Beispiel .308", DragModel::G7, 0.223f, 790, 4.5f, 100, 0, 15, 1013, ClickUnit::MRAD, 0.1f},
    {".300 Win Mag", DragModel::G1, 0.535f, 960, 5, 200, 0, 15, 850, ClickUnit::MRAD, 0.05f},
    {".338 Lapua", DragModel::G1, 0.775f, 860, 5, 200, 0, 15, 850, ClickUnit::MOA, 0.25f},
    {".300 RUM", DragModel::G1, 0.67f, 970, 5, 200, 0, 15, 850, ClickUnit::MOA, 0.25f},
};
static const int PROFILE_COUNT = sizeof(PROFILES) / sizeof(PROFILES[0]);
