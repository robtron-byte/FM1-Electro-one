/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Live-Aufnahme nach RK-008 in FM1-Electro (docs/adr/0058): Engine und UI wie ui_sim, die Gesten am Panel.
 * Prüft: REC sofort (startet den Groove), erste Aufnahme legt ganze Takte fest, Schleife taktgleich mit dem Transport
 * (auch wenn die Aufnahme mitten im Groove beginnt), Overdub, PLAY verwirft, REC übernimmt, zweimal REC = Einzählen,
 * GLO + ALGORITHM Länge, EDIT + REC leert, REC halten = neue Aufnahme, Speichern und Laden. */
#include "el_ui.h"
#include "el_store.h"
#include "el_live.h"
#include <stdio.h>
#include <string.h>

static uint16_t screen[GFX_W * GFX_H];
static uint8_t flash[640 * 1024];
static int leds[42];
static uint32_t clock_ms;
uint32_t fm1_millis(void) { return clock_ms; }
void fm1_led_set(unsigned key, int on) { if (key < 42) leds[key] = on; }
int fm1_screen_pending(void) { return 0; }
uint32_t fm1_flash_size(void) { return sizeof flash; }
int fm1_flash_read(uint32_t offset, void *data, size_t bytes)
{
    if (offset + bytes > sizeof flash) return FM1_FLASH_INVALID;
    memcpy(data, flash + offset, bytes);
    return 0;
}
int fm1_flash_erase(uint32_t offset)
{
    if (offset % FM1_FLASH_SECTOR_BYTES || offset >= sizeof flash) return FM1_FLASH_INVALID;
    memset(flash + offset, 0xff, FM1_FLASH_SECTOR_BYTES);
    return 0;
}
int fm1_flash_write(uint32_t offset, const void *data, size_t bytes)
{
    const uint8_t *p = data;
    if (offset + bytes > sizeof flash) return FM1_FLASH_INVALID;
    for (size_t i = 0; i < bytes; ++i) flash[offset + i] &= p[i];
    return 0;
}
int fm1_screen_submit(unsigned x, unsigned y, unsigned w, unsigned h, uint16_t *pixels, size_t count)
{
    if (x + w > GFX_W || y + h > GFX_H || count < (size_t)w * h) return -1;
    for (unsigned r = 0; r < h; ++r) memcpy(screen + (y + r) * GFX_W + x, pixels + r * w, w * 2u);
    return 0;
}

static el_engine_t engine;
static el_ui_t ui;
static struct fm1_controls panel;

static double energy;   /* Summe der Quadrate des Ausgangs */
static void run(unsigned ms)
{
    float audio[EL_BLOCK * 2];
    static float carry;
    for (unsigned i = 0; i < ms; ++i) {
        carry += FM1_SAMPLE_RATE / 1000.0f;
        while (carry >= EL_BLOCK) {
            el_render_float(&engine, audio, EL_BLOCK);
            for (unsigned k = 0; k < EL_BLOCK * 2; ++k) energy += (double)audio[k] * audio[k];
            carry -= EL_BLOCK;
        }
        ++clock_ms;
        if (clock_ms % 5u == 0) {
            el_ui_control(&ui, &panel, clock_ms);
            memset(panel.encoders, 0, sizeof panel.encoders);
        }
    }
}
static void press(unsigned b) { panel.buttons |= 1u << b; run(10); }
static void release(unsigned b) { panel.buttons &= ~(1u << b); run(10); }
static void tap(unsigned b) { press(b); release(b); }
static void key(unsigned k, int on) { if (on) panel.keys |= 1u << k; else panel.keys &= ~(1u << k); run(5); }
static void turn(unsigned e, int d) { panel.encoders[e] = (int16_t)d; run(10); }

/* der gespeicherte Stand (lv_store_t, syn_live.h): Kopf 8 Byte, je Part 8 Byte, dann die Ereignisse */
static uint8_t img[EL_LIVE_BYTES];
enum { PARTS = 3, EV = (4000 - 16 - 8 * PARTS) / (4 * PARTS) };
static unsigned ev_n(unsigned p) { el_live_image(img); return img[8 + p * 8 + 4] | img[8 + p * 8 + 5] << 8; }
static unsigned ev_at(unsigned p, unsigned i) { return img[8 + PARTS * 8 + (p * EV + i) * 4]; }
static unsigned ev_len(unsigned p, unsigned i) { return img[8 + PARTS * 8 + (p * EV + i) * 4 + 1]; }

static unsigned tbar(void) { return engine.transport.step ? (engine.transport.step - 1u) / 16u : 0u; }   /* Takt des Transports (ab 0) */
static unsigned ms_bar(void) { return (unsigned)(60000.0f / engine.transport.bpm * 4.0f + 0.5f); }

