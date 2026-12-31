#pragma once
#include <stdio.h>
#include "controls.h"

// Meldungen an die App: der aktuelle Stand und die gespeicherten Profile
struct LiveState {
  Controls shown;
  Shot shot;
};

static const int MESSAGE_SIZE = 400;

static void formatLiveState(const LiveState &s, char *text) {
  const Controls &c = s.shown;
  snprintf(text, MESSAGE_SIZE,
           "{\"menu\":%s,\"profile\":%d,\"distance\":%d,\"angle\":%d,\"pressure\":%d,\"temp\":%d,"
           "\"reached\":%s,\"clicks\":%.2f,\"dropCm\":%.1f,\"mach\":%.2f}",
           c.page == Page::SHOOT ? "false" : "true", c.profile, c.distance, c.angle, c.pressure, c.temperature,
           s.shot.reached ? "true" : "false", toClicks(profiles.items[c.profile], s.shot.elevationMrad), s.shot.dropCm, s.shot.mach);
}

static void formatProfile(int slot, char *text) {
  const Profile &p = profiles.items[slot];
  snprintf(text, MESSAGE_SIZE,
           "{\"slot\":%d,\"count\":%d,\"name\":\"%s\",\"model\":\"%s\",\"bc\":%.4f,\"v0\":%.2f,\"v0Temp\":%.1f,\"sens\":%.3f,"
           "\"sight\":%.2f,\"zero\":%.1f,\"zeroHigh\":%.2f,\"zeroTemp\":%.1f,\"zeroHpa\":%.1f,\"unit\":\"%s\",\"click\":%.4f}",
           slot, profiles.count, p.name, p.dragModel == DragModel::G7 ? "G7" : "G1", p.bc, p.v0, p.v0TempC, p.powderSens,
           p.sightHeightCm, p.zeroRangeM, p.zeroHeightCm, p.zeroTempC, p.zeroPressureHpa,
           p.clickUnit == ClickUnit::MOA ? "moa" : "mrad", p.clickValue);
}
