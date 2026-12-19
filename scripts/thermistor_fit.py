#!/usr/bin/env python3
"""
Fit Steinhart-Hart and B equation coefficients to each thermistor probe's
readings in docs/probe_calibration.md, and print them as Markdown tables
ready to paste into that document.

usage: thermistor_fit.py [-i docs/probe_calibration.md]

The readings come from the document's first table. Each column whose
header ends in "(Ohm)" holds resistances; the temperature for each
reading is in the column of the same name ending in "temperature" when
there is one (for example "Ice water temperature" for "Ice water (Ohm)"),
else in the "Temp." row of the resistance column itself. Temperatures
are read in C, as in "22.8 C (73 F)"; resistances as "317 k", "1.2 M" or
"820". A blank cell, or one with a '?', is skipped. A probe with fewer
than 3 readings is not fitted.

Models, with T in kelvin, R in Ohm and ln the natural log:

    Steinhart-Hart   1/T = A + B ln(R) + C ln(R)^3
    B equation       1/T = 1/T25 + ln(R / R25) / B,   T25 = 298.15 K

Both are least squares fits in 1/T (Steinhart-Hart) or ln(R) (B
equation); with exactly 3 readings Steinhart-Hart passes through all of
them. A last table gives the temperature each fit reports for a set of
resistances, which shows how far the fits agree outside the range the
readings cover.

Only the Python standard library is required.
"""
import argparse
import math
import re
import sys

KELVIN = 273.15
T25 = 25.0 + KELVIN
# Resistances at which to compare the fits: ice, room, meat, pit, sear.
COMPARE_OHMS = [300e3, 100e3, 15e3, 4e3, 2e3, 500.0]


def parse_temperature(cell):
    match = re.search(r'(-?\d+(?:\.\d+)?)\s*C\b', cell)
    return float(match.group(1)) if match else None


def parse_resistance(cell):
    match = re.fullmatch(r'(\d+(?:\.\d+)?)\s*([kM]?)', cell.strip())
    if not match:
        return None
    scale = {'': 1.0, 'k': 1e3, 'M': 1e6}[match.group(2)]
    return float(match.group(1)) * scale


def table_rows(lines):
    """Return the cells of each row of the first Markdown table."""
    rows = []
    for line in lines:
        if line.startswith('|'):
            rows.append([cell.strip() for cell in line.strip().strip('|').split('|')])
        elif rows:
            break
    return rows


def read_probes(path):
    """Return {probe: [(temperature C, resistance Ohm), ...]}."""
    with open(path, encoding='ascii') as doc:
        rows = table_rows(doc.read().splitlines())
    if len(rows) < 3:
        sys.exit(f'{path}: no readings table found')
    header = rows[0]
    body = [row for row in rows[2:] if len(row) == len(header)]
    temp_row = next((row for row in body if row[0] == 'Temp.'), None)

    pairs = []      # (resistance column, temperature column or None)
    for col, name in enumerate(header):
        if name.endswith('(Ohm)'):
            temp_name = name[:-len('(Ohm)')].strip() + ' temperature'
            pairs.append((col, header.index(temp_name) if temp_name in header else None))

    probes = {}
    for row in body:
        if not row[0].isdigit():
            continue
        readings = []
        for r_col, t_col in pairs:
            r_cell = row[r_col]
            t_cell = row[t_col] if t_col is not None else (temp_row[r_col] if temp_row else '')
            if '?' in r_cell or '?' in t_cell:
                continue
            ohms = parse_resistance(r_cell)
            celsius = parse_temperature(t_cell)
            if ohms is not None and celsius is not None:
                readings.append((celsius, ohms))
        probes[int(row[0])] = readings
    return probes


