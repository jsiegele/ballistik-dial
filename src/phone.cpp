#include "phone.h"
#include <Arduino.h>
#include <BLE.h>

// Gleich wie in dial-link.js der App
static const BLEUUID SERVICE("7b1f0001-5c3e-4d1a-9b52-6d0e8a4c2f10");
static const BLEUUID STATE("7b1f0002-5c3e-4d1a-9b52-6d0e8a4c2f10");
static const BLEUUID COMMAND("7b1f0003-5c3e-4d1a-9b52-6d0e8a4c2f10");
static const uint32_t SEND_EVERY_MS = 60;  // beim schnellen Drehen kommen mehr Rasten, als das Handy zeigen kann

static BLECharacteristic state;
static QueueHandle_t commands = xQueueCreate(12, COMMAND_SIZE);
static char stateText[MESSAGE_SIZE];
static bool active = false;
static bool statePending = false;
static int nextProfile = MAX_PROFILES;  // Platz, der als nächster gesendet wird
static bool allowed = false;
static char askingId[COMMAND_SIZE] = "";
static char allowedId[COMMAND_SIZE] = "";  // gilt bis zum Ausschalten, damit ein Funkloch keine neue Frage auslöst

// Läuft im Bluetooth-Task: nur ablegen, ausgeführt wird in loop()
static void onCommand(BLECharacteristic &characteristic, const BLEConnInfo &) {
  String text = characteristic.getStringValue();
  char command[COMMAND_SIZE] = "";
  if (text.length() == 0 || text.length() >= COMMAND_SIZE) return;
  strcpy(command, text.c_str());
  xQueueSend(commands, command, 0);
}

static bool start() {
  if (!BLE.begin("Ballistik-Dial")) return false;
  BLE.setMTU(517);  // eine Meldung passt so in ein Paket
  BLEServer server = BLE.createServer();
  server.advertiseOnDisconnect(true);
  BLEService service = server.createService(SERVICE);
  state = service.createCharacteristic(STATE, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadOpen);
  BLECharacteristic command = service.createCharacteristic(COMMAND, BLEProperty::Write, BLEPermission::WriteOpen);
  command.onWrite(onCommand);
  if (!server.start()) return false;
  BLEAdvertising advertising = BLE.getAdvertising();
  advertising.reset();
  advertising.addServiceUUID(SERVICE);
  advertising.setName("Ballistik-Dial");
  advertising.setScanResponse(true);
  return (bool)advertising.start();
}

static void forgetConnection() {
  allowed = false;
  askingId[0] = 0;
  xQueueReset(commands);
}

void phoneSwitch(bool on) {
  if (on == active) return;
  active = on;
  allowedId[0] = 0;
  if (!on) BLE.end();
  else if (!start()) Serial.println("Bluetooth startet nicht");
  forgetConnection();
  Serial.printf("Bluetooth %s, frei %lu\n", on ? "an" : "aus", (unsigned long)ESP.getFreeHeap());
}

bool phoneConnected() { return allowed; }
bool phoneAsking() { return askingId[0] != 0; }

static void allow() {
  allowed = true;
  statePending = true;
  phoneSendProfiles();
}

void phoneAnswer(bool yes) {
  if (yes) {
    strcpy(allowedId, askingId);
    allow();
  } else {
    BLEServer server = BLE.createServer();
    for (const BLEConnInfo &connection : server.getConnections()) server.disconnect(connection.getHandle());
  }
  askingId[0] = 0;
}

void phoneSend(const LiveState &live) {
  formatLiveState(live, stateText);
  statePending = true;
}

void phoneSendProfiles() { nextProfile = 0; }

bool phoneReceive(char *command) {
  if (!active || xQueueReceive(commands, command, 0) != pdTRUE) return false;
  if (strncmp(command, "hello ", 6) != 0) return allowed;
  if (strcmp(command, allowedId) == 0) allow();
  else strcpy(askingId, command);
  return false;
}

static bool notify(const char *text) { return (bool)state.notify((const uint8_t *)text, strlen(text)); }

void phoneLoop() {
  static uint32_t lastMs = 0;
  if (!active || millis() - lastMs < SEND_EVERY_MS) return;
  lastMs = millis();
  if (BLE.createServer().getConnectedCount() == 0) {
    if (allowed || phoneAsking()) forgetConnection();
    return;
  }
  if (!allowed) return;
  if (nextProfile < profiles.count) {
    char text[MESSAGE_SIZE];
    formatProfile(nextProfile, text);
    if (notify(text)) nextProfile++;
  } else if (statePending && notify(stateText)) statePending = false;
}
