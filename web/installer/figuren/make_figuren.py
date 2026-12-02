#!/usr/bin/env python3
"""Maskottchen der Firmwares für den Web-Installer (ADR 0054), aus den Sprite-Quellen der Geräte.

  python3 web/installer/figuren/make_figuren.py

Quelle: bausteine/varianten/gemeinsam/app/sprites/src/<figur>_still.png und <figur>_loop.png (README dort).
Welche Figur zu welcher Firmware gehört, steht in beschreibungen.json (Feld "figur").
Ergebnis hier im Ordner (wird eingecheckt, make_site.py kopiert es nur; der Pages-Build braucht kein Pillow):
  <figur>.png        Standbild, auf die Figur zugeschnitten
  <figur>_loop.png   Schleife: alle Bilder auf den gemeinsamen Umriss zugeschnitten, waagerecht nebeneinander
  figuren.json       je Figur Größe des Standbilds, Bildgröße und Bildzahl der Schleife
Die Bilder werden verlustfrei als Palettenbild (≤ 16 Farben + transparent) gespeichert, das hält die Seite schnell.
Braucht Pillow.
"""
import json
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent.parent
SRC = ROOT / "bausteine" / "varianten" / "gemeinsam" / "app" / "sprites" / "src"
# Bilder je Schleife (README der Sprites): Boxer 8, alle anderen 16
FRAMES = {"boxer": 8}


def save(im, path):
    """RGBA mit hartem Alpha -> Palettenbild mit transparentem Index 0, verlustfrei"""
    im = im.convert("RGBA")
    px = im.load()
    colors = {}
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = px[x, y]
            if a >= 128:
                colors.setdefault((r, g, b), len(colors) + 1)
    if len(colors) > 255:
        raise SystemExit(f"{path.name}: zu viele Farben ({len(colors)})")
    out = Image.new("P", im.size, 0)
    o = out.load()
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = px[x, y]
            o[x, y] = colors[(r, g, b)] if a >= 128 else 0
    pal = [0, 0, 0]
    for c in sorted(colors, key=colors.get):
        pal += list(c)
    out.putpalette(pal)
    out.save(path, optimize=True, transparency=0)


def main():
    meta = json.loads((HERE.parent / "beschreibungen.json").read_text(encoding="utf-8"))
    figuren = sorted({v["figur"] for k, v in meta.items() if isinstance(v, dict) and v.get("figur")})
    info = {}
    for f in figuren:
        still = Image.open(SRC / f"{f}_still.png").convert("RGBA")
        still = still.crop(still.getbbox())
        save(still, HERE / f"{f}.png")
        sheet = Image.open(SRC / f"{f}_loop.png").convert("RGBA")
        n = FRAMES.get(f, 16)
        fw = sheet.width // n
        frames = [sheet.crop((i * fw, 0, (i + 1) * fw, sheet.height)) for i in range(n)]
        boxes = [fr.getbbox() for fr in frames if fr.getbbox()]
        box = (min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes))
        w, h = box[2] - box[0], box[3] - box[1]
        out = Image.new("RGBA", (w * n, h), (0, 0, 0, 0))
        for i, fr in enumerate(frames):
            out.paste(fr.crop(box), (i * w, 0))
        save(out, HERE / f"{f}_loop.png")
        info[f] = {"still": list(still.size), "loop": [w, h], "frames": n}
        print(f"  {f:10s} Standbild {still.width}×{still.height}  Schleife {n} × {w}×{h}  "
              f"{(HERE / f'{f}.png').stat().st_size + (HERE / f'{f}_loop.png').stat().st_size} Bytes")
    (HERE / "figuren.json").write_text(json.dumps(info, indent=1) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
