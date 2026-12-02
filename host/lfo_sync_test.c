/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * LFO SYNC auf dem Takt (docs/adr/0064): Mit EL_LFO_LOCK folgt die Phase eines synchronisierten LFOs bei laufendem
 * Transport der Songposition. Geprüft für POLY-8P bzw. MKS-50 (je nach Build) und JUPI-6: Der LFO läuft vor dem Start
 * eine krumme Zeit frei; nach dem Start steht seine Phase an jedem Viertel bei 0 (Teilung 1 Viertel) bzw. an jedem
 * zweiten Viertel (Teilung 2 Viertel), auch nach einem Tempowechsel. Ohne EL_LFO_LOCK wird nur gemeldet.
 * S&H (0.6.2): Mit SYNC springt der gehaltene Wert genau einmal je Notenwert, am Zyklusbeginn (kein Doppelsprung an der
 * Grenze, wenn die Engine knapp vor der Songposition umbricht). */
#include "electro.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifndef EL_LFO_LOCK
#define EL_LFO_LOCK 0
#endif

static el_engine_t engine;

static float *phase_of(syn_part_t *p) { return p->engine == SYN_JP6 ? &p->u.jp6.lfo_phase : &p->u.mks.lfo_phase; }
static float *held_of(syn_part_t *p) { return p->engine == SYN_JP6 ? &p->u.jp6.lfo_held : &p->u.mks.lfo_held; }
static void set_sh(syn_part_t *p)
{
    if (p->engine == SYN_JP6) p->u.jp6.v[JP_LFO_WAVE] = 5;   /* TRI SINE SAW-UP SAW-DN SQUARE S&H RANDOM */
#if EL_SYNTH_JX
    else p->u.mks.v[JX_LFO_SHAPE] = 6;                       /* 0 JX, 1 TRI ... 6 S&H, 7 RANDOM */
#else
    else p->u.mks.v[MP_LFO_WAVE] = 5;
#endif
}
/* The song position in LFO cycles (as lfo_lock reads it, without the modulo) */
static double cycles_now(double quarters_per_cycle)
{
    const el_transport_t *t = &engine.transport;
    double len = t->last_length, part = len > 1.0 ? t->since_step / len : 0.0;
    if (part > 1.0) part = 1.0;
    return ((double)(t->step ? t->step - 1u : 0u) + part) * 0.25 / quarters_per_cycle;
}
static void set_sync(syn_part_t *p, unsigned div)
{
    uint8_t *v = p->engine == SYN_JP6 ? p->u.jp6.v : p->u.mks.v;
    int jp = p->engine == SYN_JP6;
    v[jp ? JP_LFO_SYNC : SYN_A_LFO_SYNC] = 1;
    v[jp ? JP_LFO_DIV : SYN_A_LFO_DIV] = (uint8_t)div;
}
static void render(unsigned blocks)
{
    float audio[EL_BLOCK * 2];
    for (unsigned i = 0; i < blocks; ++i) el_render_float(&engine, audio, EL_BLOCK);
}

/* Largest distance of the phase from a cycle start, read at every step that starts a cycle (16ths per cycle). */
static float worst_at_cycles(syn_part_t *p, unsigned steps_per_cycle, unsigned cycles)
{
    float worst = 0.0f;
    uint32_t seen = engine.transport.step;
    unsigned n = 0;
    for (unsigned guard = 0; n < cycles && guard < 200000u; ++guard) {
        render(1);
        uint32_t s = engine.transport.step;
        if (s != seen) {
            seen = s;
            if ((s - 1u) % steps_per_cycle == 0u && engine.transport.since_step < EL_BLOCK) {
                float ph = *phase_of(p), d = ph < 0.5f ? ph : 1.0f - ph;
                /* (the block may have started a little after the step: allow what the LFO moves in one block) */
                if (d > worst) worst = d;
                ++n;
            }
        }
    }
    return worst;
}

