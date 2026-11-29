/* SPDX-License-Identifier: GPL-3.0-only */
/* Kombi 808 + 101 (ADR 0049): die Tabellen des SH-101-Parts, übernommen aus varianten/jxsh/app/jxsh_app.c (Parameter,
 * Anzeigen, Zuordnung zum Baustein sh101, INIT, Werkssounds). Teil der Einheit dk_app.c (DK_WITH_SH). */
/* ---- Parameter: Name, Höchstwert, Farbklasse, Anzeige; dazu der Parameter des Bausteins */
enum {
    P_RANGE, P_MOD, P_PW, P_PWM_SRC, P_PULSE, P_SAW, P_SUB, P_NOISE, P_SUB_MODE, P_CUTOFF, P_RESO, P_ENV, P_VCF_LFO,
    P_KYBD, P_VCA, P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_TRIGGER, P_LFO_RATE, P_LFO_WAVE, P_GLIDE, P_GLIDE_MODE,
    P_TRANSPOSE, P_FINE, P_VOLUME, P_DRIVE, P_12DB, P_ENV_FULL, P_RES_COMP, P_WHITE, P_NOISE_FLOOR, P_LFO_SYNC,
    P_LFO_INV, P_LFO_TRIG, P_MOD_SNAP, P_LIN_GLIDE, P_DECLICK, P_VEL_VCA, P_VEL_VCF, P_BEND_VCO, P_BEND_VCF, P_MOD_WHEEL,
    P_FM_AMT, P_FM_SRC,
    P_DIST_SEND, P_DIST_MODE, P_DIST_DRIVE, P_DIST_TONE, P_DIST_LEVEL,   /* Distortion-Send (0.1.2, nicht im Baustein) */
    SH_NP
};
#define C200 200u
/* (die Anzeigen laufen vor platform.c: eigene kleine Helfer statt str_cpy / fmt_int) */
static void t_put(char *b, const char *s) { while ((*b++ = *s++) != 0) {} }
static void t_num(char *b, int v)
{
    char t[8];
    int n = 0;
    if (v < 0) { *b++ = '-'; v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 7);
    while (n) *b++ = t[--n];
    *b = 0;
}
static void t_slider(uint8_t v, char *b) { t_num(b, v / 20); while (*b) b++; *b++ = '.'; *b++ = (char)('0' + v % 20u / 2u); *b = 0; }
static void t_onoff(uint8_t v, char *b) { t_put(b, v ? "ON" : "OFF"); }
static void t_range(uint8_t v, char *b) { static const char *const n[4] = {"16'", "8'", "4'", "2'"}; t_put(b, n[v & 3u]); }
static void t_pwm(uint8_t v, char *b) { static const char *const n[3] = {"ENV", "MAN", "LFO"}; t_put(b, n[v % 3u]); }
static void t_sub(uint8_t v, char *b) { static const char *const n[3] = {"2OCT25", "2OCT", "1OCT"}; t_put(b, n[v % 3u]); }
static void t_vca(uint8_t v, char *b) { t_put(b, v ? "ENV" : "GATE"); }
static void t_trig(uint8_t v, char *b) { static const char *const n[3] = {"LFO", "GATE", "G+TRG"}; t_put(b, n[v % 3u]); }
static void t_wave(uint8_t v, char *b) { static const char *const n[4] = {"TRI", "SQR", "RAND", "NOISE"}; t_put(b, n[v & 3u]); }
static void t_gmode(uint8_t v, char *b) { static const char *const n[3] = {"AUTO", "OFF", "ON"}; t_put(b, n[v % 3u]); }
static void t_trans(uint8_t v, char *b) { static const char *const n[3] = {"-1", "0", "+1"}; t_put(b, n[v % 3u]); }
static void t_fine(uint8_t v, char *b) { int c = ((int)v - 100) / 2; if (c > 0) *b++ = '+'; t_num(b, c); }
static void t_fmsrc(uint8_t v, char *b) { static const char *const n[5] = {"OFF", "PULSE", "SAW", "SUB", "NOISE"}; t_put(b, n[v % 5u]); }
static void t_12(uint8_t v, char *b) { t_put(b, v ? "12DB" : "24DB"); }
static void t_int(uint8_t v, char *b) { t_num(b, v); }
static void t_dmode(uint8_t v, char *b) { static const char *const n[4] = {"TUBE", "OD", "DIST", "RAT"}; t_put(b, n[v & 3u]); }

