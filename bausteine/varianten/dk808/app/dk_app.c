/* SPDX-License-Identifier: GPL-3.0-only */
/* 808 solo für das M-VAVE FM-1 (ADR 0050, Feature B20): eine Drum-Machine wie der Bereich BEAT von FM1-Electro.
 * Klang: der Baustein dk808 (DrumKern, alle 17 Instrumente, float) auf zwei Zuständen (Kern 0: alles außer DK_K1_MASK,
 * Kern 1: CH, OH, CY neben Delay, Hall und Distortion). Sequencer, Generator und Kits: app/dk_beat.c (aus FM1-Electro
 * engine/drums.c, drum_factory.c). Bedienung: app/dk_ui.c (aus FM1-Electro ui/el_ui.c, Bereich BEAT), statt gm_ui.c
 * (GM_UI_FILE). Vom Gerüst bleiben Audio, Takt (intern, MIDI-Clock), MIDI, Kern 1, Effekte und die Plattform.
 *
 * Ablauf je Block: GM_PRE_C1 (Kern 0, bevor Kern 1 startet) wendet die Befehle der Bedienung an, rechnet Steps, Rolls
 * und Chokes und schlägt beide Zustände an; dann rechnet Kern 0 Zustand A (kern_render), Kern 1 Zustand B, Delay,
 * Hall und die Distortion (GM_FX_EXTRA). DK_LAST=1: eingebautes Messmuster (README). */
#define GM_TITLE "TR-808"
#define GM_ACCENT RGB(255, 120, 0)
#ifndef DK_WITH_SH
#define DK_WITH_SH 0                            /* 1: Kombi 808 + 101 (varianten/dk101, ADR 0049): Part 1 = SH-101 */
#endif
#ifndef DK_WITH_JX
#define DK_WITH_JX 0                            /* 1: Kombi 808 + 101 + JX (varianten/dkjxsh, ADR 0049): JX-8P-Pool auf Kern 1 */
#endif
#if DK_WITH_JX                                  /* (808 + 101 + JX: der Pool ist voll, die Puffer der Live-Schleife liegen im RAM) */
#define LV_STORE_ATTR __attribute__((aligned(4)))
#define LV_RT_ATTR __attribute__((aligned(4)))
#define SD_ATTR __attribute__((aligned(4)))      /* (auch die Verzeichnistabelle, ADR 0056) */
#endif
#define GM_PARTS (DK_WITH_JX ? 3u : DK_WITH_SH ? 2u : 1u)
#define GM_NAMEMAX 10u
#define GM_SOUND_VER 1u
#define GM_JR_MAGIC 0x54534B44u                 /* "DKST" (das Journal des Gerüsts bleibt hier ungenutzt) */
#define GM_SEND_FIRST 0
#define GM_UI_FILE "dk_ui.c"
#define GM_STORE_DIR 1                          /* Speicher je Firmware (ADR 0056): Blob 1 (Einstellungen, Pattern, Kits, Fills), */
#define STORE_BLOBS (1u << 1 | 1u << 2)         /* Blob 2 (Step-Werte); kein Journal, von 0.1.0 wird absichtlich nichts übernommen */
#define STORE_JR_MAGIC 0u
#define LV_EV_MAX 16                            /* (die Live-Schleife des Gerüsts bleibt ungenutzt: REC nimmt ins Pattern auf, wie BEAT) */
#include "gm_types.h"
#include "dk_beat.h"

/* Das Gerüst verlangt Tabellen für Sounds und Seiten; 808 solo nutzt sie nicht (eigene Bedienung, Kits in dk_beat.c) */
enum { GM_NP = 1 };
static const gm_param_t gm_params[GM_NP] = {{"-", 1, C_AMP, 0}};
static const uint8_t gm_init_v[GM_NP] = {0};
enum { GM_NCAT = 1 };
static const char *const gm_cat_name[GM_NCAT] = {"KITS"};
typedef struct { const char *name; uint8_t cat; uint8_t v[GM_NP]; } gm_sound_t;
#define GM_NFAC 1u
static gm_sound_t gm_factory[GM_NFAC] = {{"808", 0, {0}}};
static const page_t gm_pages[] __attribute__((unused)) = {{G_HOME, ST_HOME, "PLAY", {{"", K_NONE, 0}, {"", K_NONE, 0}, {"", K_NONE, 0}, {"", K_NONE, 0}}}};
static const layer_t gm_layers[NGROUP] __attribute__((unused)) = {{0}};

