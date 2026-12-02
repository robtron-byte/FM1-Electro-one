"""KI-Sheet (Raster cols x rows, grüner Hintergrund) -> Pixel-Sheet waagerecht, gleich große Bilder, transparent,
gemeinsame Palette <= N Farben, ausgerichtet an der rechten Kante und Fußlinie (Trommel steht fest).
Schnitt an der leersten Linie (kiki-pixel-gif), Rastererkennung wie dotomata.
Aufruf: python3 sheet2sprite.py sheet.png out_prefix [cols rows farben ms right|feet|none]"""
import sys
import numpy as np
from PIL import Image
inp, out = sys.argv[1:3]
cols = int(sys.argv[3]) if len(sys.argv) > 3 else 4; rows = int(sys.argv[4]) if len(sys.argv) > 4 else 4
ncol = int(sys.argv[5]) if len(sys.argv) > 5 else 15; ms = int(sys.argv[6]) if len(sys.argv) > 6 else 110
mode = sys.argv[7] if len(sys.argv) > 7 else 'right'   # right = rechte Kante (feste Requisite), feet = Fußmitte, none
rgb = np.array(Image.open(inp).convert('RGB')).astype(np.int16)
is_bg = (rgb[..., 1] - np.maximum(rgb[..., 0], rgb[..., 2])) > 45

def find_cuts(occ, n):
    size = len(occ); step = size / n; cuts = [0]; win = int(step * .12)
    for i in range(1, n):
        c = int(round(i * step)); lo, hi = max(1, c - win), min(size - 1, c + win); seg = occ[lo:hi]
        cuts.append(lo + min(range(len(seg)), key=lambda k: (seg[k], abs(lo + k - c))))
    return cuts + [size]

def edge_profile(c, bg, axis):
    if axis == 1: d = np.abs(c[:, 1:] - c[:, :-1]).sum(2); a, b = bg[:, 1:], bg[:, :-1]
    else: d = np.abs(c[1:] - c[:-1]).sum(2); a, b = bg[1:], bg[:-1]
    e = ((d > 60) & ~(a & b)) | (a != b)
    return e.sum(axis=0 if axis == 1 else 1).astype(float)

def scores(prof, sizes, step):
    n = len(prof) + 1; cen = np.arange(n) + .5; tot = prof.sum(); best = []; offs = []
    for s in sizes:
        o = np.arange(0, s, step); cells = np.floor((cen[None] - o[:, None]) / s)
        bd = cells[:, 1:] != cells[:, :-1]
        sc = (bd * prof[None]).sum(1) / max(tot, 1) - bd.sum(1) / len(prof)
        j = int(np.argmax(sc)); best.append(sc[j]); offs.append(o[j])
    return np.array(best), np.array(offs)

