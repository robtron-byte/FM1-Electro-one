"""KI-Bild (grüner Hintergrund) -> echtes Pixel-Sprite: Raster finden (dotomata-Verfahren), je Zelle eine Farbe,
<= N Farben (k-means), transparent, zugeschnitten.  Aufruf: python3 pixelize.py in.png out.png [farben] [rastergroesse]"""
import sys
import numpy as np
from PIL import Image
inp, outp = sys.argv[1:3]; ncol = int(sys.argv[3]) if len(sys.argv) > 3 else 15
rgb = np.array(Image.open(inp).convert('RGB')).astype(np.int16)
g = rgb[..., 1] - np.maximum(rgb[..., 0], rgb[..., 2])
is_bg = g > 45

def edge_profile(axis):
    c = rgb
    if axis == 1: d = np.abs(c[:, 1:] - c[:, :-1]).sum(2); a, b = is_bg[:, 1:], is_bg[:, :-1]
    else: d = np.abs(c[1:] - c[:-1]).sum(2); a, b = is_bg[1:], is_bg[:-1]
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

if len(sys.argv) > 4:
    size = float(sys.argv[4]); ox = oy = 0.0
    px, py = edge_profile(1), edge_profile(0)
    _, o1 = scores(px, [size], .05); _, o2 = scores(py, [size], .05); ox, oy = o1[0], o2[0]
else:
    px, py = edge_profile(1), edge_profile(0)
    coarse = np.arange(6, 16, .05); sx, _ = scores(px, coarse, .25); sy, _ = scores(py, coarse, .25)
    s0 = coarse[int(np.argmax(sx + sy))]; fine = np.arange(s0 - .05, s0 + .05, .005)
    fx, ox_ = scores(px, fine, .05); fy, oy_ = scores(py, fine, .05); i = int(np.argmax(fx + fy))
    size, ox, oy = fine[i], ox_[i], oy_[i]
H, W = is_bg.shape
gw, gh = int((W - ox) // size), int((H - oy) // size)
cells = np.zeros((gh, gw, 3)); opaque = np.zeros((gh, gw), bool)
for j in range(gh):
    for i in range(gw):
        x0, y0 = ox + i * size, oy + j * size
        xs = slice(int(x0 + size * .25), int(x0 + size * .75) + 1); ys = slice(int(y0 + size * .25), int(y0 + size * .75) + 1)
        bg = is_bg[ys, xs]; px_ = rgb[ys, xs][~bg]
        if (~bg).sum() > bg.sum() and len(px_):
            opaque[j, i] = True; cells[j, i] = np.median(px_, axis=0)
pts = cells[opaque]
rng = np.random.default_rng(1); C = pts[rng.choice(len(pts), 1)]
for _ in range(ncol - 1):
    d = ((pts[:, None] - C[None]) ** 2).sum(2).min(1); C = np.vstack([C, pts[rng.choice(len(pts), p=d / d.sum())]])
for _ in range(40):
    lab = ((pts[:, None] - C[None]) ** 2).sum(2).argmin(1)
    C = np.array([pts[lab == k].mean(0) if (lab == k).any() else C[k] for k in range(len(C))])
lab = ((pts[:, None] - C[None]) ** 2).sum(2).argmin(1)
out = np.zeros((gh, gw, 4), np.uint8); out[opaque, :3] = np.round(C[lab]).astype(np.uint8); out[opaque, 3] = 255
ys, xs = np.nonzero(opaque); out = out[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
Image.fromarray(out).save(outp)
print(f'raster {size:.3f} px, offset {ox:.2f},{oy:.2f} -> {out.shape[1]}x{out.shape[0]}, {len({tuple(c) for c in out.reshape(-1,4) if c[3]})} Farben')