#define DSPF __attribute__((section(".dsp_text"), noinline))
#include "gm_dist.h"
#if DK_WITH_SH                                  /* (Kombis: der Pool ist voll, die kleinen Puffer liegen im RAM) */
#define DKPOOL
#else
#define DKPOOL __attribute__((section(".pool")))
#endif
#ifndef DK_GAIN
#define DK_GAIN 1.6f                            /* Velocity 100: Spitzen 0,2 (CB) bis 0,6 (HC); BD so etwa -13 dBFS */
#endif
/* Distortion (FM1-Electro: HOME + EDIT): Modus, Drive, Tone, Level; der Send der 808 steht in db_engA/B.dist */
static volatile uint8_t dist_v[4] = {0, 60, 70, 64};
static float dist_buf[2][GM_BLOCK] DKPOOL;   /* Send von Kern 0: Block n schreibt [n & 1] */
static float dist_k1[GM_BLOCK] DKPOOL;       /* Send von Kern 1 (Block davor) */
static float k1_l[GM_BLOCK], k1_r[GM_BLOCK];
static float k1_snd[2][GM_BLOCK] DKPOOL;     /* Delay/Hall-Send von Kern 1 (Block davor) */
static void dk_fx_pre(float *sl, float *sr);
static void dk_k1(float *wl, float *wr);
static void dk_pre_c1(void);
#define GM_FX_PRE(sl, sr) dk_fx_pre(sl, sr)
#define GM_FX_EXTRA(wl, wr) dk_k1(wl, wr)
#define GM_FX_EXTRA_ON() 1
#define GM_PRE_C1() dk_pre_c1()
static void dk_post_mix(float *ml, float *mr, float *wl, float *wr);
#define GM_POST_MIX(ml, mr, wl, wr) dk_post_mix(ml, mr, wl, wr)

#if DK_WITH_SH
#include "sh101/sh101.h"
#include "dk_sh.c"
static sh101_t sh __attribute__((section(".pool"), aligned(16)));
#define SH_GAIN (4.0f * 0.5f)                   /* wie JXSH (SH-101 solo 4,0, in der Kombi -6 dB) */
static volatile float sh_dist;                  /* Anteil des SH-101 im Distortion-Send */
static DSPF void sh_set(unsigned i, uint8_t v)  /* (wie jxsh_app.c) */
{
    if (i >= SH_NP || i >= P_DIST_SEND) return;
    if (v > prm_sh[i].max) v = prm_sh[i].max;
    if (i == P_FM_SRC) { for (unsigned k = 0; k < 4u; k++) sh101_set(&sh, SH101_FM_PULSE + k, v == k + 1u ? 1.0f : 0.0f); return; }
    sh101_set(&sh, sh_id[i], (float)v / (float)prm_sh[i].max);
}
#endif
#if DK_WITH_JX
#include "jx.h"
#ifndef JX_POOL
#define JX_POOL 3
#endif
#define DK_TRIM_JX 4.2f                         /* wie JXSH */
static jx_t synth __attribute__((section(".pool"), aligned(16)));
static float jx_l[GM_BLOCK], jx_r[GM_BLOCK];
#endif
static void kern_boot(void)
{
    gm_dist_init();
#if DK_WITH_SH
    sh101_init(&sh, 44100.0);
#endif
#if DK_WITH_JX
    jx_init(&synth, JX_POOL, 20261129u);
    synth.cores = 1;                            /* (der ganze Pool auf Kern 1) */
#endif
}   /* (der Klang: db_init/db_restore in app_main, vor dem Audio) */
#if DK_WITH_SH
static DSPF void kern_set(unsigned p, unsigned i, uint8_t v) { if (p == 1u) sh_set(i, v); }
#else
static DSPF void kern_set(unsigned p, unsigned i, uint8_t v) { (void)p; (void)i; (void)v; }
#endif
static DSPF void kern_load(unsigned p, const uint8_t *v) { (void)p; (void)v; }
/* MIDI-Noten (und die Live-Schleife des Gerüsts): das Teil nach der Drum-Map, aufgenommen, wenn REC an ist */
#if DK_WITH_SH
static DSPF void kern_on(unsigned p, int note, int vel, int legato)
{
    (void)legato;
    if (p == 1u) sh101_note_on(&sh, note, (float)vel * (1.0f / 127.0f)); else db_note(note, vel);
}
static DSPF void kern_off(unsigned p, int note) { if (p == 1u) sh101_note_off(&sh, note); }
static DSPF void kern_all_off(unsigned p) { if (p == 1u) sh101_all_notes_off(&sh); else db_post(DB_PANIC, 0, 0, 0, 0); }
#else
static DSPF void kern_on(unsigned p, int note, int vel, int legato) { (void)p; (void)legato; db_note(note, vel); }
static DSPF void kern_off(unsigned p, int note) { (void)p; (void)note; }
static DSPF void kern_all_off(unsigned p) { (void)p; db_post(DB_PANIC, 0, 0, 0, 0); }
#endif
static DSPF void kern_bend(unsigned p, float b) { (void)p; (void)b; }
static DSPF void kern_mod(unsigned p, float m) { (void)p; (void)m; }
static void kern_render(unsigned p, float *l, float *r, unsigned n);
static int kern_voices(unsigned p) { (void)p; return db_voices(); }
static int kern_stage(unsigned stage, unsigned p) { (void)stage; (void)p; return 0; }

