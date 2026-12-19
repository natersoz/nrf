# Temperature probe calibration

Resistance of each smoker probe at three temperatures, measured with an
ohmmeter between the plug's tip and sleeve. The first row records the
actual temperature at each point: room temperature varies, and the
boiling point depends on elevation and barometric pressure.

| Probe | Room temperature (Ohm) | Ice water temperature | Ice water (Ohm) | Hot water temperature | Hot water (Ohm) |
|-------|------------------------|-----------------------|-----------------|-----------------------|-----------------|
| Temp. | 22.8 C (73 F)          | per probe             | per probe       | per probe             | per probe       |
| 1     | 100.3 k                | 1.7 C (35 F)          | 182 k ?         |                       |                 |
| 2     | 104.7 k                | 4.4 C (40 F)          | 284 k           | 67.8 C (154 F)        | 17.3 k          |
| 3     | 110.2 k                | 1.7 C (35 F)          | 317 k           | 76.1 C (169 F)        | 11.5 k          |
| 4     | 110.6 k                | 1.7 C (35 F)          | 313 k           | 65.0 C (149 F)        | 19.2 k          |
| 6     | 106.9 k                | 1.1 C (34 F)          | 320 k           | 72.8 C (163 F)        | 15.2 k          |
| 7     | 112.4 k                | 1.7 C (35 F)          | 300 k           | 76.7 C (170 F)        | 13.5 k          |

Probe 1 is broken: in ice water it read 107 k at 34 F, 106 k at
33 F, then 182 k at 35 F, and kept drifting up over time. The other
probes nearly tripled from their room temperature values, to about
300 k. It is probably damaged, and too slow to be useful.

All six probes have a 3.5 mm, 2-conductor (mono, tip and sleeve) plug:
it fits a MacBook headphone jack.

Meter lead resistance (leads shorted): ___ Ohm

Elevation or barometric pressure at the boiling measurement: ___

## Fitted coefficients

Fitted to each working probe's three readings above (room, ice water,
hot water). T is in kelvin, R in Ohm, ln is the natural log.

### Steinhart-Hart

    1/T = A + B ln(R) + C ln(R)^3

Three points give an exact fit, with no residual to judge it by.

| Probe | A             | B            | C             |
|-------|---------------|--------------|---------------|
| 2     | -7.336332e-05 | 3.314068e-04 | -2.450037e-07 |
| 3     |  1.083245e-03 | 1.767952e-04 |  1.553414e-07 |
| 4     |  8.024360e-04 | 2.097719e-04 |  8.956126e-08 |
| 6     |  3.305528e-04 | 2.717190e-04 | -6.312544e-08 |
| 7     |  9.378303e-04 | 1.858667e-04 |  1.777041e-07 |

Good from 0 to about 75 C only. Above the measured range the fits
spread apart: at 2 k they give 128 to 155 C, at 500 Ohm 178 to 246 C.
The readings span too little, with about 1 C of error each, to fix C:
probes 2 and 6 came out with a negative C, which these parts should
not have. Probe 3's hot reading is suspect and skews its curve.

### B equation

    1/T = 1/T25 + ln(R / R25) / B,   T25 = 298.15 K

Least squares fit through the same three points.

| Probe | R25 (Ohm) | B    | Worst miss | T at 2 k |
|-------|-----------|------|------------|----------|
| 2     | 98.2 k    | 4157 | 0.8 C      | 141 C    |
| 3     | 95.7 k    | 4294 | 0.7 C      | 135 C    |
| 4     | 98.4 k    | 4104 | 0.3 C      | 143 C    |
| 6     | 97.9 k    | 4027 | 0.3 C      | 146 C    |
| 7     | 98.6 k    | 3990 | 0.7 C      | 148 C    |

Use these until there is a reading at pit temperature. Their spread at
2 k is still 13 C: a point near 150 C (an oven with a reference
thermometer beside the probes) is needed before either fit can be
trusted in the pit, and then Steinhart-Hart is the better model.