int main(void)
{
    int fail = 0;
    el_init(&engine);
    {   /* JUPI-6 in BASS (the first JUPI-6 sound) */
        int id = -1;
        for (unsigned i = 0; i < syn_sound_count() && id < 0; ++i)
            if (syn_sound_engine(i) == SYN_JP6) id = (int)i;
        if (id >= 0) syn_load(&engine.track[2].part, SYN_JP6, syn_sound_values((unsigned)id));
    }
    for (unsigned t = 0; t < EL_TRACKS; ++t) {
        syn_part_t *p = &engine.track[t].part;
        for (unsigned k = 0; k < 2; ++k) {
            static const uint8_t divs[2] = {8, 10};    /* 1 quarter, 2 quarters */
            static const unsigned steps[2] = {4, 8};
            set_sync(p, divs[k]);
            el_post(&engine, EL_CMD_STOP, 0, 0);
            render(3);
            render(37u + 11u * t + 5u * k);            /* free run, a crooked time */
            el_post(&engine, EL_CMD_START, 0, 0);
            render(2);
            float w = worst_at_cycles(p, steps[k], 8);
            engine.transport.bpm = 97.0f;              /* a tempo change while running */
            float w2 = worst_at_cycles(p, steps[k], 8);
            engine.transport.bpm = 120.0f;
            /* one block of 64 frames at 120 BPM moves a 1-quarter LFO by 64 / 22050 = 0.003 */
            float lim = 0.01f;
            int bad = EL_LFO_LOCK && (w > lim || w2 > lim);
            printf("track %u %s div %u: largest distance from the cycle start %.4f, after a tempo change %.4f%s\n", t,
                   p->engine == SYN_JP6 ? "JUPI-6" : "A", divs[k], (double)w, (double)w2, EL_LFO_LOCK ? (bad ? "  FAIL" : "  ok") : "  (report)");
            fail |= bad;
        }
    }
    /* S&H with SYNC: one new value per cycle, at the cycle start */
    for (unsigned t = 0; t < EL_TRACKS; ++t) {
        syn_part_t *p = &engine.track[t].part;
        for (unsigned k = 0; k < 2; ++k) {
            static const uint8_t divs[2] = {8, 10};
            static const double qpc[2] = {1.0, 2.0};
            set_sync(p, divs[k]);
            set_sh(p);
            el_post(&engine, EL_CMD_STOP, 0, 0);
            render(3);
            render(29u + 7u * t + 3u * k);
            el_post(&engine, EL_CMD_START, 0, 0);
            render(2);
            for (unsigned guard = 0; guard < 100000u; ++guard) {   /* to the middle of a cycle */
                double c = cycles_now(qpc[k]), f = c - (double)(long)c;
                if (f > 0.4 && f < 0.6) break;
                render(1);
            }
            const unsigned want = 12;
            double base = (double)(long)cycles_now(qpc[k]), worst = 0.0;
            float held = *held_of(p);
            unsigned changes = 0;
            for (unsigned guard = 0; guard < 400000u && cycles_now(qpc[k]) < base + want + 0.5; ++guard) {
                if (guard == 3000u) engine.transport.bpm = 97.0f;   /* a tempo change while running */
                render(1);
                if (*held_of(p) != held) {
                    held = *held_of(p);
                    ++changes;
                    double c = cycles_now(qpc[k]), f = c - (double)(long)c, d = f < 0.5 ? f : 1.0 - f;
                    if (d > worst) worst = d;
                }
            }
            engine.transport.bpm = 120.0f;
            int bad = EL_LFO_LOCK && (changes != want || worst > 0.01);
            printf("track %u %s S&H div %u: %u new values in %u cycles, largest distance from the cycle start %.4f%s\n", t,
                   p->engine == SYN_JP6 ? "JUPI-6" : "A", divs[k], changes, want, worst,
                   EL_LFO_LOCK ? (bad ? "  FAIL" : "  ok") : "  (report)");
            fail |= bad;
        }
    }
    printf(fail ? "lfo_sync_test: FAIL\n" : "lfo_sync_test: ok\n");
    return fail;
}
