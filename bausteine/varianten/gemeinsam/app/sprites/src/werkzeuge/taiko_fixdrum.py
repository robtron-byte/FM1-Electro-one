"""Taiko-Schleife mit fester Trommel: Trommel = häufigste Farbe je Pixel über alle Bilder (Stockreste entfernt),
Trommler + Stöcke + Funken aus jedem Bild darüber; in den Treffbildern wackelt die Trommel 1 px.
Aufruf: python3 taiko_fixdrum.py taiko_loop.png mode.png out_prefix"""
import sys
import numpy as np
from PIL import Image
from scipy import ndimage
src, modef, out = sys.argv[1:4]
a = np.array(Image.open(src)); n = 16; w = a.shape[1] // n; H = a.shape[0]
F = [a[:, f*w:(f+1)*w].copy() for f in range(n)]
T = np.array(Image.open(modef)).copy()
BLACK = np.array([6, 6, 6, 255], np.uint8); SKIN = np.array([237, 198, 151, 255], np.uint8)
DSKIN = np.array([250, 239, 219, 255], np.uint8); YEL = np.array([249, 218, 11], np.uint8)
# Trommelmaske
mask = np.zeros((H, w), bool)
mask[42:93, 76:] = True; mask[93:, 73:] = True
mask &= T[..., 3] > 0
# Stockrest auf dem Fell (Zeilen 66-76) durch Fell ersetzen
for y in range(66, 77):
    row = T[y]
    dcol = next(x for x in range(80, 100) if (row[x, :3] == DSKIN[:3]).all())
    T[y, 75:77] = BLACK
    for x in range(77, dcol):
        T[y, x] = SKIN
mask[66:77, 75:77] = True
drum = np.zeros_like(T); drum[mask] = T[mask]
hits = {4: 1, 12: 1}                       # Bild 5 und 13: Trommel 1 px nach rechts
frames = []
for f, fr in enumerate(F):
    dx = hits.get(f, 0)
    d = np.zeros_like(drum); d[:, dx:] = drum[:, :w - dx] if dx else drum
    dm = d[..., 3] > 0
    op = fr[..., 3] > 0
    outside = op & ~mask                                     # Trommler ausserhalb der Trommelfläche
    diff = op & mask & (np.abs(fr.astype(int) - T.astype(int)).sum(2) > 0)
    lab, k = ndimage.label(diff, structure=np.ones((3, 3)))
    keep = np.zeros_like(diff)
    grown = ndimage.binary_dilation(outside, structure=np.ones((3, 3)))
    for i in range(1, k + 1):
        c = lab == i
        spark = (fr[c][:, :3] == YEL).all(1).any()
        if (c & grown).any() and c.sum() >= 3 or (spark and f in (4, 5, 12, 13)):
            keep |= c
    # gehaltene Teile weiterwachsen lassen (Stock über das Fell)
    for _ in range(6):
        g = ndimage.binary_dilation(keep, structure=np.ones((3, 3))) & diff
        if (g == keep).all(): break
        keep = g
    o = d.copy()
    lay = outside | keep
    o[lay] = fr[lay]
    frames.append(o)
sheet = np.concatenate(frames, 1); Image.fromarray(sheet).save(out + '.png')
g = []
for f in frames:
    im = Image.new('RGBA', (w, H), (40, 40, 48, 255)); im.alpha_composite(Image.fromarray(f)); g.append(im.convert('RGB').resize((w*3, H*3), Image.NEAREST))
g[0].save(out + '.gif', save_all=True, append_images=g[1:], duration=110, loop=0)
print('Farben', len({tuple(x) for x in sheet.reshape(-1, 4) if x[3]}))
