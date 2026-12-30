// Sollwerte aus dem Rechenkern der App: node test/make_cases.mjs > test/cases.txt
import { readFileSync } from 'node:fs';
import { solve } from '../../balistics/core/ballistics.js';

const app = new URL('../../balistics/', import.meta.url);
const profiles = JSON.parse(readFileSync(new URL('test/reference.json', app))).map((c) => c.profile);
const alps = { sightHeightCm: 5, zeroRangeM: 200, zeroTempC: 15, zeroPressureHpa: 850, dragModel: 'G1', v0TempC: 15 };
profiles.push({ ...alps, bc: 0.535, v0: 960 }, { ...alps, bc: 0.775, v0: 860 }, { ...alps, bc: 0.67, v0: 970 }, { ...alps, bc: 0.535, v0: 960, zeroHeightCm: 4, zeroRangeM: 100 });
const distances = Array.from({ length: 20 }, (_, i) => 50 * (i + 1));

for (const p of profiles) {
  const full = { weightG: 10, diameterMm: 7.82, lengthMm: 31, twistMm: 279, twistRight: true, zeroHeightCm: 0, powderSens: 0, ...p, clickUnit: 'mrad', clickValue: 0.1 };
  for (const [lookAngleDeg, pressureHpa] of [[-45, 0], [-20, 0], [0, 0], [16, 0], [45, 0], [0, 700], [16, 700], [0, 1040], [-20, 950]].map(([a, hPa]) => [a, hPa || full.zeroPressureHpa])) {
    // wie simpleConditions() in store.js, aber mit wählbarem Luftdruck
    const conditions = { tempC: full.zeroTempC, pressureHpa, humidity: 50, windSpeed: 0, windFromDeg: 90, lookAngleDeg };
    for (const row of solve(full, conditions, distances)) {
      const v0 = full.v0 + full.powderSens * (full.zeroTempC - full.v0TempC);
      console.log(full.dragModel === 'G7' ? 7 : 1, full.bc, v0, full.sightHeightCm, full.zeroRangeM, full.zeroHeightCm, full.zeroTempC, full.zeroPressureHpa,
        lookAngleDeg, pressureHpa, row.distance, row.reached ? row.elevationMrad : 9999, row.reached ? row.mach : 0);
    }
  }
}