def least_squares(rows, values):
    """Solve rows * x = values in the least squares sense (modified
    Gram-Schmidt QR), better conditioned than the normal equations."""
    n = len(rows[0])
    q = [[row[j] for row in rows] for j in range(n)]       # columns
    r = [[0.0] * n for _ in range(n)]
    for j in range(n):
        for i in range(j):
            r[i][j] = sum(a * b for a, b in zip(q[i], q[j]))
            q[j] = [b - r[i][j] * a for a, b in zip(q[i], q[j])]
        r[j][j] = math.sqrt(sum(b * b for b in q[j]))
        q[j] = [b / r[j][j] for b in q[j]]
    qtv = [sum(a * b for a, b in zip(q[j], values)) for j in range(n)]
    x = [0.0] * n
    for j in reversed(range(n)):
        x[j] = (qtv[j] - sum(r[j][k] * x[k] for k in range(j + 1, n))) / r[j][j]
    return x


def fit_steinhart_hart(readings):
    rows = [[1.0, math.log(r), math.log(r) ** 3] for _, r in readings]
    values = [1.0 / (t + KELVIN) for t, _ in readings]
    a, b, c = least_squares(rows, values)
    return lambda ohms: 1.0 / (a + b * math.log(ohms) + c * math.log(ohms) ** 3) - KELVIN, (a, b, c)


def fit_b_equation(readings):
    rows = [[1.0, 1.0 / (t + KELVIN) - 1.0 / T25] for t, _ in readings]
    values = [math.log(r) for _, r in readings]
    ln_r25, b = least_squares(rows, values)
    return lambda ohms: 1.0 / (1.0 / T25 + (math.log(ohms) - ln_r25) / b) - KELVIN, (math.exp(ln_r25), b)


def ohms_text(ohms):
    if ohms >= 1e6:
        return f'{ohms / 1e6:.1f} M'
    if ohms >= 1e3:
        return f'{ohms / 1e3:.1f} k'
    return f'{ohms:.0f}'


def worst_miss(temp_c, readings):
    return max(abs(temp_c(r) - t) for t, r in readings)


def print_table(header, rows):
    widths = [max(len(cell) for cell in col) for col in zip(header, *rows)]
    line = lambda cells: '| ' + ' | '.join(c.ljust(w) for c, w in zip(cells, widths)) + ' |'
    print(line(header))
    print('|' + '|'.join('-' * (w + 2) for w in widths) + '|')
    for row in rows:
        print(line(row))
    print()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('-i', '--input', default='docs/probe_calibration.md',
                        help='calibration document (default: %(default)s)')
    args = parser.parse_args()

    probes = read_probes(args.input)
    fits = {}
    for probe, readings in sorted(probes.items()):
        if len(readings) < 3:
            print(f'probe {probe}: {len(readings)} usable readings, not fitted', file=sys.stderr)
            continue
        fits[probe] = (readings, fit_steinhart_hart(readings), fit_b_equation(readings))
    if not fits:
        sys.exit(f'{args.input}: no probe has 3 usable readings')

    print('Steinhart-Hart\n')
    print_table(['Probe', 'A', 'B', 'C', 'Worst miss'],
                [[str(p), f'{a: .6e}', f'{b: .6e}', f'{c: .6e}', f'{worst_miss(sh, rd):.1f} C']
                 for p, (rd, (sh, (a, b, c)), _) in fits.items()])

    print('B equation\n')
    print_table(['Probe', 'R25 (Ohm)', 'B', 'Worst miss', 'T at 2 k'],
                [[str(p), ohms_text(r25), f'{b:.0f}', f'{worst_miss(be, rd):.1f} C', f'{be(2e3):.0f} C']
                 for p, (rd, _, (be, (r25, b))) in fits.items()])

    print('Temperature (C) each fit gives at a resistance\n')
    rows = []
    for p, (_, (sh, _), (be, _)) in fits.items():
        rows.append([f'{p} S-H'] + [f'{sh(r):.1f}' for r in COMPARE_OHMS])
        rows.append([f'{p} B'] + [f'{be(r):.1f}' for r in COMPARE_OHMS])
    print_table(['Probe, fit'] + [ohms_text(r) for r in COMPARE_OHMS], rows)


if __name__ == '__main__':
    main()
