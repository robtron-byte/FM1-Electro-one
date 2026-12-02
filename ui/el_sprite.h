/* SPDX-License-Identifier: GPL-3.0-only */
/* Pixel-Animationen in FM1-Electro (docs/adr/0062): dasselbe Format wie gm_sprite.h des Gerüsts (16 Farben, Index 0
 * transparent, 4 Bit je Pixel, zwei Pixel je Byte, oberes Halbbyte zuerst), gezeichnet in den Streifen von gfx.h.
 * Nur der Bedien-Kern, nie im Audio. Eingebunden von el_ui.c, wenn EL_ANIM 1 ist. */
#ifndef EL_SPRITE_H
#define EL_SPRITE_H
#include <stdint.h>
#include "gfx.h"

typedef struct { uint8_t w, h, n; const uint16_t *pal; const uint8_t *px; } gm_spr_t;

/* Bild f von s mit der linken oberen Ecke bei (x, y); nur die Zeilen im Streifen b */
static void el_spr_draw(gfx_band_t *b, const gm_spr_t *s, unsigned f, int x, int y)
{
    if (!gfx_touches(b, y, s->h)) return;
    const uint8_t *p = s->px + (uint32_t)(f % s->n) * (((uint32_t)s->w * s->h + 1u) / 2u);
    int r0 = b->top - y, r1 = b->top + GFX_BAND - y;
    if (r0 < 0) r0 = 0;
    if (r1 > (int)s->h) r1 = (int)s->h;
    for (int r = r0; r < r1; ++r) {
        uint16_t *row = b->px + (y + r - b->top) * GFX_W;
        for (int c = 0; c < (int)s->w; ++c) {
            int sx = x + c;
            if (sx < 0 || sx >= GFX_W) continue;
            uint32_t i = (uint32_t)(r * (int)s->w + c), v = (p[i >> 1] >> ((i & 1u) ? 0 : 4)) & 15u;
            if (v) row[sx] = s->pal[v];
        }
    }
}

/* FM1-ELECTROs Figur: der Ramen-Koch (gemeinsam/app/sprites/src/ramen_loop.png, 16 Bilder, zwei Viertel je Durchlauf,
 * Schlagbilder 4 und 12), erzeugt mit gemeinsam/tools/spr2c.py */
#include "spr_ramen.h"       /* 23 x 25, der freie Streifen der BEAT-Seite (spr2c.py … 23x25) */
#include "spr_ramen_big.h"   /* 108 x 119, der Start */
#endif
