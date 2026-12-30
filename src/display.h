#pragma once
#include <stdint.h>

void displayBegin();  // Panel starten und bei LVGL anmelden
void setBrightness(uint8_t value);
void setRotation(int turns);  // Vierteldrehungen im Uhrzeigersinn
