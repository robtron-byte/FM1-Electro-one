"""Boxer-Schleife mit Sackpendel aus der pinata-Simulation (sack_sim.ts).
Aufruf: python3 boxer_sack.py boxer_loop.png sack.json out_prefix"""
import json, sys
import numpy as np
from PIL import Image
src, simf, out = sys.argv[1:4]
im = np.array(Image.open(src).convert('RGBA')); W = 104; H = im.shape[0]
F = [im[:, f*W:(f+1)*W].copy() for f in range(8)]
X0 = 74                                    # Sack beginnt bei x 74 (README)
sack = np.zeros_like(F[4]); sack[:, X0:] = F[4][:, X0:]     # Bild 5: Sack ohne Handschuh, Auslenkung 0

def shear(spr, offs):
    o = np.zeros_like(spr)
    for y in range(H):
        d = int(offs[y])
        if d >= 0: o[y, d:] = spr[y, :W-d]
        else: o[y, :W+d] = spr[y, -d:]
    return o

def connected(m):
    """Pixel, die ueber 4er-Nachbarn mit dem Boxer links von X0 verbunden sind."""
    from collections import deque
    seen = np.zeros_like(m); q = deque()
    for y, x in zip(*np.nonzero(m[:, :X0])): seen[y, x] = True; q.append((y, x))
    while q:
        y, x = q.popleft()
        for dy, dx in ((1,0),(-1,0),(0,1),(0,-1)):
            ny, nx = y+dy, x+dx
            if 0 <= ny < H and 0 <= nx < W and m[ny, nx] and not seen[ny, nx]: seen[ny, nx] = True; q.append((ny, nx))
    return seen

def fit_old(fr):
    """Alte, von Hand gescherte Sackfassung im Bild finden (Auslenkung unten 0..3)."""
    best = None
    for b in range(0, 5):
        offs = np.round(np.clip((np.arange(H) - 8) / 64, 0, 1) * b)
        s = shear(sack, offs)
        m = s[..., 3] > 0
        diff = (np.abs(s.astype(int) - fr.astype(int)).sum(2) > 0) & m
        if best is None or diff.sum() < best[0]: best = (diff.sum(), s)
    return best[1]

sim = json.load(open(simf))['frames']
ref = np.array(sim[0])[:, 0]               # Treffbild 1 = Ruhelage (Handschuh beruehrt den Sack)
knots_y = [8, 12, 16, 20, 46, 72]          # Sprite-Zeilen der Simulationspunkte
frames = []
for f in range(8):
    fr = F[f]
    old = fit_old(fr)
    om = old[..., 3] > 0
    same = om & (np.abs(old.astype(int) - fr.astype(int)).sum(2) == 0)
    boxer = fr.copy(); boxer[same] = 0      # Boxer = alles ausser dem alten Sack
    boxer[:, X0:][om[:, X0:] & ~connected(boxer[..., 3] > 0)[:, X0:]] = 0   # Sackreste weg
    keep = np.zeros((H, W), bool); keep[:, :X0] = True; keep[44:67, X0:80] = True   # Handschuh-Fenster
    boxer[~keep] = 0
    from scipy import ndimage
    lab, n = ndimage.label(boxer[..., 3] > 0, structure=np.ones((3, 3)))
    sizes = ndimage.sum(np.ones_like(lab), lab, range(1, n + 1))
    boxer[sizes[lab - 1] * (lab > 0) < 50] = 0                  # nur grosse Teile (Figur), Reste weg
    xs = np.array(sim[f])[:, 0] - ref
    offs = np.round(np.interp(np.arange(H), knots_y, xs))
    new = shear(sack, offs)
    o = new.copy()
    bm = boxer[..., 3] > 0
    o[bm] = boxer[bm]                       # Boxer (Handschuh) vor dem Sack
    frames.append(o)
sheet = np.concatenate(frames, axis=1)
Image.fromarray(sheet).save(out + '.png')
cols = len({tuple(c) for c in sheet.reshape(-1, 4) if c[3]})
print('Farben', cols, 'Auslenkung unten', [int(np.round(np.array(sim[f])[-1, 0] - ref[-1])) for f in range(8)])
