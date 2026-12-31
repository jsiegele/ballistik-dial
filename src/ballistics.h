#pragma once
// Rechenkern der Ballistik-App, beschränkt auf die Höhe ohne Wind. Ohne Wind und Erdrotation bleibt die Bahn in einer Ebene.

enum class DragModel { G1, G7 };
enum class ClickUnit { MRAD, MOA };

struct Profile {
  char name[32];
  DragModel dragModel;
  float bc;
  float v0;  // m/s bei v0TempC
  float sightHeightCm;
  float zeroRangeM;
  float zeroHeightCm;
  float zeroTempC;
  float zeroPressureHpa;
  ClickUnit clickUnit;
  float clickValue;
  float v0TempC = 15;
  float powderSens = 0;  // m/s je °C
};

struct Conditions {
  float distance;  // m, schräg gemessen
  float lookAngleDeg;
  float pressureHpa;  // am Standort, nicht auf Meereshöhe umgerechnet
  float tempC;
};

struct Shot {
  bool reached;
  float elevationMrad;
  float dropCm;  // negativ = Treffpunkt unter der Visierlinie
  float mach;
};

float zeroAngle(const Profile &profile);  // rad, einmal je Profil
Shot solve(const Profile &profile, float zeroAngle, const Conditions &conditions);
float toClicks(const Profile &profile, float mrad);
float altitudeFromPressure(float pressureHpa);  // m