fg = ~is_bg
xs_c = find_cuts(fg.sum(0), cols); ys_c = find_cuts(fg.sum(1), rows)
cells = [(ys_c[r], ys_c[r + 1], xs_c[c], xs_c[c + 1]) for r in range(rows) for c in range(cols)]
# gemeinsame Rastergröße über alle Zellen
px = sum(np.pad(edge_profile(rgb[y0:y1, x0:x1], is_bg[y0:y1, x0:x1], 1), (0, 0)) [:min(x1 - x0 for _, _, x0, x1 in cells) - 1] for y0, y1, x0, x1 in cells)
py = sum(edge_profile(rgb[y0:y1, x0:x1], is_bg[y0:y1, x0:x1], 0)[:min(y1 - y0 for y0, y1, _, _ in cells) - 1] for y0, y1, x0, x1 in cells)
coarse = np.arange(3, 16, .05); sx, _ = scores(px, coarse, .5); sy, _ = scores(py, coarse, .5)
s0 = coarse[int(np.argmax(sx + sy))]; fine = np.arange(s0 - .05, s0 + .05, .005)
fx, _ = scores(px, fine, .1); fy, _ = scores(py, fine, .1); size = fine[int(np.argmax(fx + fy))]
frames = []
for y0, y1, x0, x1 in cells:
    c, bg = rgb[y0:y1, x0:x1], is_bg[y0:y1, x0:x1]
    _, ox = scores(edge_profile(c, bg, 1), [size], .1); _, oy = scores(edge_profile(c, bg, 0), [size], .1)
    ox, oy = ox[0], oy[0]; gw, gh = int((c.shape[1] - ox) // size), int((c.shape[0] - oy) // size)
    col = np.zeros((gh, gw, 3)); op = np.zeros((gh, gw), bool)
    for j in range(gh):
        for i in range(gw):
            a, b = oy + j * size, ox + i * size
            ys = slice(int(a + size * .25), int(a + size * .75) + 1); xs = slice(int(b + size * .25), int(b + size * .75) + 1)
            m = bg[ys, xs]; p = c[ys, xs][~m]
            if (~m).sum() > m.sum() and len(p): op[j, i] = True; col[j, i] = np.median(p, 0)
    # Einzelpixel-Reste am Rand weg
    pad = np.pad(op, 1); nb = sum(np.roll(np.roll(pad, dy, 0), dx, 1) for dy in (-1, 0, 1) for dx in (-1, 0, 1))[1:-1, 1:-1] - op
    op &= nb > 0
    frames.append((col, op))
pts = np.concatenate([c[o] for c, o in frames]); rng = np.random.default_rng(1)
sub = pts[rng.choice(len(pts), min(len(pts), 40000), replace=False)]
C = sub[rng.choice(len(sub), 1)]
for _ in range(ncol - 1):
    d = ((sub[:, None] - C[None]) ** 2).sum(2).min(1); C = np.vstack([C, sub[rng.choice(len(sub), p=d / d.sum())]])
for _ in range(30):
    lab = ((sub[:, None] - C[None]) ** 2).sum(2).argmin(1)
    C = np.array([sub[lab == k].mean(0) if (lab == k).any() else C[k] for k in range(len(C))])
C = np.round(C).astype(np.uint8)
# ausrichten: rechte Kante und unterste Zeile
anch = []
for c, o in frames:
    ys, xs = np.nonzero(o)
    if mode == 'feet':
        top = ys.max() - (ys.max() - ys.min()) * .25; anch.append((int(np.median(xs[ys >= top])), ys.max()))
    elif mode == 'none':
        anch.append((0, 0))
    else:
        anch.append((xs.max(), ys.max()))
L = max(a[0] for a in anch); B = max(a[1] for a in anch)
placed = []
for (c, o), (ax, ay) in zip(frames, anch):
    placed.append((c, o, L - ax, B - ay))
minx = min(dx for *_, dx, _ in placed); miny = min(min(np.nonzero(o)[0]) + dy for _, o, _, dy in placed)
minx = min(min(np.nonzero(o)[1]) + dx for _, o, dx, _ in placed)
maxx = max(max(np.nonzero(o)[1]) + dx for _, o, dx, _ in placed); maxy = max(max(np.nonzero(o)[0]) + dy for _, o, _, dy in placed)
W = maxx - minx + 1; H = maxy - miny + 1
out_frames = []
for c, o, dx, dy in placed:
    img = np.zeros((H, W, 4), np.uint8)
    ys, xs = np.nonzero(o); lab = ((c[o][:, None] - C[None].astype(float)) ** 2).sum(2).argmin(1)
    img[ys + dy - miny, xs + dx - minx, :3] = C[lab]; img[ys + dy - miny, xs + dx - minx, 3] = 255
    out_frames.append(img)
sheet = np.concatenate(out_frames, 1); Image.fromarray(sheet).save(out + '.png')
g = []
for f in out_frames:
    im = Image.new('RGBA', (W, H), (40, 40, 48, 255)); im.alpha_composite(Image.fromarray(f)); g.append(im.convert('RGB').resize((W * 3, H * 3), Image.NEAREST))
g[0].save(out + '.gif', save_all=True, append_images=g[1:], duration=ms, loop=0)
print(f'raster {size:.3f} px, {len(out_frames)} Bilder je {W}x{H}, {len({tuple(x) for x in sheet.reshape(-1, 4) if x[3]})} Farben')
