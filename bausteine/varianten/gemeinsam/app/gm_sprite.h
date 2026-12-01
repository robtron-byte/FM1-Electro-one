/* SPDX-License-Identifier: GPL-3.0-only */
/* Pixel-Animationen (ADR 0062), Teil der Einheit gm_app.c (eingebunden von gm_ui.c): Bilder mit 16 Farben (Index 0
 * transparent, 4 Bit je Pixel) aus dem Flash, gezeichnet in die Streifen der Plattform wie alles andere (kein eigener
 * Puffer, nur der Bedien-Kern, nie im Audio). Die Bilder erzeugt tools/spr2c.py aus PNG-Sheets (app/sprites/src/).
 * Schalter GM_ANIM (Standard 0 = wie bisher, bitgleich); eine Variante setzt ihn in ihrem build.py. */
#ifndef GM_ANIM
#define GM_ANIM 0
#endif
typedef struct { uint8_t w, h, n; const uint16_t *pal; const uint8_t *px; } gm_spr_t;

/* Bild f von s mit der linken oberen Ecke bei (x, y); nur die Zeilen im aktuellen Streifen */
static __attribute__((unused)) void SPR(const gm_spr_t *s, unsigned f, int32_t x, int32_t y)
{
    int32_t top = y + cv_oy;
    if (top + (int32_t)s->h <= 0 || top >= (int32_t)cv_h) return;
    const uint8_t *p = s->px + (uint32_t)(f % s->n) * (((uint32_t)s->w * s->h + 1u) / 2u);
    int32_t r0 = top < 0 ? -top : 0, r1 = (int32_t)cv_h - top;
    if (r1 > (int32_t)s->h) r1 = (int32_t)s->h;
    for (int32_t r = r0; r < r1; r++)
        for (int32_t c = 0; c < (int32_t)s->w; c++) {
            uint32_t i = (uint32_t)(r * (int32_t)s->w + c), v = (p[i >> 1] >> ((i & 1u) ? 0 : 4)) & 15u;
            if (v) cv_pset(x + c + g_ox, y + r, s->pal[v]);
        }
}
