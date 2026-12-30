#pragma once
// Rechenkern der Ballistik-App, beschränkt auf die einfache Ansicht: Höhe ohne Wind,
// Temperatur wie beim Einschießen. Ohne Wind und Erdrotation bleibt die Bahn in einer Ebene.

enum class DragModel { G1, G7 };
enum class ClickUnit { MRAD, MOA };

struct Profile {
  const char *name;
  DragModel dragModel;
  float bc;
  float v0;  // m/s bei der Temperatur vom Einschießen
  float sightHeightCm;
  float zeroRangeM;
  float zeroHeightCm;
  float zeroTempC;
  float zeroPressureHpa;
  ClickUnit clickUnit;
  float clickValue;
};

struct Conditions {
  float distance;  // m, schräg gemessen
  float lookAngleDeg;
  float pressureHpa;  // am Standort, nicht auf Meereshöhe umgerechnet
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
