/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Live-Aufnahme nach RK-008 (docs/adr/0058): FM1-Electros Anschluss an syn_live.h (docs/adr/0053). */
#include "el_live.h"
#include <string.h>
#pragma GCC diagnostic ignored "-Wunused-function"   /* (syn_live.h bringt Teile mit, die FM1-Electro nicht braucht) */

static st_track_t *lv_tracks;           /* die Bereiche RHYTHM, STRINGS, BASS (el_live_begin) */
static uint32_t lv_ticks;               /* Ticks seit START, die das Modul bekommen hat */
static uint32_t lv_cur;                 /* der Tick, den das Modul gerade rechnet */
static uint32_t lv_b0;                  /* erster Takt der ersten Aufnahme (Tick, ganze Takte) */

static EL_DSP_CODE void lv_note(unsigned p, unsigned note, unsigned vel)
{
    if (lv_tracks && p < 3u && (!vel || !lv_tracks[p].muted)) st_play_key(&lv_tracks[p], (int)note, vel / 127.0f);
}

#define LV_PARTS 3
#define LV_NOTE_ON(p, n, v) lv_note((p), (n), (v) ? (v) : 1u)
#define LV_NOTE_OFF(p, n) lv_note((p), (n), 0u)
#define LV_DSP EL_DSP_CODE
/* Einzählen bis zum nächsten Taktstrich, mindestens ein Viertel; von STOP aus (Tick 0) genau ein Takt */
#define LV_COUNT_TICKS() lv_count_ticks()
/* nach der ersten Aufnahme: die Stelle im Takt des Transports, gezählt ab dem Takt, in dem sie begann */
#define LV_COMMIT_POS(p, n) ((lv_cur - lv_b0) % (n))
static uint32_t lv_count_ticks(void);
#include "../bausteine/varianten/gemeinsam/shared/seq/syn_live.h"
_Static_assert(sizeof(lv_store_t) <= EL_LIVE_BYTES, "die Schleifen passen in ihren Platz im Satz");
_Static_assert(LV_OFF == EL_LIVE_OFF && LV_COUNT == EL_LIVE_COUNT && LV_FIRST == EL_LIVE_FIRST && LV_OVER == EL_LIVE_OVER,
               "dieselben Zustände");

static uint32_t lv_count_ticks(void)
{
    uint32_t b = lv_cur - lv_cur % LV_TPB + LV_TPB;
    if (b - lv_cur < LV_TPB / 4u) b += LV_TPB;
    return b - lv_cur + 1u;             /* (gezählt ab dem Tick, der den Befehl liest) */
}

/* ---- Audio-Seite ---------------------------------------------------------------------------------------------- */

EL_DSP_CODE void el_live_begin(st_track_t *tracks, int running)
{
    lv_tracks = tracks;
    if (!lv_ready) return;
    if (!running) { lv_cur = lv_ticks; lv_block(0); }   /* (läuft der Takt, liest der nächste Tick die Befehle) */
}

EL_DSP_CODE void el_live_ticks(uint32_t due)
{
    if (!lv_ready) return;
    if (due < lv_ticks) lv_ticks = due;   /* (Transport zurückgesprungen) */
    while (lv_ticks < due) {
        unsigned before = lv_state;
        lv_cur = lv_ticks;
        lv_block(1);
        if (before != LV_FIRST && lv_state == LV_FIRST) {   /* die erste Aufnahme beginnt: in ihrem Takt */
            lv_b0 = lv_cur - lv_cur % LV_TPB;
            lv.elapsed = lv_cur - lv_b0;
        }
        lv_ticks++;
    }
}

EL_DSP_CODE void el_live_rewind(void) { lv_ticks = 0; if (lv_ready) lv_rewind(); }
EL_DSP_CODE void el_live_stop(void) { lv_stop_all(); }
EL_DSP_CODE void el_live_hear(unsigned track, int note, int vel)
{
    if (note >= 0) lv_hear(track, (unsigned)note, (unsigned)(vel > 0 ? vel : 0), vel > 0);
}

/* ---- Hauptprogramm -------------------------------------------------------------------------------------------- */

int el_live_rec(unsigned track, uint32_t ms) { return track < LV_PARTS ? lv_ui_rec(track, ms) : 0; }
void el_live_drop(unsigned track) { if (track < LV_PARTS) lv_ui_stop(track); }
void el_live_clear(unsigned track) { if (track < LV_PARTS) lv_ui_set(track, LV_SET_BARS, 0); }
void el_live_new(unsigned track, uint32_t ms)
{
    if (track >= LV_PARTS) return;
    lv_ui_set(track, LV_SET_BARS, 0);   /* (verwirft auch eine laufende Aufnahme dieses Bereichs) */
    lv.rec_ms = ms;
    lv_put(LVC_REC, track, 0, 0);
}
void el_live_set_bars(unsigned track, unsigned bars, int alt)
{
    if (track >= LV_PARTS) return;
    lv_ui_set(track, LV_SET_GROW, alt ? LV_GROW_EMPTY : LV_GROW_REPEAT);
    lv_ui_set(track, LV_SET_CUT, alt ? LV_CUT_END : LV_CUT_START);
    lv_ui_set(track, LV_SET_BARS, bars > LV_BARS ? LV_BARS : bars);
}
unsigned el_live_bars(unsigned track) { return track < LV_PARTS ? lv_store.p[track].bars : 0u; }
unsigned el_live_max_bars(void) { return LV_BARS; }
int el_live_busy(unsigned track) { return lv_state != LV_OFF && lv_part == track; }
void el_live_status(unsigned track, unsigned *bar, unsigned *bars, unsigned *state)
{
    if (track >= LV_PARTS) { *bar = *bars = *state = 0; return; }
    lv_status(track, bar, bars, state);
    if (*state == LV_FIRST) *bar = (unsigned)(lv.shown_pos[track] / LV_TPB) + 1u;   /* (ab dem Takt, in dem sie begann) */
}

void el_live_image(void *out)
{
    memset(out, 0, EL_LIVE_BYTES);
    memcpy(out, &lv_store, sizeof lv_store);
}
void el_live_load(const void *in)
{
    lv_ready = 0;
    __sync_synchronize();
    if (in) memcpy(&lv_store, in, sizeof lv_store);
    lv_load_done(in ? 0 : 1);
    lv_ticks = 0;
}