static const gm_param_t prm_sh[SH_NP] = {
    [P_RANGE] = {"RANGE", 3, C_SRC, t_range}, [P_MOD] = {"MOD", C200, C_MOD, t_slider},
    [P_PW] = {"PW", C200, C_SRC, t_slider}, [P_PWM_SRC] = {"PWM SRC", 2, C_SRC, t_pwm},
    [P_PULSE] = {"PULSE", C200, C_SRC, t_slider}, [P_SAW] = {"SAW", C200, C_SRC, t_slider},
    [P_SUB] = {"SUB", C200, C_SRC, t_slider}, [P_NOISE] = {"NOISE", C200, C_SRC, t_slider},
    [P_SUB_MODE] = {"SUB OCT", 2, C_SRC, t_sub}, [P_CUTOFF] = {"CUTOFF", C200, C_FLT, t_slider},
    [P_RESO] = {"RESO", C200, C_FLT, t_slider}, [P_ENV] = {"ENV", C200, C_FLT, t_slider},
    [P_VCF_LFO] = {"VCF MOD", C200, C_MOD, t_slider}, [P_KYBD] = {"KYBD", C200, C_FLT, t_slider},
    [P_VCA] = {"VCA", 1, C_AMP, t_vca}, [P_ATTACK] = {"ATTACK", C200, C_AMP, t_slider},
    [P_DECAY] = {"DECAY", C200, C_AMP, t_slider}, [P_SUSTAIN] = {"SUSTAIN", C200, C_AMP, t_slider},
    [P_RELEASE] = {"RELEASE", C200, C_AMP, t_slider}, [P_TRIGGER] = {"TRIGGER", 2, C_AMP, t_trig},
    [P_LFO_RATE] = {"RATE", C200, C_MOD, t_slider}, [P_LFO_WAVE] = {"WAVE", 3, C_MOD, t_wave},
    [P_GLIDE] = {"GLIDE", C200, C_AMP, t_slider}, [P_GLIDE_MODE] = {"GLIDE", 2, C_AMP, t_gmode},
    [P_TRANSPOSE] = {"TRANSP", 2, C_AMP, t_trans}, [P_FINE] = {"FINE", C200, C_SRC, t_fine},
    [P_VOLUME] = {"VOLUME", C200, C_AMP, t_slider}, [P_DRIVE] = {"DRIVE", C200, C_FX, t_slider},
    [P_12DB] = {"SLOPE", 1, C_FLT, t_12}, [P_ENV_FULL] = {"ENV FULL", 1, C_FLT, t_onoff},
    [P_RES_COMP] = {"RES COMP", 1, C_FLT, t_onoff}, [P_WHITE] = {"WHITE", 1, C_SRC, t_onoff},
    [P_NOISE_FLOOR] = {"FLOOR", 1, C_SRC, t_onoff}, [P_LFO_SYNC] = {"SYNC", 1, C_MOD, t_onoff},
    [P_LFO_INV] = {"INVERT", 1, C_MOD, t_onoff}, [P_LFO_TRIG] = {"KEY TRIG", 1, C_MOD, t_onoff},
    [P_MOD_SNAP] = {"SNAP", 1, C_MOD, t_onoff}, [P_LIN_GLIDE] = {"LINEAR", 1, C_AMP, t_onoff},
    [P_DECLICK] = {"DECLICK", 1, C_AMP, t_onoff}, [P_VEL_VCA] = {"VEL VCA", C200, C_AMP, t_slider},
    [P_VEL_VCF] = {"VEL VCF", C200, C_FLT, t_slider}, [P_BEND_VCO] = {"BEND VCO", C200, C_MOD, t_slider},
    [P_BEND_VCF] = {"BEND VCF", C200, C_MOD, t_slider}, [P_MOD_WHEEL] = {"MOD WHL", C200, C_MOD, t_slider},
    [P_FM_AMT] = {"FM AMT", C200, C_MOD, t_slider}, [P_FM_SRC] = {"FM SRC", 4, C_MOD, t_fmsrc},
    [P_DIST_SEND] = {"DST SEND", 127, C_FX, t_int}, [P_DIST_MODE] = {"MODE", 3, C_FX, t_dmode},
    [P_DIST_DRIVE] = {"DRIVE", 127, C_FX, t_int}, [P_DIST_TONE] = {"TONE", 127, C_FX, t_int},
    [P_DIST_LEVEL] = {"LEVEL", 127, C_FX, t_int},
};
/* der Parameter des Bausteins zu jedem Wert (P_FM_SRC setzt vier Schalter) */
static const uint8_t sh_id[SH_NP] = {
    [P_RANGE] = SH101_DCO_RANGE, [P_MOD] = SH101_DCO_LFO_VALUE, [P_PW] = SH101_DCO_PWM_VALUE,
    [P_PWM_SRC] = SH101_DCO_PWM_MODE, [P_PULSE] = SH101_PULSE_VOLUME, [P_SAW] = SH101_SAW_VOLUME,
    [P_SUB] = SH101_SUB_OSC_VOLUME, [P_NOISE] = SH101_NOISE_VOLUME, [P_SUB_MODE] = SH101_SUB_OSC_MODE,
    [P_CUTOFF] = SH101_FILTER_CUTOFF, [P_RESO] = SH101_FILTER_RESONANCE, [P_ENV] = SH101_FILTER_ENVELOPE_VALUE,
    [P_VCF_LFO] = SH101_FILTER_MODULATION_VALUE, [P_KYBD] = SH101_FILTER_KEYBOARD_VALUE, [P_VCA] = SH101_VCA_MODE,
    [P_ATTACK] = SH101_ADSR_ATTACK, [P_DECAY] = SH101_ADSR_DECAY, [P_SUSTAIN] = SH101_ADSR_SUSTAIN,
    [P_RELEASE] = SH101_ADSR_RELEASE, [P_TRIGGER] = SH101_ADSR_MODE, [P_LFO_RATE] = SH101_LFO_RATE,
    [P_LFO_WAVE] = SH101_LFO_WAVEFORM, [P_GLIDE] = SH101_PORTAMENTO_INTENSITY, [P_GLIDE_MODE] = SH101_PORTAMENTO_MODE,
    [P_TRANSPOSE] = SH101_OCTAVE_TRANSPOSE, [P_FINE] = SH101_MASTER_FINE_TUNE, [P_VOLUME] = SH101_VOLUME,
    [P_DRIVE] = SH101_DISTORTION_AMOUNT, [P_12DB] = SH101_FILTER_12DB, [P_ENV_FULL] = SH101_FILTER_ENVELOPE_VALUE_FULL_RANGE,
    [P_RES_COMP] = SH101_FILTER_VOLUME_CORRECTION, [P_WHITE] = SH101_WHITE_NOISE_ENABLED, [P_NOISE_FLOOR] = SH101_NOISE_FLOOR,
    [P_LFO_SYNC] = SH101_LFO_SYNC, [P_LFO_INV] = SH101_LFO_INVERTED, [P_LFO_TRIG] = SH101_LFO_TRIGGER,
    [P_MOD_SNAP] = SH101_DCO_LFO_VALUE_SNAP, [P_LIN_GLIDE] = SH101_PORTAMENTO_LINEAR, [P_DECLICK] = SH101_ADSR_DECLICK,
    [P_VEL_VCA] = SH101_CONTROL_VELOCITY_VOLUME, [P_VEL_VCF] = SH101_CONTROL_VELOCITY_ENVELOPE,
    [P_BEND_VCO] = SH101_CONTROL_BENDER_DCO, [P_BEND_VCF] = SH101_CONTROL_BENDER_FILTER,
    [P_MOD_WHEEL] = SH101_CONTROL_BENDER_MODULATION, [P_FM_AMT] = SH101_FM_INTENSITY, [P_FM_SRC] = SH101_FM_PULSE,
};
/* INIT: die Vorgaben des Bausteins (Säge und Sub voll, Filter offen, Gate+Trig) */
static const uint8_t init_sh[SH_NP] = {
    [P_RANGE] = 1, [P_SAW] = 200, [P_SUB] = 200, [P_CUTOFF] = 200, [P_KYBD] = 200, [P_DECAY] = 100, [P_TRIGGER] = 2,
    [P_LFO_RATE] = 100, [P_GLIDE_MODE] = 1, [P_TRANSPOSE] = 1, [P_FINE] = 100, [P_VOLUME] = 100,
    [P_DIST_MODE] = 0, [P_DIST_DRIVE] = 60, [P_DIST_TONE] = 70, [P_DIST_LEVEL] = 64,   /* TUBE (Wunsch 28.11.) */
};


