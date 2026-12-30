#include "board.h"
#include <Arduino.h>
#include <Wire.h>

static const int PIN_SDA = 47, PIN_SCL = 48;
static const uint8_t TOUCH = 0x38;  // FT3168
static const uint8_t IMU = 0x6B;    // QMI8658, SA0 liegt auf Masse

static bool writeRegister(uint8_t device, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(device);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool readRegisters(uint8_t device, uint8_t reg, uint8_t *data, size_t length) {
  Wire.beginTransmission(device);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(device, length) != length) return false;
  Wire.readBytes(data, length);
  return true;
}

void sensorsBegin() {
  Wire.begin(PIN_SDA, PIN_SCL, 300000);
  bool touchOk = writeRegister(TOUCH, 0x00, 0x00);  // Normalbetrieb
  uint8_t imuId = 0;
  readRegisters(IMU, 0x00, &imuId, 1);
  writeRegister(IMU, 0x02, 0x40);  // Adresse zählt weiter, Little Endian
  writeRegister(IMU, 0x03, 0x06);  // ±2 g, 125 Hz
  writeRegister(IMU, 0x08, 0x01);  // nur Beschleunigung
  Serial.printf("Touch %s, IMU-ID 0x%02x (soll 0x05)\n", touchOk ? "ok" : "FEHLT", imuId);
}

bool readTouch(int *x, int *y) {
  uint8_t d[5];
  if (!readRegisters(TOUCH, 0x02, d, 5) || (d[0] & 0x0F) == 0) return false;
  *x = (d[1] & 0x0F) << 8 | d[2];
  *y = (d[3] & 0x0F) << 8 | d[4];
  return true;
}

bool readAcceleration(float g[3]) {
  uint8_t d[6];
  if (!readRegisters(IMU, 0x35, d, 6)) return false;
  for (int i = 0; i < 3; i++) g[i] = (int16_t)(d[2 * i + 1] << 8 | d[2 * i]) / 16384.0f;
  return true;
}
