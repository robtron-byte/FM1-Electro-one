#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""sh101: Ladder 2× gegen 4× (SH101_LADDER_2X, ADR 0049): ladder_cmp.py <Ordner 4×> <Ordner 2×>
Je Testvektor: Fehlerenergie unter dem Signal (dB) und Pegelunterschied (RMS, dB). Nur Angabe, kein Test."""
import array, math, os, sys, wave
def read(p):
    with open(p, 'rb') as f: d = f.read()
    i = d.index(b'data') + 8   # (float32 mono, wie test.c schreibt)
    a = array.array('f'); a.frombytes(d[i:i + (len(d) - i) // 4 * 4]); return a
a_dir, b_dir = sys.argv[1], sys.argv[2]
print("sh101 Ladder 2× gegen 4× (Fehlerenergie unter dem Signal, Pegelunterschied):")
for n in sorted(f for f in os.listdir(a_dir) if f.endswith('.wav')):
    if not os.path.exists(os.path.join(b_dir, n)): continue
    x, y = read(os.path.join(a_dir, n)), read(os.path.join(b_dir, n))
    m = min(len(x), len(y)); e = s = sy = 0.0
    for i in range(m): d = x[i] - y[i]; e += d * d; s += x[i] * x[i]; sy += y[i] * y[i]
    if s <= 0: continue
    print(f"  {n[:-4]:22} {10 * math.log10(max(e, 1e-30) / s):7.1f} dB   Pegel {10 * math.log10(max(sy, 1e-30) / s):+5.2f} dB")