enum { SC_BASS, SC_LEAD, SC_SEQ, SC_FX };
typedef struct { const char *name; uint8_t cat; uint8_t n; uint8_t kv[24][2]; } sh_recipe_t;
static const sh_recipe_t recipes[] = {
    {"SAW BASS", SC_BASS, 9, {{P_SUB, 140}, {P_SUB_MODE, 1}, {P_CUTOFF, 90}, {P_RESO, 40}, {P_ENV, 120}, {P_DECAY, 70}, {P_SUSTAIN, 40}, {P_RELEASE, 20}, {P_VCA, 1}}},
    {"SUB BASS", SC_BASS, 9, {{P_SAW, 0}, {P_SUB_MODE, 2}, {P_CUTOFF, 70}, {P_ENV, 40}, {P_DECAY, 60}, {P_SUSTAIN, 120}, {P_RELEASE, 30}, {P_VCA, 1}, {P_KYBD, 120}}},
    {"ACID", SC_BASS, 9, {{P_SUB, 0}, {P_CUTOFF, 40}, {P_RESO, 175}, {P_ENV, 150}, {P_DECAY, 50}, {P_GLIDE, 60}, {P_GLIDE_MODE, 0}, {P_DRIVE, 40}, {P_VCA, 0}}},
    {"PULSE BASS", SC_BASS, 10, {{P_PULSE, 200}, {P_SAW, 0}, {P_SUB, 120}, {P_PW, 60}, {P_PWM_SRC, 1}, {P_CUTOFF, 80}, {P_RESO, 60}, {P_ENV, 100}, {P_DECAY, 50}, {P_VCA, 1}}},
    {"SQUELCH", SC_BASS, 7, {{P_SUB, 60}, {P_CUTOFF, 30}, {P_RESO, 190}, {P_ENV, 170}, {P_DECAY, 40}, {P_DRIVE, 80}, {P_VCA, 0}}},
    {"LEAD", SC_LEAD, 11, {{P_SUB, 0}, {P_CUTOFF, 130}, {P_RESO, 60}, {P_ENV, 60}, {P_ATTACK, 10}, {P_SUSTAIN, 150}, {P_RELEASE, 60}, {P_VCA, 1}, {P_GLIDE, 40}, {P_GLIDE_MODE, 0}, {P_MOD_WHEEL, 80}}},
    {"PWM LEAD", SC_LEAD, 10, {{P_PULSE, 200}, {P_SAW, 0}, {P_SUB, 0}, {P_PW, 120}, {P_PWM_SRC, 2}, {P_LFO_RATE, 90}, {P_CUTOFF, 140}, {P_RESO, 40}, {P_SUSTAIN, 170}, {P_VCA, 1}}},
    {"WHISTLE", SC_LEAD, 8, {{P_SAW, 20}, {P_SUB, 0}, {P_RESO, 200}, {P_CUTOFF, 100}, {P_KYBD, 200}, {P_SUSTAIN, 200}, {P_VCA, 1}, {P_RELEASE, 40}}},
    {"PLUCK", SC_SEQ, 8, {{P_SUB, 100}, {P_CUTOFF, 60}, {P_RESO, 120}, {P_ENV, 130}, {P_DECAY, 35}, {P_SUSTAIN, 0}, {P_RELEASE, 20}, {P_VCA, 1}}},
    {"BLIP", SC_SEQ, 8, {{P_PULSE, 200}, {P_SAW, 0}, {P_SUB, 0}, {P_RANGE, 2}, {P_CUTOFF, 100}, {P_RESO, 80}, {P_ENV, 160}, {P_DECAY, 20}}},
    {"AUTO TRIG", SC_SEQ, 8, {{P_TRIGGER, 0}, {P_LFO_RATE, 130}, {P_CUTOFF, 60}, {P_RESO, 120}, {P_ENV, 130}, {P_DECAY, 40}, {P_SUSTAIN, 0}, {P_VCA, 1}}},
    {"NOISE HAT", SC_FX, 10, {{P_NOISE, 200}, {P_SAW, 0}, {P_SUB, 0}, {P_CUTOFF, 170}, {P_RESO, 30}, {P_KYBD, 0}, {P_VCA, 1}, {P_DECAY, 15}, {P_SUSTAIN, 0}, {P_WHITE, 1}}},
    {"SIREN", SC_FX, 5, {{P_LFO_RATE, 60}, {P_MOD, 150}, {P_SUB, 0}, {P_SUSTAIN, 200}, {P_VCA, 1}}},
    {"RANDOM", SC_FX, 8, {{P_LFO_WAVE, 2}, {P_LFO_RATE, 140}, {P_VCF_LFO, 160}, {P_CUTOFF, 80}, {P_RESO, 150}, {P_SUB, 0}, {P_SUSTAIN, 200}, {P_VCA, 1}}},
};

#define NREC (sizeof recipes / sizeof recipes[0])
