/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1-Electro on its own platform (platform/, docs/adr/0021): what the platform
 * side (el_app.c, one unit with platform.c) calls of FM1-Electro (el_glue.c,
 * built apart: the platform's names BTN_* / ENC_* are FM1-Electro's too). */
#ifndef EL_GLUE_H
#define EL_GLUE_H
#include <stddef.h>
#include <stdint.h>
#include "fm1.h"

/* Main loop: engine, store and UI once, before the first render. */
void el_glue_start(void);
/* Main loop: one pass of the UI (keys, knobs, LEDs, screen). */
void el_glue_control(const struct fm1_controls *controls, uint32_t now_ms);
/* Main loop: the battery (gemeinsam/app/gm_batt.h, ADR 0065): valid, percent, bars 0..3, charging, empty, raw ADC value. */
void el_glue_battery(int valid, unsigned pct, unsigned level, int charging, int low, unsigned raw);
/* Audio interrupt: adds frames stereo frames (L R ..., Q15, out already zero). */
void el_glue_render(int32_t *out, unsigned frames);
/* Main loop, before a firmware update: store everything as SAVE does (N30). */
void el_glue_store(void);
/* Main loop: a complete MIDI message from USB or the TRS jack. */
void el_glue_midi(const uint8_t *message, size_t bytes);

/* From the platform side: its free-running 24 MHz counter, and the second
 * core (el_app.c over hal/fm1_cpu1.h): ok = it started and passed its
 * self-test; run hands a job over (1 = taken), wait: 0 = done, else it gave
 * up (one core from then on: run the job yourself). */
uint32_t el_platform_ticks(void);
int el_platform_cpu1_ok(void);
int el_platform_cpu1_run(void (*job)(uint32_t), uint32_t arg);
int el_platform_cpu1_wait(void);
#endif
