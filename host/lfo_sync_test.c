/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * LFO SYNC auf dem Takt (docs/adr/0064): Mit EL_LFO_LOCK folgt die Phase eines synchronisierten LFOs bei laufendem
 * Transport der Songposition. Geprüft für POLY-8P bzw. MKS-50 (je nach Build) und JUPI-6: Der LFO läuft vor dem Start
 * eine krumme Zeit frei; nach dem Start steht seine Phase an jedem Viertel bei 0 (Teilung 1 Viertel) bzw. an jedem
 * zweiten Viertel (Teilung 2 Viertel), auch nach einem Tempowechsel. Ohne EL_LFO_LOCK wird nur gemeldet. */
#include "electro.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifndef EL_LFO_LOCK
#define EL_LFO_LOCK 0
#endif

static el_engine_t engine;

static float *phase_of(syn_part_t *p) { return p->engine == SYN_JP6 ? &p->u.jp6.lfo_phase : &p->u.mks.lfo_phase; }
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
    printf(fail ? "lfo_sync_test: FAIL\n" : "lfo_sync_test: ok\n");
    return fail;
}
