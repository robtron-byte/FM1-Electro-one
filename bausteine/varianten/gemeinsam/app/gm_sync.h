/* SPDX-License-Identifier: GPL-3.0-only */
/* LFO SYNC im Gerüst (ADR 0063, S21): Notenwerte für die Anzeige und die Phase am Takt.
 * - SH-101 und MKS Ultra kennen 32 Stufen (Tabellen der Vorlagen, Zyklus = 64 Viertel … 1/16T); sie haben dieselben
 *   Längen, daher eine Namensliste. Stufe i = (int)(RATE/max · 31 + 0,5), wie in den Kernen.
 * - JX-8P/JP-6 haben 14 Notenwerte (NOTE, JP_LFO_DIV), Länge in Vierteln wie divisions[] in engine/jp6.c.
 * gm_lock01 rechnet die Phase 0…1 aus der Position q (Viertel seit dem Start) und der Länge eines Zyklus in Vierteln;
 * liegt das Ziel kurz hinter dem Wrap, kommt 1 dazu: der Kern wickelt dann selbst (Sample & Hold sieht den Wrap). */
#ifndef GM_SYNC_H
#define GM_SYNC_H
static const char *const gm_sync32_names[32] = {
    "16 BAR", "15 BAR", "14 BAR", "13 BAR", "12 BAR", "11 BAR", "10 BAR", "9 BAR", "8 BAR", "7 BAR", "6 BAR", "5 BAR",
    "4 BAR", "3 BAR", "2 BAR", "1/1.", "2/1T", "1 BAR", "1/2.", "1/1T", "1/2", "1/4.", "1/2T", "1/4", "1/8.", "1/4T",
    "1/8", "1/16.", "1/8T", "1/16", "1/32.", "1/16T"};
/* Viertel je Zyklus der 32 Stufen (= 1 / (60 · sync[i]) der SH-101-Tabelle) */
static const float gm_sync32_q[32] = {64, 60, 56, 52, 48, 44, 40, 36, 32, 28, 24, 20, 16, 12, 8, 6, 16.0f / 3, 4, 3,
                                      8.0f / 3, 2, 1.5f, 4.0f / 3, 1, 0.75f, 2.0f / 3, 0.5f, 0.375f, 1.0f / 3, 0.25f, 0.1875f, 1.0f / 6};
static const char *const gm_div14_names[14] = {"1/32", "1/16T", "1/16", "1/16.", "1/8T", "1/8", "1/8.", "1/4T", "1/4",
                                               "1/4.", "1/2", "1 BAR", "2 BAR", "4 BAR"};
static const float gm_div14_q[14] = {0.125f, 1.0f / 6, 0.25f, 0.375f, 1.0f / 3, 0.5f, 0.75f, 2.0f / 3, 1, 1.5f, 2, 4, 8, 16};
static inline unsigned gm_sync32_idx(unsigned v, unsigned max)
{
    unsigned i = max ? (v * 31u * 2u + max) / (max * 2u) : 0u;   /* (int)(v/max · 31 + 0,5), ganzzahlig */
    return i > 31u ? 31u : i;
}
static inline float gm_lock01(float cur, float q, float len_q)   /* len_q > 0 (Tabellen) */
{
    float c = q * (1.0f / len_q);
    float t = c - (float)(int)c;
    float c0 = cur;
    if (cur >= 1.0f) cur -= 1.0f;
    if (t + 0.5f < cur) return t + 1.0f;       /* Kern hinterher: über den Wrap */
    if (t > cur + 0.75f) return c0;             /* Kern knapp voraus und schon gewickelt: nicht zurück über den Wrap,
                                                 * sonst sieht Sample & Hold zwei Wraps (ADR 0066); holt beim nächsten Wrap auf */
    return t;
}
#endif