#include "gm_app.c"

#if defined(DK_LAST) && DK_LAST
/* Messmuster: Phase 0 nichts, dann je 1 s (688 Blöcke) ein Instrument alle 1/16 (Velocity 127), Phase 18 alle 17
 * zugleich, Phase 19 ein volles Pattern; Delay, Hall und Distortion-Send an. Takte je Block je Phase in dk_last_*. */
enum { DK_PH = 688u, DK_STEP = 86u, DK_NPH = 20u };
volatile uint32_t dk_last_peak[DK_NPH], dk_last_sum[DK_NPH], dk_last_n[DK_NPH];
volatile uint32_t dk_last_peak1[DK_NPH], dk_last_sum1[DK_NPH];
static volatile uint32_t dk_blk, dk_t1, dk_k0;   /* dk_k0: Takte auf Kern 0 in diesem Block (Sequencer, A, Punch-ins) */
static DSPF void dk_last_pattern(void)
{
#if defined(DB_COMBO) && DB_COMBO
    static const uint32_t pat[16] = {
        1u << P_BD | 1u << P_CH | 1u << P_CY, 1u << P_CH, 1u << P_OH | 0, 1u << P_CH | 1u << P_RS,
        1u << P_SD | 1u << P_CP | 1u << P_CH, 1u << P_CH | 1u << P_CB, 1u << P_OH | 0, 1u << P_CH | 1u << P_BD,
        1u << P_BD | 1u << P_CH, 1u << P_CH | 0, 1u << P_OH | 1u << P_LT, 1u << P_CH | 0,
        1u << P_SD | 1u << P_CP | 1u << P_CH, 1u << P_CH | 1u << P_LT, 1u << P_OH | 1u << P_HT | 0, 1u << P_CH | 1u << P_SD | 0};
#else
    static const uint32_t pat[16] = {
        1u << P_BD | 1u << P_CH | 1u << P_CY, 1u << P_CH, 1u << P_OH | 1u << P_LC, 1u << P_CH | 1u << P_RS,
        1u << P_SD | 1u << P_CP | 1u << P_CH, 1u << P_CH | 1u << P_CB, 1u << P_OH | 1u << P_HC, 1u << P_CH | 1u << P_BD,
        1u << P_BD | 1u << P_CH, 1u << P_CH | 1u << P_HC, 1u << P_OH | 1u << P_LT, 1u << P_CH | 1u << P_MA,
        1u << P_SD | 1u << P_CP | 1u << P_CH, 1u << P_CH | 1u << P_LT, 1u << P_OH | 1u << P_HT | 1u << P_CL, 1u << P_CH | 1u << P_SD | 1u << P_LG};
#endif
    uint32_t ph = dk_blk / DK_PH, k = dk_blk % DK_PH, hit = 0;
    if (dk_blk == 100u) {
#ifndef DK_LAST_FX
#define DK_LAST_FX 1                            /* Messung: Delay und Hall an */
#endif
#ifndef DK_LAST_DIST
#define DK_LAST_DIST 1                          /* Messung: Distortion-Send an */
#endif
        if (DK_LAST_FX) { syn_fx_set(FX_DLY_LEVEL, 100); syn_fx_set(FX_REV_LEVEL, 100); fx_on = 1; part_send[0][0] = part_send[0][1] = 0.5f; }
        if (DK_LAST_DIST) db_engA.dist = db_engB.dist = 0.3f;
#if DK_WITH_SH
        {   /* SH-101 im schwersten Fall (wie JXSH_LAST: SQUELCH mit Drive, hohe Resonanz), Note gehalten */
            sh101_set(&sh, SH101_FILTER_CUTOFF, 0.15f); sh101_set(&sh, SH101_FILTER_RESONANCE, 0.95f);
            sh101_set(&sh, SH101_FILTER_ENVELOPE_VALUE, 0.85f); sh101_set(&sh, SH101_DISTORTION_AMOUNT, 0.4f);
            sh101_set(&sh, SH101_SUB_OSC_VOLUME, 0.3f); sh101_set(&sh, SH101_VCA_MODE, 0.0f);
            sh101_note_on(&sh, 36, 0.8f);
        }
#endif
#if DK_WITH_JX
        {   /* JX im schwersten Fall (wie JXSH_LAST): ein PAD-Ton, Chorus voll, Sends offen, so viele Noten wie Stimmen */
            unsigned i = 0;
            while (i + 1u < jx_preset_count && jx_presets[i].cat != 9u) i++;
            jx_part_load(&synth, 0, jx_presets[i].v);
            jx_part_set(&synth, 0, JP_CHORUS, jx_param_max(JP_CHORUS));
            for (int k = 0; k < JX_POOL; k++) jx_note_on(&synth, 0, 60 + 4 * k, 0.8f, 0);
        }
#endif
#ifndef DK_LAST_PUNCH
#define DK_LAST_PUNCH 1
#endif
        if (DK_LAST_PUNCH && DK_PUNCH) pn.punch = 0x7Fu & ~(8u | 2u);          /* alle Punch-ins an; nicht REPEAT (spielt das Muster um) und THROW (blendet aus: Delay/Hall ruhen) */
    }
    if (k == 0) db_post(DB_PANIC, 0, 0, 0, 0);
    if (ph && ph < DK_NPH && k % DK_STEP == 0)
        hit = ph <= DB_PARTS ? 1u << (ph - 1u) : ph == DB_PARTS + 1u ? (1u << DB_PARTS) - 1u : pat[(k / DK_STEP + ph * 4u) & 15u];
    for (unsigned i = 0; i < DB_PARTS; i++) if (hit >> i & 1u) db_post(DB_HIT, (uint8_t)i, 127, 0, 0);
}
#endif

