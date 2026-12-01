#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""PNG-Spritesheet -> C-Kopf für das Gerüst (ADR 0062): Bilder waagerecht nebeneinander, gleich groß, transparenter
Hintergrund. Ergebnis: Palette mit höchstens 15 Farben (Index 0 = transparent) in RGB565 und 4 Bit je Pixel, zwei Pixel
je Byte (oberes Halbbyte zuerst), als `static const gm_spr_t NAME` (app/gm_sprite.h).

Aufruf: spr2c.py SHEET.png FRAMES NAME AUSGABE.h [BREITExHÖHE]
Mit BREITExHÖHE wird jedes Bild darauf verkleinert (Lanczos, Alpha hart bei 140), z. B. für die Seitenecke (52x53).
Mehr als 15 Farben werden auf 15 verkleinert (Pillow, ohne Dithering) und gemeldet."""
import sys
from PIL import Image


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def scaled(im, frames, tw, th):
    """Jedes Bild verkleinern und die Pixel wieder den Farben des Originals zuordnen (die Palette bleibt)."""
    w = im.width // frames
    src = sorted({(r, g, b) for r, g, b, a in zip(*[iter(im.tobytes())] * 4) if a >= 128})
    out = Image.new("RGBA", (tw * frames, th), (0, 0, 0, 0))
    for f in range(frames):
        sm = im.crop((f * w, 0, f * w + w, im.height)).resize((tw, th), Image.LANCZOS)
        px = sm.load()
        for y in range(th):
            for x in range(tw):
                r, g, b, a = px[x, y]
                if a < 140:
                    px[x, y] = (0, 0, 0, 0)
                    continue
                c = min(src, key=lambda q: (q[0] - r) ** 2 * 3 + (q[1] - g) ** 2 * 4 + (q[2] - b) ** 2 * 2)
                px[x, y] = (*c, 255)
        out.paste(sm, (f * tw, 0))
    return out


def main(path, frames, name, out, size=None):
    im = Image.open(path).convert("RGBA")
    if im.width % frames:
        sys.exit(f"{path}: Breite {im.width} nicht durch {frames} Bilder teilbar")
    if size:
        tw, th = (int(v) for v in size.lower().split("x"))
        im = scaled(im, frames, tw, th)
    W, H = im.size
    w = W // frames
    if w > 255 or H > 255:
        sys.exit("höchstens 255 x 255 je Bild")
    data = list(zip(*[iter(im.tobytes())] * 4))
    opaque = [(r, g, b) for r, g, b, a in data if a >= 128]
    colors = sorted(set(opaque))
    if len(colors) > 15:
        print(f"{path}: {len(colors)} Farben, verkleinert auf 15", file=sys.stderr)
        rgb = Image.new("RGB", im.size)
        rgb.paste(im.convert("RGB"))
        q = rgb.quantize(colors=15, dither=Image.Dither.NONE)
        pal = q.getpalette()[:45]
        colors = [tuple(pal[i:i + 3]) for i in range(0, 45, 3)]
        idx = list(q.tobytes())
        alpha = [a for *_, a in data]
        lut = {i: i + 1 for i in range(15)}
        index = [lut[i] if alpha[k] >= 128 else 0 for k, i in enumerate(idx)]
    else:
        lut = {c: i + 1 for i, c in enumerate(colors)}
        index = [lut[(r, g, b)] if a >= 128 else 0 for r, g, b, a in data]
    px = []
    for f in range(frames):
        nib = [index[y * W + f * w + x] for y in range(H) for x in range(w)]
        if len(nib) & 1:
            nib.append(0)
        px += [(nib[i] << 4) | nib[i + 1] for i in range(0, len(nib), 2)]
    pal = [0] + [rgb565(*c) for c in colors] + [0] * (15 - len(colors))
    with open(out, "w") as o:
        o.write(f"/* SPDX-License-Identifier: GPL-3.0-only */\n/* Erzeugt von tools/spr2c.py aus {path.split('/')[-1]}"
                f" ({w} x {H}, {frames} Bilder, {len(colors)} Farben). Nicht von Hand ändern. */\n")
        o.write(f"static const uint16_t {name}_pal[16] = {{{', '.join(f'0x{c:04x}' for c in pal)}}};\n")
        o.write(f"static const uint8_t {name}_px[{len(px)}] = {{\n")
        for i in range(0, len(px), 24):
            o.write("    " + ", ".join(f"0x{b:02x}" for b in px[i:i + 24]) + ",\n")
        o.write("};\n")
        o.write(f"static const gm_spr_t {name} = {{{w}, {H}, {frames}, {name}_pal, {name}_px}};\n")
    print(f"{out}: {w} x {H}, {frames} Bilder, {len(colors)} Farben, {len(px)} Byte")


if __name__ == "__main__":
    if len(sys.argv) not in (5, 6):
        sys.exit(__doc__)
    main(sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4], sys.argv[5] if len(sys.argv) == 6 else None)
