#pragma once
#include "live_state.h"

// Bluetooth zur App. Erst nach Bestätigung am Gerät darf das Handy mitlesen und Profile schicken.
static const int COMMAND_SIZE = 200;

void phoneSwitch(bool on);
bool phoneConnected();  // und bestätigt
bool phoneAsking();     // ein neues Handy wartet auf die Bestätigung
void phoneAnswer(bool allow);
void phoneSend(const LiveState &state);
void phoneSendProfiles();
bool phoneReceive(char *command);
void phoneLoop();
