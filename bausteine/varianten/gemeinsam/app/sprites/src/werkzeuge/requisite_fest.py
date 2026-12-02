#!/usr/bin/env python3
"""Schleife an einer festen Requisite ausrichten (Topf, Synth, Rad, Füße) und die Requisite festsetzen.

  python3 requisite_fest.py SHEET N X0 Y0 X1 Y1 [--fest] [--ref K] [--max R] [--out DATEI] [--bericht]

SHEET: waagerechtes Sheet mit N gleich großen Bildern. X0 Y0 X1 Y1: Rechteck um die Requisite im Bezugsbild K
(Standard 0). Für jedes Bild wird der ganzzahlige Versatz (dx, dy) in ±R px (Standard 8) gesucht, bei dem die
Requisite am besten auf die des Bezugsbilds passt (Zahl gleicher Pixel im Rechteck), und das ganze Bild um diesen
Versatz zurückgeschoben; Pixel, die dabei über den Rand fallen, gehen verloren (der Bericht nennt die Zahl).
--fest: danach die Requisite festsetzen wie beim Taiko (taiko_fixdrum.py): im Rechteck je Pixel die häufigste Farbe
über alle Bilder, wo sie in mindestens 3/4 der Bilder steht (Maske). In der Maske wird jedes Bild auf diese Farbe
gesetzt, außer wo das Bild eine Farbe hat, die in der Requisite nicht vorkommt (Dampf, Spritzer, Hände davor).
Größe, Bilderzahl und Reihenfolge bleiben gleich (Schlagbilder unverändert). Ohne --out wird SHEET überschrieben.
Braucht numpy und Pillow.
"""
import argparse
from collections import Counter

import numpy as np
from PIL import Image


def key(fr):
    k = (fr[..., 0].astype(np.int64) << 16) | (fr[..., 1].astype(np.int64) << 8) | fr[..., 2]
    k[fr[..., 3] == 0] = -1
    return k


def shift(fr, dx, dy):
    """Bild um (dx, dy) verschieben, Rand transparent"""
    H, W = fr.shape[:2]
    out = np.zeros_like(fr)
    ys, yd = (slice(0, H - dy), slice(dy, H)) if dy >= 0 else (slice(-dy, H), slice(0, H + dy))
    xs, xd = (slice(0, W - dx), slice(dx, W)) if dx >= 0 else (slice(-dx, W), slice(0, W + dx))
    out[yd, xd] = fr[ys, xs]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sheet"); ap.add_argument("n", type=int)
    ap.add_argument("box", type=int, nargs=4)
    ap.add_argument("--fest", action="store_true"); ap.add_argument("--ref", type=int, default=0)
    ap.add_argument("--max", type=int, default=8); ap.add_argument("--out")
    a = ap.parse_args()
    img = np.array(Image.open(a.sheet).convert("RGBA"))
    n = a.n; w = img.shape[1] // n; H = img.shape[0]
    F = [img[:, i * w:(i + 1) * w].copy() for i in range(n)]
    x0, y0, x1, y1 = a.box
    ref = key(F[a.ref])[y0:y1, x0:x1]
    region = ref >= 0
    moved, lost = [], 0
    for i, fr in enumerate(F):
        best = None
        for dy in range(-a.max, a.max + 1):
            for dx in range(-a.max, a.max + 1):
                s = key(shift(fr, dx, dy))[y0:y1, x0:x1]
                sc = int(((s == ref) & region).sum())
                if best is None or sc > best[0] or (sc == best[0] and abs(dx) + abs(dy) < abs(best[1]) + abs(best[2])):
                    best = (sc, dx, dy)
        _, dx, dy = best
        g = shift(fr, dx, dy)
        lost += int((fr[..., 3] > 0).sum() - (g[..., 3] > 0).sum())
        F[i] = g
        moved.append((dx, dy))
    print("Versatz je Bild (dx, dy):", moved, " verlorene Pixel am Rand:", lost)
    if a.fest:
        K = np.stack([key(f) for f in F])[:, y0:y1, x0:x1]
        mode = np.full(K.shape[1:], -1, np.int64); mask = np.zeros(K.shape[1:], bool)
        for y in range(K.shape[1]):
            for x in range(K.shape[2]):
                c, k = Counter(K[:, y, x].tolist()).most_common(1)[0]
                if c >= 0 and k * 4 >= 3 * n:
                    mode[y, x] = c; mask[y, x] = True
        pal = set(mode[mask].tolist())
        changed = 0
        for i, fr in enumerate(F):
            sub = fr[y0:y1, x0:x1]
            k = key(sub)
            fore = (k >= 0) & ~np.isin(k, list(pal))          # eigene Farbe davor (Dampf, Hand): bleibt
            put = mask & ~fore
            new = np.stack([(mode >> 16) & 255, (mode >> 8) & 255, mode & 255, np.full_like(mode, 255)], -1).astype(np.uint8)
            changed += int((put & (k != mode)).sum())
            sub[put] = new[put]
        print(f"Requisite fest: {int(mask.sum())} Pixel, {changed} Pixel in den Bildern angeglichen")
    out = np.concatenate(F, 1)
    Image.fromarray(out).save(a.out or a.sheet)


if __name__ == "__main__":
    main()
