#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Platzhalter bis zur SpriteCook-Figur (ADR 0062): ein eigener, einfacher Boxer am Sandsack aus Grundformen,
48 x 48, 8 Bilder (Deckung, Ausholen, Schlag, Treffer, Sack schwingt, zurück). Schreibt app/sprites/src/placeholder_boxer.png."""
from PIL import Image, ImageDraw
import os, sys

W = H = 48
OUT = os.path.join(os.path.dirname(__file__), "..", "app", "sprites", "src", "placeholder_boxer.png")
INK, SKIN, HAIR, BAND, JACKET, SHORTS, GLOVE, BAG, BAGHI, CHAIN = (
    (20, 20, 28), (236, 188, 140), (60, 40, 30), (230, 60, 50), (60, 110, 220),
    (40, 40, 60), (220, 40, 40), (140, 80, 40), (180, 110, 60), (150, 150, 160))
REACH = [0, -1, 5, 10, 8, 5, 2, 0]      # Führhand nach vorn, je Bild
SWING = [0, 0, 0, 1, 3, 2, 1, 0]        # Sack nach dem Treffer
BOB = [0, 1, 1, 0, 0, 0, 0, 0]          # Körper beim Ausholen etwas tiefer


def frame(f):
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    s, b = SWING[f], BOB[f]
    # Sandsack an der Kette
    d.line([(39, 0), (39 + s // 2, 6)], fill=CHAIN)
    d.rounded_rectangle([34 + s, 6, 45 + s, 30], radius=3, fill=BAG, outline=INK)
    d.line([(36 + s, 9), (36 + s, 27)], fill=BAGHI)
    # Beine und Hose
    d.line([(14, 33 + b), (11, 46)], fill=INK, width=3)
    d.line([(20, 33 + b), (23, 46)], fill=INK, width=3)
    d.rectangle([12, 30 + b, 22, 35 + b], fill=SHORTS, outline=INK)
    # Oberkörper (Jacke)
    d.rounded_rectangle([12, 18 + b, 22, 31 + b], radius=2, fill=JACKET, outline=INK)
    # Kopf mit Haar und Stirnband
    d.ellipse([12, 6 + b, 22, 17 + b], fill=SKIN, outline=INK)
    d.chord([12, 6 + b, 22, 17 + b], 180, 360, fill=HAIR, outline=INK)
    d.line([(12, 10 + b), (22, 10 + b)], fill=BAND)
    d.line([(11, 10 + b), (8, 12 + b)], fill=BAND)          # Bandenden hinten
    d.point((20, 12 + b), fill=INK)                          # Auge
    # hintere Hand in Deckung am Kinn
    d.line([(15, 21 + b), (21, 19 + b)], fill=JACKET, width=2)
    d.ellipse([20, 15 + b, 25, 20 + b], fill=GLOVE, outline=INK)
    # Führhand: Arm nach vorn, Handschuh vorn
    r = REACH[f]
    gx = 24 + r
    d.line([(20, 22 + b), (gx, 22 + b)], fill=JACKET, width=2)
    d.ellipse([gx, 19 + b, gx + 6, 25 + b], fill=GLOVE, outline=INK)
    if f == 3:                                               # Treffer: kurzer Strich am Sack
        d.line([(31 + s, 18), (29 + s, 16)], fill=(255, 240, 120))
    return im


def main():
    sheet = Image.new("RGBA", (W * 8, H), (0, 0, 0, 0))
    for f in range(8):
        sheet.paste(frame(f), (f * W, 0))
    sheet.save(OUT)
    print(OUT)


if __name__ == "__main__":
    sys.exit(main())
