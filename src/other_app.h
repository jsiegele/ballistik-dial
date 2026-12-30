#pragma once
#include <Arduino.h>
#include <esp_ota_ops.h>

// Ballistik und Nachtuhr liegen gemeinsam auf dem Board. Die BOOT-Taste startet die jeweils andere App.
static const int BOOT_BUTTON = 0;

inline void startOtherApp() {
  esp_err_t result = esp_ota_set_boot_partition(esp_ota_get_next_update_partition(nullptr));
  if (result == ESP_OK) ESP.restart();
  Serial.printf("Andere App startet nicht: %s\n", esp_err_to_name(result));
}

inline void handleAppButton() {
  static bool wasDown = false;
  bool down = digitalRead(BOOT_BUTTON) == LOW;
  bool released = wasDown && !down;  // erst beim Loslassen: gedrückt gehalten startet der Chip im Lademodus
  wasDown = down;
  if (released) startOtherApp();
}