/* Kern 0, bevor Kern 1 startet: der Sequencer (Befehle, Steps mit Swing, Rolls) für beide Zustände */
static DSPF void dk_pre_c1(void)
{
#if defined(DK_LAST) && DK_LAST
    uint32_t t0 = fm1_ticks();
#endif
    float tick_len = EL_SR * 60.0f / ((tempo_set < 40.0f ? 40.0f : tempo_set) * 24.0f);
    float ticks = (float)clk_ticks + (ext_follow ? 0.0f : int_acc / tick_len);
#if defined(DK_LAST) && DK_LAST
    dk_last_pattern();
#endif
    db_block(xport == 1, ticks, bpm_now, GM_BLOCK);
#if defined(DK_LAST) && DK_LAST
    dk_k0 = fm1_ticks() - t0;
#endif
}
/* Kern 0: Zustand A; sein Distortion-Send für Kern 1 im nächsten Block */
static DSPF void kern_render(unsigned p, float *l, float *r, unsigned n)
{
    uint32_t q = block_no & 1u;
#if defined(DK_LAST) && DK_LAST
    uint32_t t0 = fm1_ticks();
#endif
#if DK_WITH_SH
    if (p == 1u) {                              /* der SH-101 auf Kern 0 */
        float g = sh_dist * part_level[1];
        sh101_prepare(&sh);
        for (unsigned i = 0; i < n; i++) { float y = sh101_sample(&sh) * SH_GAIN; l[i] += y; r[i] += y; dist_buf[q][i] += y * g; }
#if defined(DK_LAST) && DK_LAST
        dk_k0 += fm1_ticks() - t0;
#endif
        return;
    }
#else
    (void)p;
#endif
#if DK_WITH_JX
    if (p == 2u) return;                        /* der JX rechnet auf Kern 1 (dk_k1) */
#endif
    for (unsigned i = 0; i < n; i++) dist_buf[q][i] = 0;
    db_render_k0(l, r, dist_buf[q], (int)n);
    for (unsigned i = 0; i < n; i++) { l[i] *= DK_GAIN; r[i] *= DK_GAIN; dist_buf[q][i] *= DK_GAIN * part_level[0]; }
    FM1_C1_SYNC();
#if defined(DK_LAST) && DK_LAST
    dk_k0 += fm1_ticks() - t0;
#endif
}
/* Kern 1, vor Delay und Hall: die Sends von Zustand B aus dem Block davor */
static DSPF void dk_fx_pre(float *sl, float *sr)
{
#if defined(DK_LAST) && DK_LAST
    dk_t1 = FM1_C1_T4;
#endif
    for (unsigned i = 0; i < GM_BLOCK; i++) { sl[i] += k1_snd[0][i]; sr[i] += k1_snd[1][i]; }
}
/* Kern 1, nach Delay und Hall: die Distortion des Blocks davor (Sends beider Zustände), dann Zustand B */
static DSPF void dk_k1(float *wl, float *wr)
{
    uint32_t q = (block_no - 1u) & 1u;
#if DK_WITH_SH
    if (db_engA.dist > 0.0f || db_engB.dist > 0.0f || sh_dist > 0.0f) {
#else
    if (db_engA.dist > 0.0f || db_engB.dist > 0.0f) {
#endif
        for (unsigned i = 0; i < GM_BLOCK; i++) dist_k1[i] += dist_buf[q][i];
        gm_dist_process(dist_k1, (int)GM_BLOCK, dist_v[0], dist_v[1], dist_v[2], dist_v[3]);
        for (unsigned i = 0; i < GM_BLOCK; i++) { wl[i] += dist_k1[i]; wr[i] += dist_k1[i]; }
    }
    for (unsigned i = 0; i < GM_BLOCK; i++) k1_l[i] = k1_r[i] = dist_k1[i] = 0;
    db_render_k1(k1_l, k1_r, dist_k1, (int)GM_BLOCK);
    {
        float lv = part_level[0] * DK_GAIN, s0 = part_send[0][0] * lv, s1 = part_send[0][1] * lv;
        for (unsigned i = 0; i < GM_BLOCK; i++) {
            float y = k1_l[i];
            wl[i] += y * lv; wr[i] += y * lv;
            k1_snd[0][i] = y * s0; k1_snd[1][i] = y * s1;
            dist_k1[i] *= lv;
        }
    }
#if DK_WITH_JX
    for (unsigned i = 0; i < GM_BLOCK; i++) jx_l[i] = jx_r[i] = 0;
    jx_render(&synth, jx_l, jx_r, bpm_now);
    {
        float lv = part_level[2] * DK_TRIM_JX;
        for (unsigned i = 0; i < GM_BLOCK; i++) {
            wl[i] += jx_l[i] * lv; wr[i] += jx_r[i] * lv;
            k1_snd[0][i] += synth.send_sum[0][i] * lv; k1_snd[1][i] += synth.send_sum[1][i] * lv;
        }
    }
#endif
#if defined(DK_LAST) && DK_LAST
    {
        uint32_t t = FM1_C1_T4 - dk_t1, ph = dk_blk / DK_PH;
        if (ph < DK_NPH) { if (t > dk_last_peak1[ph]) dk_last_peak1[ph] = t; dk_last_sum1[ph] += t; }
    }
#endif
}

#if defined(DK_LAST) && DK_LAST
/* Messung: nach den Punch-ins (GM_POST_MIX) steht die Arbeit von Kern 0 dieses Blocks fest */
static DSPF void dk_last_k0(uint32_t t)
{
    uint32_t ph = dk_blk / DK_PH;
    t += dk_k0;
    if (ph < DK_NPH) { if (t > dk_last_peak[ph]) dk_last_peak[ph] = t; dk_last_sum[ph] += t; dk_last_n[ph]++; }
    dk_blk++;
}
#endif
