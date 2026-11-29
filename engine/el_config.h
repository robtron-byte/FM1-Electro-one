/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * FM1-Electro: shared build configuration for device and host builds. */
#ifndef EL_CONFIG_H
#define EL_CONFIG_H
#include <stddef.h>
#include <stdint.h>
#include "fm1_block.h"

#define EL_SAMPLE_RATE ((float)FM1_SAMPLE_RATE)
#define EL_BLOCK FM1_BLOCK_FRAMES

/* docs/adr/0039: the JX-8P engine (engine/jx8p.c, from fm1-synths) in place of the MKS-50 (engine/mks.c).
 * 1 = JX-8P (the default since 0.5.6-alpha, the user's choice 21.11.), 0 = MKS-50 as before; make jx-ab
 * compares them. The host tests build both (Makefile). */
#ifndef EL_SYNTH_JX
#define EL_SYNTH_JX 1
#endif

/* docs/adr/0057: FM1-Electro rechnet keine eigene JP-6-Distortion mehr (Wunsch des Nutzers 28.11.); Distortion gibt es
 * nur als Send DIST für alle Parts (engine/fx.c). 0 = ohne (Standard, der Nutzer hat entschieden), 1 = wie bis 0.5.6
 * (Bausteine für die Prüfung gegen die Vorlage, make jp6dist-ab zum Anhören). */
#ifndef EL_JP6_DIST
#define EL_JP6_DIST 0
#endif

/* Everything called from the audio interrupt must live in internal SRAM on
 * the device (see FM1_AUDIO_CODE in the SDK). Host builds ignore placement. */
/* EL_PLATFORM: the build on our own platform (platform/, docs/adr/0021): the
 * audio code in SRAM too (.dsp_text, copied at boot: a taken branch costs half
 * there of what it costs from the flash's cache, CPU test 2026-11-05). */
#if defined(EL_PLATFORM)
#define EL_DSP_CODE __attribute__((section(".dsp_text"), noinline, used))
#define EL_DSP_DATA __attribute__((section(".dsp_rodata"), aligned(4)))
#define EL_DSP_HELPER __attribute__((section(".dsp_text")))
#define EL_DSP_VOICE __attribute__((section(".dsp_text"), noinline))
#elif defined(FM1_HOST_TEST)
#define EL_DSP_CODE
#define EL_DSP_DATA
#define EL_DSP_HELPER
#define EL_DSP_VOICE
#else
#define EL_DSP_CODE __attribute__((section(".volatile_ram_code"), noinline, used))
#define EL_DSP_DATA __attribute__((section(".volatile_ram.fm1"), aligned(4)))
/* Small helpers on the audio path: in SRAM when not inlined. */
#define EL_DSP_HELPER __attribute__((section(".volatile_ram_code")))
/* Larger per-voice code called from one render loop: kept out of line, so
 * each exists once in SRAM and Flash instead of copied into its caller. */
#define EL_DSP_VOICE __attribute__((section(".volatile_ram_code"), noinline))
#endif

/* Code of the engine's sound files that only the control side calls (boot,
 * generator): from the flash, so it does not take the audio code's SRAM
 * (platform/firmware/app.ld puts .ctrl_text into .text; 0.5.4-alpha: the
 * SRAM was 52 bytes short). Never call it from the audio interrupt. */
#if defined(EL_PLATFORM)
#define EL_CTRL_CODE __attribute__((section(".ctrl_text")))
#else
#define EL_CTRL_CODE
#endif

#define EL_FENCE() __sync_synchronize()

/* Unroll the next loop fully (clang, the device's compiler; others ignore it). */
#if defined(__clang__)
#define EL_UNROLL _Pragma("clang loop unroll(full)")
#else
#define EL_UNROLL
#endif

/* Step condition (docs/adr/0025): a step plays on pass n of every m of its
 * pattern (passes counted from the pattern's start): 1:1 always, 1:2 the
 * first of every two, 2:2 the second, 1:4 .. 4:4 one of every four. */
enum { EL_COND_ALWAYS, EL_COND_1_2, EL_COND_2_2, EL_COND_1_4, EL_COND_2_4, EL_COND_3_4, EL_COND_4_4, EL_CONDS };
static inline int el_cond_plays(unsigned cond, unsigned pass)
{
    static const uint8_t every[EL_CONDS] = {1, 2, 2, 4, 4, 4, 4}, which[EL_CONDS] = {0, 0, 1, 0, 1, 2, 3};
    return cond >= EL_CONDS || pass % every[cond] == which[cond];
}
/* Step probability (docs/adr/0025): 0 = always, n = 1..9 plays a step in
 * (10 - n) x 10 % of its passes (90 .. 10 %). rnd: a fresh random word. */
enum { EL_PROBS = 10 };
static inline int el_prob_percent(unsigned prob) { return prob && prob < EL_PROBS ? (int)(10u - prob) * 10 : 100; }
static inline int el_prob_plays(unsigned prob, uint32_t rnd)
{
    return !prob || prob >= EL_PROBS || (int)((rnd >> 8) % 100u) < el_prob_percent(prob);
}
static inline uint32_t el_rnd(uint32_t *s)
{
    uint32_t n = *s;
    n ^= n << 13; n ^= n >> 17; n ^= n << 5;
    return *s = n ? n : 0x9e3779b9u;
}

static inline int el_clampi(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline float el_clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
/* The BEAT kit in fixed point (engine/dr_fixed.c, docs/adr/0022): on the own
 * platform; the host and FM1 Open's SDK keep the float 808. */
#ifndef TR808_FIXED
#if defined(EL_PLATFORM)
#define TR808_FIXED 1
#else
#define TR808_FIXED 0
#endif
#endif
#endif