/* bis zum Anfang (plus ms) des nächsten Takts des Transports */
static void to_bar(unsigned plus)
{
    unsigned b = tbar();
    while (tbar() == b) run(1);
    run(plus);
}

int main(void)
{
    int fails = 0;
    memset(flash, 0xff, sizeof flash);
    el_init(&engine);
    el_ui_init(&ui, &engine);
    ui.save = el_store_save;
    ui.sound_get = el_sound_get;
    ui.sound_put = el_sound_put;
    run(100);
    ui.area = EL_AREA_STRINGS;
    ui.overview = 0;
    run(50);
    const unsigned S = EL_AREA_STRINGS - 1u;
    unsigned bar, bars, state;

    /* 1. Gestoppt: REC startet Groove und Aufnahme sofort; Taste auf Takt 1, eine weitere auf Takt 2 (Viertel 3);
     *    REC kurz vor Ende von Takt 2: 2 Takte, Noten auf 1/16 0 und 24, Länge wie gehalten. */
    tap(BTN_REC);
    run(30);
    el_live_status(S, &bar, &bars, &state);
    int t1 = engine.transport.running && state == EL_LIVE_FIRST && !engine.track[S].recording;
    key(12, 1); run(ms_bar() / 4 - 5); key(12, 0);                  /* ein Viertel gehalten */
    while (engine.transport.step < 16u + 8u + 1u) run(1);           /* Takt 2, drittes Viertel */
    key(14, 1); run(ms_bar() / 8); key(14, 0);
    while (engine.transport.step < 31u) run(1);
    tap(BTN_REC);                                                   /* übernimmt: 2 Takte */
    run(60);
    el_live_status(S, &bar, &bars, &state);
    unsigned n = ev_n(S);
    t1 = t1 && state == EL_LIVE_OFF && bars == 2 && n == 2 && ev_at(S, 0) == 0 && ev_at(S, 1) == 24 &&
         ev_len(S, 0) >= 3 && ev_len(S, 0) <= 5 && ev_len(S, 1) >= 1 && ev_len(S, 1) <= 3;
    printf("live: REC sofort, erste Aufnahme 2 Takte, Noten %u (bei %u, %u; Länge %u, %u) %s\n", n, ev_at(S, 0), n > 1 ? ev_at(S, 1) : 0,
           ev_len(S, 0), n > 1 ? ev_len(S, 1) : 0, t1 ? "ok" : "FAIL");
    fails += !t1;

    /* 2. Die Schleife läuft taktgleich: ihr Takt = Takt des Transports modulo Länge, über mehrere Takte. */
    int t2 = 1;
    for (int k = 0; k < 5; ++k) {
        to_bar(40);
        el_live_status(S, &bar, &bars, &state);
        t2 &= bar == tbar() % 2u + 1u;
    }
    /* ... und klingt: STRINGS stumm gegen laut über dieselben zwei Takte (Drums und die anderen Bereiche gleich) */
    double e_on, e_off;
    to_bar(0); while (tbar() % 2u) to_bar(0);
    energy = 0; run(2 * ms_bar() - 50); e_on = energy;
    el_post3(&engine, EL_CMD_TRACK_MUTE, (uint8_t)S, 1, 0, 0);
    to_bar(0); while (tbar() % 2u) to_bar(0);
    energy = 0; run(2 * ms_bar() - 50); e_off = energy;
    el_post3(&engine, EL_CMD_TRACK_MUTE, (uint8_t)S, 0, 0, 0);
    t2 = t2 && e_on - e_off > 10.0;   /* (die Drums sind viel lauter als zwei Streichertöne) */
    printf("live: Schleife taktgleich mit dem Transport, klingt (Energie %.3f gegen %.3f stumm) %s\n", e_on, e_off, t2 ? "ok" : "FAIL");
    fails += !t2;

    /* 3. Overdub: REC, Taste, PLAY verwirft; REC, Taste, REC übernimmt. */
    to_bar(20);
    tap(BTN_REC);
    run(40);
    el_live_status(S, &bar, &bars, &state);
    int t3 = state == EL_LIVE_OVER;
    key(16, 1); run(100); key(16, 0);
    tap(BTN_PLAY);
    run(40);
    el_live_status(S, &bar, &bars, &state);
    t3 = t3 && state == EL_LIVE_OFF && ev_n(S) == 2 && engine.transport.running;
    run(500);   /* (zweimal REC in 400 ms hieße Einzählen) */
    tap(BTN_REC);
    run(40);
    key(17, 1); run(100); key(17, 0);
    run(400);
    tap(BTN_REC);
    run(40);
    el_live_status(S, &bar, &bars, &state);
    t3 = t3 && state == EL_LIVE_OFF && ev_n(S) == 3;
    printf("live: Overdub, PLAY verwirft (Groove läuft weiter), REC übernimmt: %u Noten %s\n", ev_n(S), t3 ? "ok" : "FAIL");
    fails += !t3;

    /* 4. Länge: GLO + ALGORITHM 2 -> 3 Takte (wiederholt), zurück auf 2 (Anfang bleibt). */
    press(BTN_GLO); turn(1, 1); release(BTN_GLO);
    run(40);
    unsigned b3 = el_live_bars(S), n3 = ev_n(S);
    press(BTN_GLO); turn(1, -1); release(BTN_GLO);
    run(40);
    int t4 = b3 == 3 && n3 > 3 && el_live_bars(S) == 2 && ev_n(S) == 3;
    printf("live: GLO + ALGORITHM Länge 2 -> %u Takte (%u Noten) -> %u %s\n", b3, n3, el_live_bars(S), t4 ? "ok" : "FAIL");
    fails += !t4;

    /* 5. Speichern und Laden: der Stand kommt wieder. */
    tap(BTN_PLAY);   /* STOP */
    run(50);
    uint8_t before[EL_LIVE_BYTES];
    el_live_image(before);
    int saved = el_store_save(&engine) == 0;
    el_init(&engine);   /* (leert die Schleifen) */
    int empty = el_live_bars(S) == 0;
    int loaded = el_store_load(&engine) == 0;
    el_live_image(img);
    int t5 = saved && empty && loaded && !memcmp(before, img, sizeof img) && el_live_bars(S) == 2;
    printf("live: gespeichert und geladen (Satz mit den Schleifen) %s\n", t5 ? "ok" : "FAIL");
    fails += !t5;
    el_ui_init(&ui, &engine);
    ui.save = el_store_save;
    ui.area = EL_AREA_STRINGS;
    ui.overview = 0;
    run(50);

    /* 6. EDIT + REC leert die Schleife (das Pattern bleibt). */
    press(BTN_EDIT); tap(BTN_REC); release(BTN_EDIT);
    run(40);
    int t6 = el_live_bars(S) == 0 && ev_n(S) == 0;
    printf("live: EDIT + REC leert die Schleife %s\n", t6 ? "ok" : "FAIL");
    fails += !t6;

    /* 7. Zweimal REC (gestoppt): ein Takt Einzählen, dann die erste Aufnahme ab Takt 2 des Transports. */
    tap(BTN_REC);
    run(80);
    tap(BTN_REC);
    run(100);
    el_live_status(S, &bar, &bars, &state);
    int t7 = state == EL_LIVE_COUNT;
    while (engine.transport.step < 17u) run(1);
    run(30);
    el_live_status(S, &bar, &bars, &state);
    t7 = t7 && state == EL_LIVE_FIRST && bar == 1;
    key(12, 1); run(100); key(12, 0);
    to_bar(ms_bar() / 2);    /* (ein Takt und ein halber: gerundet 2) */
    tap(BTN_REC);
    run(40);
    el_live_status(S, &bar, &bars, &state);
    t7 = t7 && state == EL_LIVE_OFF && bars == 2 && ev_n(S) == 1 && ev_at(S, 0) == 0;
    /* ... und läuft taktgleich: Takt 1 der Schleife = Takt 2, 4, 6 ... des Transports (ab 1 gezählt) */
    for (int k = 0; k < 3; ++k) { to_bar(40); el_live_status(S, &bar, &bars, &state); t7 &= bar == (tbar() - 1u) % 2u + 1u; }
    printf("live: zweimal REC = Einzählen, erste Aufnahme ab dem nächsten Takt, taktgleich %s\n", t7 ? "ok" : "FAIL");
    fails += !t7;

    /* 8. REC eine Sekunde halten: Schleife leer, neue erste Aufnahme (N28). */
    press(BTN_REC);
    run(1100);
    release(BTN_REC);
    run(40);
    el_live_status(S, &bar, &bars, &state);
    int t8 = state == EL_LIVE_FIRST && el_live_bars(S) == 0;
    tap(BTN_PLAY);   /* verwirft */
    run(40);
    el_live_status(S, &bar, &bars, &state);
    t8 = t8 && state == EL_LIVE_OFF && el_live_bars(S) == 0;
    printf("live: REC halten = neue Aufnahme (Schleife leer), PLAY verwirft %s\n", t8 ? "ok" : "FAIL");
    fails += !t8;

    printf("live: %s\n", fails ? "FAIL" : "alles gut");
    return fails ? 1 : 0;
}
