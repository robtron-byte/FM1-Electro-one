/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Live-Aufnahme nach RK-008 in FM1-Electro (docs/adr/0058, FEATURES N31): je Synth-Bereich (RHYTHM, STRINGS, BASS)
 * eine Schleife aus dem gemeinsamen Modul bausteine/varianten/gemeinsam/shared/seq/syn_live.h, im Takt des Transports
 * (die erste Aufnahme beginnt in ihrem Takt, die Schleife läuft taktgleich mit den Drums weiter).
 * Audio-Seite: el_live_begin je Block, el_live_ticks nach jedem Stück, el_live_hear je gespielter Taste,
 * el_live_rewind beim START, el_live_stop beim STOP. Hauptprogramm: el_live_rec und die übrigen el_live_*-Aufrufe. */
#ifndef EL_LIVE_H
#define EL_LIVE_H
#include "el_config.h"
#include "synth_track.h"

/* docs/adr/0058: 1 = Live-Aufnahme nach RK-008 (Standard, Wunsch des Nutzers), 0 = wie bis 0.5.6 (N6/N16 in Steps) */
#ifndef EL_LIVE_LOOP
#define EL_LIVE_LOOP 1
#endif

enum { EL_LIVE_BYTES = 4000 };   /* gespeicherter Stand aller Schleifen (fm1/el_store.c, Satz 30/31) */
enum { EL_LIVE_OFF, EL_LIVE_COUNT, EL_LIVE_FIRST, EL_LIVE_OVER };   /* = LV_OFF.. */

/* Audio-Seite */
EL_DSP_CODE void el_live_begin(st_track_t *tracks, int running);
EL_DSP_CODE void el_live_ticks(uint32_t due);   /* Ticks (24 je Viertel) seit START, die bis jetzt fällig sind */
EL_DSP_CODE void el_live_rewind(void);
EL_DSP_CODE void el_live_stop(void);
EL_DSP_CODE void el_live_hear(unsigned track, int note, int vel);   /* vel 0 = losgelassen */

/* Hauptprogramm */
int el_live_rec(unsigned track, uint32_t ms);   /* REC: 1 Aufnahme beginnt, 2 Einzählen, 0 übernommen */
void el_live_drop(unsigned track);              /* PLAY während der Aufnahme: Durchgang verwerfen */
void el_live_new(unsigned track, uint32_t ms);  /* REC gehalten (N28): Schleife leeren, neu aufnehmen */
void el_live_clear(unsigned track);             /* EDIT + REC: Schleife leeren */
/* Länge in ganzen Takten (1..16); alt = 0: länger wiederholt den Inhalt, kürzer behält den Anfang;
 * alt = 1: länger bleibt leer, kürzer behält das Ende */
void el_live_set_bars(unsigned track, unsigned bars, int alt);
unsigned el_live_bars(unsigned track);
unsigned el_live_max_bars(void);
int el_live_busy(unsigned track);               /* Einzählen oder Aufnahme in diesem Bereich */
void el_live_status(unsigned track, unsigned *bar, unsigned *bars, unsigned *state);

/* Speichern (Hauptprogramm, bei gestopptem Transport) */
void el_live_image(void *out);                  /* EL_LIVE_BYTES */
void el_live_load(const void *in);              /* NULL: alle Schleifen leer */
#endif
