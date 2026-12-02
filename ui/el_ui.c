/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Four-area panel, laid out after the FM-1's front:
 *
 *   MASTER   SELECT              screen         KNOB 1  KNOB 2  KNOB 3  KNOB 4
 *   PRESETS  ALGORITHM                          FX   SEL  ENV  LFO  EDIT GLO
 *   OCT -    OCT +                              HOME SAVE ARP  SEQ  PLAY REC  (PLAY = PLAY/STOP)
 *   27 keys in two rows: 11 black ones (3-2-3-2-1) above 16 white ones
 *
 * The left column is structure: SELECT the pattern, ALGORITHM tempo (GLO:
 * pattern length, EDIT: swing / note length / step length), PRESETS the
 * sound (BEAT: the kit). The four knobs are the sound, each above the area
 * button it belongs to on the HOME pages. EDIT and GLO are the two shifts.
 *
 * Everywhere
 *   FX / SEL / ENV / LFO  areas BEAT / RHYTHM / STRINGS / BASS; press the
 *                         active one again for the next sound page
 *   GLO + area button     mute / unmute that area
 *   HOME                  overview: KNOB 1-4 levels (GLO: delay time, feedback, reverb
 *                         size, decay), PRESETS reverb (GLO: delay) return, white keys
 *                         pick patterns, OCT -/+ bank 1-16 / 17-24, black keys 1-4 mute.
 *                         A slot key held + another of its area: a chain (S16).
 *                         Slots 1-16 hold a generated groove in their style; ARP +
 *                         white key = new groove for that slot. New grooves are kept in
 *                         Flash by themselves and survive a restart.
 *   HOME + EDIT           distortion: KNOB 1-4 send of BEAT / RHYTHM / STRINGS / BASS,
 *                         PRESETS type (OFF OD DIST RAT TUBE), ALGORITHM drive, SELECT tone
 *   PLAY / REC            transport / record into the current area (EDIT + REC clears it,
 *                         REC held a second: clear and record anew, N28)
 *   ARP held              generator: KNOB 1 style, KNOB 2 density, white key = new part
 *   ARP tapped            RHYTHM / STRINGS / BASS: arpeggiator on / off (EDIT + ARP: HOLD)
 *   SAVE                  then white key 1-8: copy the playing groove to user slot
 *                         17-24 and store everything in Flash (SAVE again: store only)
 *   SELECT                pattern (all areas)
 *   ALGORITHM             tempo; GLO: pattern length; EDIT: see the areas (HOME + GLO: fine tempo)
 *
 * BEAT    black keys pick + play a drum (BD SD RS CP CB CY OH CH ZP PU), white keys
 *         set steps. EDIT + white accent, GLO + white roll, EDIT + black clear,
 *         GLO + black mute. KNOB 1-4 drum sound, PRESETS kit, GLO + SELECT
 *         instrument, EDIT + ALGORITHM swing. A step key held: PRESETS passes,
 *         ALGORITHM chance, KNOB 1 pitch (semitones), KNOB 2 velocity (docs/adr/0028).
 * RHYTHM / STRINGS / BASS
 *   KEYS  (SEQ off) all keys play the sound, OCT -/+ octave. REC while running
 *         records live, REC while stopped enters notes step by step (EDIT + key: rest).
 *         STRINGS, RHYTHM: GLO + white key 1-9 picks the chord (1 = single notes).
 *         A chord sound (KEY MODE CHORD) sets it; the next sound without one ends it.
 *         BASS plays and records single notes only (mono, N26).
 *         GLO + SEQ: TRANSPOSE, a key moves the area's sequence (C4 = 0), EDIT + key
 *         all of RHYTHM, STRINGS and BASS (not the drums); kept and stored (N27).
 *   STEP  (SEQ on) white keys switch steps on/off and select them, EDIT + white
 *         accent, GLO + white tie, OCT -/+ steps 1-16 / 17-32, GLO + SELECT step.
 *         KNOB 1 note, 2 octave, 3 chord (STRINGS) or accent, 4 inversion
 *         (STRINGS) or tie.
 *   KNOB 1-4 sound page, PRESETS sound (your own first, then MKS-50, JP-6 and
 *   the own factory sounds; EDIT + PRESETS switches the engine, GLO + PRESETS
 *   steps through your own only), EDIT + ALGORITHM note length (STRINGS: step
 *   length 1/16 .. 8 bars for long chord sequences). After the five sound
 *   pages: ARP (mode, rate, octaves, gate).
 *   EDIT + area button: synth editor for that area, every parameter of the
 *   engine in the sections of the original panel (EDIT LED on). SELECT
 *   section, ALGORITHM page, KNOB 1-4 the four knobs of the page, PRESETS
 *   sound, keys play; the sequencer keeps playing. The area button again
 *   (or HOME, SEQ) leaves it. */
#include "el_ui.h"
#include "el_fmt.h"
#include "el_editor.h"
#include "el_live.h"
#include "dsp_math.h"
#include <stdio.h>
#include <string.h>
/* Pixel-Animationen (docs/adr/0062): Boxer in der Ecke der Notenrolle, Startbild. Schalter nach ADR 0006: Standard 0
 * (Host-Tests unverändert), das Gerätepaket baut mit 1 (tools/build_platform.py). */
#ifndef EL_ANIM
#define EL_ANIM 0
#endif
#if EL_ANIM
#include "el_sprite.h"
#endif

#define BIT(n) (1u << (n))
enum { BACK = 0x0000, PANEL = 0x18e3, GRID = 0x2945, TEXT = 0xef5d, DIM = 0x738e, FAINT = 0x4208,
       ACCENT = 0x07ff, RED = 0xf9a6, AMBER = 0xfd20, GREEN = 0x37e6 };
enum { HOLD_EDIT = 1, HOLD_GLO = 2, HOLD_GEN = 4 };
/* Encoders as FM1 Open numbers them: SELECT right of the MASTER pot,
 * PRESETS under MASTER, ALGORITHM under SELECT, KNOB 1-4 right of the
 * screen above the area buttons. */
enum { ENC_SELECT = 0, ENC_ALGORITHM = 1, ENC_KNOB1 = 2, ENC_PRESETS = 6 };
/* Synth areas: the sound pages, then the arpeggiator. */
enum { PAGE_ARP = UI_PAGES, SYNTH_PAGES };
enum { PARAM_ARP = 0xe0 };
enum { HEADER_H = 31, GRID_X = 28, GRID_Y = 34, CELL = 12, ACC_Y = GRID_Y + UI_PARTS * CELL + 2, FOOT_Y = 194 };
enum { ROLL_Y = 52, ROLL_H = 118 };

static const uint8_t white_keys[UI_WHITE] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t black_keys[UI_BLACK] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
/* The BEAT instruments in the order of the black keys and of the rows: the
 * low and high tom (conga) are gone (docs/adr/0028). */
static const uint8_t ui_parts[UI_PARTS] = {D8_BD, D8_SD, D8_RS, D8_CP, D8_CB, D8_CY, D8_OH, D8_CH, D8_ZP, D8_PU};
static const uint8_t area_buttons[EL_AREAS] = {BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO};
static const char *const area_names[EL_AREAS] = {"BEAT", "RHYTHM", "STRINGS", "BASS"};
static const char *const area_tabs[EL_AREAS] = {"BEAT", "RHYT", "STRG", "BASS"};
static const uint16_t area_color[EL_AREAS] = {0xfb44, 0xfee0, 0xb4bf, 0x3f3b};
static const uint16_t part_color[DR_PARTS] = {
    0xf8a3, 0xfc40, 0xfd8c, 0xfd8c, 0xfd8c, 0x5e7f, 0x5e7f, 0x5e7f, 0x87f0, 0xffff};
/* Sound pages of the synth areas (E3-E6). */
static const char *const synth_page_names[SYNTH_PAGES] = {"FILTER", "ENVELOPE", "OSC", "MOD", "FX", "ARP"};
static const uint8_t arp_page[4] = {ARP_MODE, ARP_RATE, ARP_OCTAVES, ARP_GATE};
static const uint8_t synth_pages[SYN_ENGINES][UI_PAGES][4] = {
#if EL_SYNTH_JX   /* JX-8P (docs/adr/0039): pages as the JP-6's, its own knobs */
    {{JX_CUTOFF, JX_RESO, JX_VCF_ENV, JX_VCF_LFO}, {JX_E2_ATTACK, JX_E2_DECAY, JX_E2_SUSTAIN, JX_E2_RELEASE},
     {JX_DCO1_WAVE, JX_DCO2_WAVE, JX_DCO2_XMOD, JX_MIX_DCO2}, {JX_LFO_RATE, JX_DCO1_LFO, JX_PORTA_TIME, JX_E1_DECAY},
     {JX_CHORUS, JX_DELAY_SEND, JX_REVERB_SEND, JX_VOLUME}},
#else
    {{MP_CUTOFF, MP_RESO, MP_VCF_ENV, MP_VCF_LFO}, {MP_T1, MP_T2, MP_L3, MP_T4},
     {MP_SAW, MP_PULSE, MP_SUB_LEVEL, MP_DCO_ENV}, {MP_LFO_RATE, MP_DCO_LFO, MP_PORTA_TIME, MP_PULSE_DETUNE},
     {MP_CHORUS, MP_DELAY_SEND, MP_REVERB_SEND, MP_VOLUME}},
#endif
    {{JP_CUTOFF, JP_RESO, JP_VCF_ENV, JP_VCF_LFO}, {JP_ENV2_A, JP_ENV2_D, JP_ENV2_S, JP_ENV2_R},
     {JP_MIX, JP_XMOD, JP_PWM_DEPTH, JP_VCO2_FINE}, {JP_LFO_RATE, JP_VCO_LFO, JP_PORTA_TIME, JP_ENV1_D},
     {JP_CHORUS, JP_DELAY_SEND, JP_REVERB_SEND, JP_VOLUME}}};
static const char *const note_names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

/* Each area's keyboard octave at the start (OCT -/+ light up away from it). */
static const int8_t home_octave[EL_AREAS] = {0, 0, -1, -2};

static int key_white(unsigned key)
{
    for (unsigned i = 0; i < UI_WHITE; ++i) if (white_keys[i] == key) return (int)i;
    return -1;
}

static int key_black(unsigned key)
{
    for (unsigned i = 0; i < UI_BLACK; ++i) if (black_keys[i] == key) return (int)i;
    return -1;
}

#ifndef EL_VERSION
#define EL_VERSION "DEV"                /* the device build sets it from VERSION (tools/build_platform.py, ADR 0035) */
#endif
static void notice(el_ui_t *ui, const char *text)
{
    ui->notice = text;
    ui->notice_until = ui->now + 1500u;
    ++ui->notice_id;
}

static void note_name(char *out, size_t size, int note)
{
    el_snprintf(out, size, "%s%d", note_names[note % 12], note / 12 - 1);
}

void el_ui_init(el_ui_t *ui, el_engine_t *engine)
{
    memset(ui, 0, sizeof *ui);
    ui->engine = engine;
    ui->follow = 1;
    ui->load = -1;
    ui->rec_key = ui->rec_note = 0xff;
    ui->prep_pending = 1;
    for (unsigned a = 0; a < EL_AREAS; ++a) ui->octave[a] = home_octave[a];
    for (unsigned a = 0; a < EL_AREAS; ++a) ui->gen_density[a] = 64;
    ui->gen_style[EL_AREA_BEAT] = 6;   /* ROTHER */
    ui->gen_style[EL_AREA_RHYTHM] = 2;
    ui->gen_style[EL_AREA_STRINGS] = 1;
    ui->gen_style[EL_AREA_BASS] = 1;
    memset(ui->key_note, 0xff, sizeof ui->key_note);
    ui->dirty = (uint32_t)((1ull << GFX_BANDS) - 1u);
    for (unsigned i = 0; i < 4; ++i) ui->sig[i] = 0xffffffffu;
    ui->intro = EL_ANIM && !engine->option[EL_OPT_ANIM_OFF];   /* (the store has loaded the options before) */
}

static st_track_t *track_of(el_ui_t *ui) { return &ui->engine->track[ui->area - 1u]; }
static int synth_area(const el_ui_t *ui) { return !ui->overview && ui->area != EL_AREA_BEAT; }
static int in_editor(const el_ui_t *ui) { return ui->editor && synth_area(ui); }

/* Editor position, kept inside the sections and pages of the engine. */
static void ed_position(el_ui_t *ui, unsigned *section, unsigned *page)
{
    unsigned engine = track_of(ui)->part.engine, n = ed_sections(engine);
    if (ui->ed_section[ui->area] >= n) ui->ed_section[ui->area] = (uint8_t)(n - 1u);
    unsigned pages = ed_pages(ed_section(engine, ui->ed_section[ui->area]));
    if (ui->ed_page[ui->area] >= pages) ui->ed_page[ui->area] = (uint8_t)(pages - 1u);
    *section = ui->ed_section[ui->area];
    *page = ui->ed_page[ui->area];
}

/* ---- parameters behind E3-E6 ------------------------------------------- */

typedef struct { const char *name; int value, max; const char *text; uint16_t color; } knob_t;

/* LFO SYNC on: the LFO RATE knob sets and shows the note value (LFO DIV),
 * as in the apps. */
static unsigned synced_rate(const syn_part_t *part, unsigned param)
{
    int jp = part->engine == SYN_JP6;
    if (param != (jp ? JP_LFO_RATE : SYN_A_LFO_RATE) || !syn_values(part)[jp ? JP_LFO_SYNC : SYN_A_LFO_SYNC]) return param;
    return jp ? JP_LFO_DIV : SYN_A_LFO_DIV;
}

static int raw_value(el_ui_t *ui, unsigned slot, unsigned *param_out)
{
    el_engine_t *e = ui->engine;
    unsigned param;
    int value;
    if (ui->overview && (ui->hold & HOLD_EDIT)) {
        param = 300u + slot;                     /* distortion sends per area */
        value = e->fx.v[FX_DIST_SEND_BEAT + slot];
    } else if (ui->overview) {
        param = (ui->hold & HOLD_GLO) ? 100u + slot : 200u + slot;
        if (param >= 200u) value = slot == 0 ? e->drums.level_value : e->track[slot - 1u].level_value;
        else value = e->fx.v[slot == 0 ? FX_DELAY_DIV : slot == 1 ? FX_DELAY_FB : slot == 2 ? FX_REVERB_SIZE : FX_REVERB_DECAY];
    } else if (ui->area == EL_AREA_BEAT) {
        param = ui->page[0] * 4u + slot;
        value = tr808_get(&e->drums.kit, ui->part, (int)param);
        param |= (unsigned)ui->part << 4;
    } else if (in_editor(ui)) {
        const syn_part_t *part = &track_of(ui)->part;
        unsigned section, page;
        ed_position(ui, &section, &page);
        param = ed_param(part->engine, section, page, slot);
        if (param != ED_NONE) param = synced_rate(part, param);
        value = param == ED_NONE ? 0 : syn_values(part)[param];
    } else if (ui->page[ui->area] == PAGE_ARP) {
        param = PARAM_ARP + arp_page[slot];
        value = track_of(ui)->arp.v[arp_page[slot]];
    } else {
        const syn_part_t *part = &track_of(ui)->part;
        param = synced_rate(part, synth_pages[part->engine][ui->page[ui->area]][slot]);
        value = syn_values(part)[param];
    }
    *param_out = param;
    uint16_t key = (uint16_t)((ui->overview ? 4u : ui->area) << 8 | (param & 0xffu));
    if (ui->shadow_param[slot] == key && ui->now - ui->shadow_time[slot] < 150u) value = ui->shadow_value[slot];
    return value;
}

static knob_t knob(el_ui_t *ui, unsigned slot)
{
    knob_t k = {0, 0, 0, 0, TEXT};
    unsigned param;
    k.value = raw_value(ui, slot, &param);
    if (ui->overview && (ui->hold & HOLD_EDIT)) {
        static const char *const send_names[4] = {"DST BEAT", "DST RHYT", "DST STRG", "DST BASS"};
        k.name = send_names[slot];
        k.max = 127;
        k.color = area_color[slot];
        if (!ui->engine->fx.v[FX_DIST_MODE]) { k.text = "OFF"; k.color = FAINT; }   /* no type: no send */
    } else if (ui->overview) {
        static const char *const fx_names[4] = {"DLY TIME", "FEEDBACK", "REV SIZE", "DECAY"};
        k.name = (ui->hold & HOLD_GLO) ? fx_names[slot] : area_tabs[slot];
        k.max = (ui->hold & HOLD_GLO) && slot == 0 ? 11 : 127;
        if ((ui->hold & HOLD_GLO) && slot == 0) k.text = fx_delay_division_name(k.value);
        k.color = (ui->hold & HOLD_GLO) ? ACCENT : area_color[slot];
    } else if (ui->area == EL_AREA_BEAT) {
        const fm1_param_t *d = tr808_param(ui->part, (int)(param & 15u));
        if (!d) return k;
        k.name = d->name;
        k.max = d->max;
        if (d->names) k.text = d->names[el_clampi(k.value, 0, d->max)];
        k.color = part_color[ui->part];
    } else if (in_editor(ui) && param == ED_NONE) {
        return k;
    } else if (!in_editor(ui) && param >= PARAM_ARP && param < PARAM_ARP + ARP_PARAMS) {
        static const char *const octaves[4] = {"1 OCT", "2 OCT", "3 OCT", "4 OCT"};
        unsigned a = param - PARAM_ARP;
        static const char *const names[ARP_PARAMS] = {"ARP", "MODE", "RATE", "OCTAVES", "GATE", "HOLD"};
        k.name = names[a];
        k.max = arp_param_max(a);
        k.text = a == ARP_MODE ? arp_mode_names[k.value % ARP_MODES] : a == ARP_RATE ? arp_rate_names[k.value % ARP_RATES] :
                 a == ARP_OCTAVES ? octaves[k.value & 3] : 0;
        k.color = area_color[ui->area];
    } else {
        unsigned engine = track_of(ui)->part.engine;
        k.name = syn_param_name(engine, param);
        /* The rate knob in sync mode: called RATE, showing the note value. */
        int jp = engine == SYN_JP6;
        if (param == (jp ? JP_LFO_DIV : SYN_A_LFO_DIV) && syn_values(&track_of(ui)->part)[jp ? JP_LFO_SYNC : SYN_A_LFO_SYNC])
            k.name = syn_param_name(engine, jp ? JP_LFO_RATE : SYN_A_LFO_RATE);
        k.max = syn_param_max(engine, param);
        k.text = syn_param_value_name(engine, param, k.value);
        k.color = area_color[ui->area];
    }
    return k;
}

static void knob_turned(el_ui_t *ui, unsigned i);
static void edit_knob(el_ui_t *ui, unsigned slot, int delta)
{
    el_engine_t *e = ui->engine;
    unsigned param;
    if (!delta) return;
    knob_t k = knob(ui, slot);
    if (!k.name) return;
    /* The distortion sends: with the type OFF nothing comes back, so nothing can be sent (docs/adr/0031). */
    if (ui->overview && (ui->hold & HOLD_EDIT) && !e->fx.v[FX_DIST_MODE]) {
        notice(ui, "DISTORTION OFF: PICK A TYPE (PRESETS)");
        return;
    }
    /* Many values (filters, levels, most sound knobs): faster the faster the
     * knob turns, a slow turn still one at a time. Few values (types,
     * switches, up to 16): one per detent. */
    int step = delta;
    if (k.max > 16) {
        uint32_t gap = ui->now - ui->knob_at[slot];   /* ms since the last detent */
        int a = delta < 0 ? -delta : delta;
        int mult = a >= 3 ? 3 : a == 2 ? 2 : gap < 40u ? 3 : gap < 90u ? 2 : 1;
        if (k.max > 64 && mult > 1) ++mult;           /* 0..127: up to four */
        step = delta * mult;
    }
    knob_turned(ui, slot);
    int value = raw_value(ui, slot, &param) + step, r;
    value = el_clampi(value, param == PARAM_ARP + ARP_GATE ? 5 : 0, k.max);
    if (ui->overview && param >= 300u) {
        r = el_post(e, EL_CMD_FX, (uint8_t)(FX_DIST_SEND_BEAT + slot), (int16_t)value);
    } else if (ui->overview) {
        if (param >= 200u)
            r = slot == 0 ? dr_post(&e->drums, DR_CMD_LEVEL, 0, 0, 0, (int16_t)value)
                          : el_post3(e, EL_CMD_TRACK_LEVEL, (uint8_t)(slot - 1u), 0, 0, (int16_t)value);
        else
            r = el_post(e, EL_CMD_FX, (uint8_t)(slot == 0 ? FX_DELAY_DIV : slot == 1 ? FX_DELAY_FB : slot == 2 ? FX_REVERB_SIZE : FX_REVERB_DECAY),
                        (int16_t)value);
    } else if (ui->area == EL_AREA_BEAT) {
        r = dr_post(&e->drums, DR_CMD_PARAM, ui->part, (uint8_t)(param & 15u), 0, (int16_t)value);
    } else if (!in_editor(ui) && param >= PARAM_ARP) {
        r = el_post3(e, EL_CMD_TRACK_ARP, (uint8_t)(ui->area - 1u), (uint8_t)(param - PARAM_ARP), 0, (int16_t)value);
    } else {
        r = el_post3(e, EL_CMD_TRACK_PARAM, (uint8_t)(ui->area - 1u), (uint8_t)param, 0, (int16_t)value);
    }
    if (r == 0) {
        ui->shadow_param[slot] = (uint16_t)((ui->overview ? 4u : ui->area) << 8 | (param & 0xffu));
        ui->shadow_value[slot] = (int16_t)value;
        ui->shadow_time[slot] = ui->now;
    }
}

/* ---- input ------------------------------------------------------------------ */

static unsigned hold_mask(uint32_t buttons)
{
    return ((buttons & BIT(BTN_EDIT)) ? HOLD_EDIT : 0) | ((buttons & BIT(BTN_GLO)) ? HOLD_GLO : 0) |
           ((buttons & BIT(BTN_ARP)) ? HOLD_GEN : 0);
}

static int area_muted(const el_ui_t *ui, unsigned area)
{
    return area == EL_AREA_BEAT ? ui->engine->drums.muted : ui->engine->track[area - 1u].muted;
}

static void set_area_mute(el_ui_t *ui, unsigned area, int on)
{
    if (area == EL_AREA_BEAT) dr_post(&ui->engine->drums, DR_CMD_AREA_MUTE, 0, (uint8_t)on, 0, 0);
    else el_post3(ui->engine, EL_CMD_TRACK_MUTE, (uint8_t)(area - 1u), (uint8_t)on, 0, 0);
}

static void keep_later(el_ui_t *ui)
{
    ui->autosave = 1;
    ui->autosave_at = ui->now + 2000u;
}

static void generate(el_ui_t *ui, unsigned key)
{
    el_engine_t *e = ui->engine;
    dr_machine_t *m = &e->drums;
    uint32_t seed = ui->now * 2654435761u + key * 40503u + 1u;
    if (ui->area == EL_AREA_BEAT) {
        dr_pattern_t g;
        const dr_pattern_t *p = &m->pattern[m->current];
        dr_generate(&g, ui->gen_style[0], ui->gen_density[0], seed, ui->gen_keep ? p : NULL);
        g.length = p->length;
        if (dr_post_pattern(m, m->current, &g, 0) == 0) { notice(ui, "NEW BEAT"); keep_later(ui); }
        return;
    }
    st_track_t *t = track_of(ui);
    st_pattern_t g;
    /* Strings follow the chord family of the groove's style. */
    unsigned harmony = dr_styles[m->pattern[m->current].style % DR_STYLES].harmony;
    st_generate(&g, ui->area, ui->gen_style[ui->area], ui->gen_density[ui->area], seed, t->pattern[t->current].length, harmony);
    /* Keep the key of the pattern: move the new part to the old root. */
    const st_pattern_t *old = &t->pattern[t->current];
    for (unsigned i = 0; i < old->length; ++i)
        if (old->step[i].flags & ST_ON) {
            int shift = ((int)old->step[i].note - (int)g.step[0].note) % 12;
            if (shift > 6) shift -= 12;
            if (shift < -6) shift += 12;
            for (unsigned s = 0; s < ST_STEPS; ++s) g.step[s].note = (uint8_t)el_clampi(g.step[s].note + shift, 0, 127);
            break;
        }
    if (el_load_pattern(e, ui->area - 1u, t->current, &g) == 0) { notice(ui, "NEW PART"); keep_later(ui); }
}

/* Slot an area plays now, and the one it switches to. */
static unsigned area_slot(const el_ui_t *ui, unsigned a, int next)
{
    const el_engine_t *e = ui->engine;
    if (a == EL_AREA_BEAT) return next ? e->drums.next : e->drums.current;
    return next ? e->track[a - 1u].next : e->track[a - 1u].current;
}

static const char *const punch_names[EL_PUNCHES] = {"STUTTER", "REVERB THROW", "TAPE STOP", "REPEAT",
                                                    "DELAY", "BITCRUSH", "PHASER"};

/* "REPEAT 1/8": the punch-in and what its white key set. */
static void punch_notice(el_ui_t *ui, unsigned n, unsigned v)
{
    static char text[24];   /* the notice keeps the pointer */
    const char *value = el_punch_value_name(n, v);
    if (value) el_snprintf(text, sizeof text, "%s %s", punch_names[n], value);
    else el_snprintf(text, sizeof text, "%s", punch_names[n]);
    notice(ui, text);
}

static void select_slot(el_ui_t *ui, unsigned a, unsigned slot)
{
    if (slot >= DR_PATTERNS) return;
    if (a == EL_AREA_BEAT) dr_post(&ui->engine->drums, DR_CMD_SELECT, (uint8_t)slot, 0, 0, 0);
    else el_post3(ui->engine, EL_CMD_TRACK_SELECT, (uint8_t)(a - 1u), (uint8_t)slot, 0, 0);
}

/* Pattern chain (S16) of an area: links (0 none) and its slots. */
static unsigned area_chain(const el_ui_t *ui, unsigned a, const uint8_t **slots, unsigned *at)
{
    const el_engine_t *e = ui->engine;
    if (a == EL_AREA_BEAT) { *slots = e->drums.chain; *at = e->drums.chain_pos; return e->drums.chain_len; }
    const st_track_t *t = &e->track[a - 1u];
    *slots = t->chain; *at = t->chain_pos;
    return t->chain_len;
}

static int slot_empty(const el_ui_t *ui, unsigned a, unsigned slot)
{
    const el_engine_t *e = ui->engine;
    if (a != EL_AREA_BEAT) return st_pattern_empty(&e->track[a - 1u].pattern[slot]);
    for (unsigned part = 0; part < DR_PARTS; ++part) if (e->drums.pattern[slot].hit[part]) return 0;
    return 1;
}

static void post_chain(el_ui_t *ui, unsigned a, unsigned links, const uint8_t *slots)
{
    unsigned packed = 0;
    for (unsigned i = 0; i < links; ++i) packed |= (slots[i] & 3u) << (2u * i);
    if (a == EL_AREA_BEAT) dr_post(&ui->engine->drums, DR_CMD_CHAIN, 0, (uint8_t)links, 0, (int16_t)packed);
    else el_post3(ui->engine, EL_CMD_TRACK_CHAIN, (uint8_t)(a - 1u), (uint8_t)links, 0, (int16_t)packed);
}

/* HOME, a slot key (S16). Alone: that slot plays, a chain ends. While
 * another slot of the bank is held: the slot joins the chain (the held one
 * first, up to four links, repeats allowed); an empty one gets the held
 * slot's pattern and sound first. */
static void home_slot_key(el_ui_t *ui, unsigned a, unsigned slot)
{
    if (!ui->chain_key[a]) {
        const uint8_t *slots; unsigned at;
        ui->chain_key[a] = (uint8_t)(slot + 1u);
        ui->chain_count[a] = 0;
        if (area_chain(ui, a, &slots, &at)) post_chain(ui, a, 0, slots);
        select_slot(ui, a, slot);
        return;
    }
    unsigned held = ui->chain_key[a] - 1u;
    uint8_t *build = ui->chain_build[a];
    if (!ui->chain_count[a]) { build[0] = (uint8_t)held; ui->chain_count[a] = 1; }
    if (ui->chain_count[a] >= DR_CHAIN) { notice(ui, "CHAIN FULL: 4 PATTERNS"); return; }
    int copied = slot != held && slot_empty(ui, a, slot) && !slot_empty(ui, a, held);
    if (copied) {
        if (a == EL_AREA_BEAT) dr_post(&ui->engine->drums, DR_CMD_COPY, (uint8_t)held, (uint8_t)slot, 0, 0);
        else el_post3(ui->engine, EL_CMD_TRACK_COPY, (uint8_t)(a - 1u), (uint8_t)held, (uint8_t)slot, 0);
    }
    build[ui->chain_count[a]++] = (uint8_t)slot;
    post_chain(ui, a, ui->chain_count[a], build);
    char text[40];
    unsigned n = (unsigned)el_snprintf(text, sizeof text, copied ? "%c COPIED TO %c, CHAIN " : "CHAIN ", 'A' + held, 'A' + slot);
    for (unsigned i = 0; i < ui->chain_count[a] && n + 2u < sizeof text; ++i) {
        if (i) text[n++] = '>';
        text[n++] = (char)('A' + build[i]);
    }
    text[n] = 0;
    notice(ui, text);
}

/* Variation of the pattern an area plays (amount from the generator's
 * second knob). */
static void vary(el_ui_t *ui, unsigned a, uint32_t seed, dr_pattern_t *drums, st_pattern_t *part)
{
    el_engine_t *e = ui->engine;
    unsigned amount = 24u + ui->gen_density[a] * 3u / 4u;
    /* A variation that changes nothing would look like a broken key: try
     * again with other dice (a short or empty pattern may stay as it is). */
    for (unsigned tries = 0; tries < 8; ++tries, seed = seed * 2654435761u + 1u) {
        if (a == EL_AREA_BEAT) {
            *drums = e->drums.pattern[e->drums.current];
            dr_vary(drums, amount, seed);
            if (memcmp(drums, &e->drums.pattern[e->drums.current], sizeof *drums)) return;
        } else {
            const st_track_t *t = &e->track[a - 1u];
            *part = t->pattern[t->current];
            st_vary(part, a, amount, seed);
            if (memcmp(part, &t->pattern[t->current], sizeof *part)) return;
        }
    }
}

/* Whole groove, every area in the slot it plays: a variation of each, or
 * all new in the generator's beat style. Posted by run_jobs over the next
 * passes. */
static void groove_job(el_ui_t *ui, int fresh)
{
    if (ui->job_stage) return;
    uint32_t seed = ui->now * 2654435761u + 40503u;
    if (fresh) {
        dr_generate(&ui->job_drums, ui->gen_style[EL_AREA_BEAT], 24u + ui->gen_density[EL_AREA_BEAT] / 4u, seed, NULL);
        el_generate_parts(&ui->job_drums, seed ^ 0x5bd1e995u, ui->job_parts);
    } else {
        for (unsigned a = 0; a < EL_AREAS; ++a)
            vary(ui, a, seed + 7919u * a, &ui->job_drums, a ? &ui->job_parts[a - 1u] : NULL);
    }
    for (unsigned a = 0; a < EL_AREAS; ++a) ui->job_slot[a] = (uint8_t)area_slot(ui, a, 0);
    ui->job_fresh = (uint8_t)fresh;
    ui->job_stage = 1;
}

static void run_jobs(el_ui_t *ui)
{
    el_engine_t *e = ui->engine;
    while (ui->job_stage) {
        unsigned st = ui->job_stage;
        int r = st == 1 ? dr_post_pattern(&e->drums, ui->job_slot[0], &ui->job_drums, !ui->job_fresh)
                        : el_load_pattern(e, st - 2u, ui->job_slot[st - 1u], &ui->job_parts[st - 2u]);
        if (r) break;   /* staging busy: next pass */
        if (++ui->job_stage > 1u + EL_TRACKS) {
            ui->job_stage = 0;
            notice(ui, ui->job_fresh ? "NEW GROOVE" : "GROOVE VARIED");
            keep_later(ui);
        }
    }
    /* (not while the groove plays: the flash erase would stop the sound for
     * ~50 ms a sector; it waits for STOP) */
    if (ui->autosave && !ui->job_stage && (int32_t)(ui->now - ui->autosave_at) >= 0 && !e->transport.running &&
        e->drums.staging_posted == e->drums.staging_taken && e->staged_posted == e->staged_taken) {
        ui->autosave = 0;
        if (ui->save && ui->save(e) != 0) notice(ui, "SAVE FAILED");
        ui->prep_pending = 1;
    }
    /* The next save's copy erased ahead, while the groove has stood still
     * for 1.5 s (the erase stops the sound ~150 ms; nothing plays then). */
    if (e->transport.running) ui->still_since = ui->now;
    if (ui->prepare && ui->prep_pending && !ui->autosave && !e->transport.running &&
        ui->now - ui->still_since >= 1500u) {
        ui->prep_pending = 0;
        ui->prepare();
    }
}

/* Generator keys need a second press: the first only asks. */
enum { ASK_NONE, ASK_VARY, ASK_NEW, ASK_BLANK };

static int confirmed(el_ui_t *ui, unsigned ask, const char *question)
{
    int again = ui->ask == ask && ui->ask_area == (ui->overview ? 4u : ui->area) && (int32_t)(ui->now - ui->ask_until) < 0;
    if (again) { ui->ask = ASK_NONE; return 1; }
    ui->ask = (uint8_t)ask;
    ui->ask_area = (uint8_t)(ui->overview ? 4u : ui->area);
    ui->ask_until = ui->now + 3000u;
    notice(ui, question);
    ui->notice_until = ui->ask_until;
    return 0;
}

static void release_keys(el_ui_t *ui, uint32_t released);
/* ARP held + white key 1: variation, key 2: new (in HOME for all areas). */
static void generator_key(el_ui_t *ui, unsigned key)
{
    int w = key_white(key);
    if (w == UI_WHITE - 1 && ui->overview) {
        /* S11: HOME, ARP + the last white key (twice): everything back to an empty start */
        if (!confirmed(ui, ASK_BLANK, "EMPTY START, ALL ERASED? KEY 16 AGAIN")) return;
        if (el_post(ui->engine, EL_CMD_BLANK, 0, (int16_t)(ui->now & 0x7fff)) == 0) {
            release_keys(ui, ~0u);
            ui->fill_edit = 0;
            notice(ui, "EMPTY START (SAVE KEEPS IT)");
        }
        return;
    }
    if (w != 0 && w != 1) { ui->ask = ASK_NONE; return; }
    int all = ui->overview;
    if (w == 0) {
        if (!confirmed(ui, ASK_VARY, all ? "VARY ALL AREAS? KEY 1 AGAIN" : "VARY THIS PATTERN? KEY 1 AGAIN")) return;
        if (all) { groove_job(ui, 0); return; }
        dr_pattern_t d;
        st_pattern_t p;
        vary(ui, ui->area, ui->now * 2654435761u + 977u, &d, &p);
        int r = ui->area == EL_AREA_BEAT ? dr_post_pattern(&ui->engine->drums, ui->engine->drums.current, &d, 1)
                                         : el_load_pattern(ui->engine, ui->area - 1u, track_of(ui)->current, &p);
        if (r == 0) { notice(ui, "VARIED"); keep_later(ui); } else notice(ui, "BUSY, TRY AGAIN");
        return;
    }
    if (!confirmed(ui, ASK_NEW, all ? "NEW GROOVE, ALL AREAS? KEY 2 AGAIN" : "NEW PATTERN? KEY 2 AGAIN")) return;
    if (all) groove_job(ui, 1);
    else generate(ui, key);
}

/* ---- sounds: factory ones, then the user slots ----------------------------- */

/* Names of the user slots, read once from Flash (and after each store). */
static void user_cache(el_ui_t *ui)
{
    if (ui->user_cached) return;
    ui->user_cached = 1;
    for (unsigned i = 0; i < EL_USER_SOUNDS; ++i) {
        el_sound_t s;
        ui->user_used[i] = 0;
        if (!ui->sound_get || ui->sound_get(i, &s) != 0 || !s.used) continue;
        memcpy(ui->user_name[i], s.name, sizeof ui->user_name[i]);
        ui->user_engine[i] = s.engine;
        ui->user_used[i] = 1;
    }
}

/* What the display shows for a sound id: factory name or "U05 NAME". */
static const char *sound_label(el_ui_t *ui, unsigned id)
{
    static char label[EL_SOUND_NAME + 6];
    if (id < EL_USER_SOUND) return syn_sound_name(id);
    user_cache(ui);
    unsigned slot = id - EL_USER_SOUND;
    el_snprintf(label, sizeof label, "U%02u %s", slot + 1u, slot < EL_USER_SOUNDS && ui->user_used[slot] ? ui->user_name[slot] : "?");
    return label;
}

static unsigned sound_engine_of(el_ui_t *ui, unsigned id)
{
    if (id < EL_USER_SOUND) return syn_sound_engine(id);
    user_cache(ui);
    return ui->user_engine[(id - EL_USER_SOUND) % EL_USER_SOUNDS];
}

static int load_sound_id(el_ui_t *ui, unsigned id)
{
    unsigned track = ui->area - 1u;
    if (id < EL_USER_SOUND) return el_load_preset(ui->engine, track, id);
    el_sound_t s;
    if (!ui->sound_get || ui->sound_get(id - EL_USER_SOUND, &s) != 0 || !s.used) return -1;
    return el_load_sound(ui->engine, track, id, s.engine, s.v);
}

/* One step through the sounds of the area. The user sounds come first, then
 * the factory sounds: the area's INIT+ start sound (N29), MKS-50, JP-6 and
 * the own ones. The sound a new area starts with is the first MKS-50 one, so
 * the user sounds are a click or two to the left (docs/adr/0026). User slots
 * hold sounds of every area. */
static int start_sound(unsigned i)
{
    const char *n = syn_sound_name(i);
    unsigned l = 0;
    while (n[l]) ++l;
    return l > 5 && n[0] == 'I' && n[1] == 'N' && n[2] == 'I' && n[3] == 'T' && n[l - 1] == '+';
}

/* The place of factory sound i in the browsing order (INIT+ first). */
static int sound_rank(unsigned i) { return start_sound(i) ? (int)i - 4096 : (int)i; }

/* The factory sound of the area next to rank r in direction dir, or -1. */
static int next_factory(const el_ui_t *ui, int r, int dir)
{
    int count = (int)syn_sound_count(), best = -1, best_rank = 0;
    for (int i = 0; i < count; ++i) {
        if (syn_sound_area((unsigned)i) != ui->area) continue;
        int k = sound_rank((unsigned)i);
        if (dir > 0 ? k > r && (best < 0 || k < best_rank) : k < r && (best < 0 || k > best_rank)) { best = i; best_rank = k; }
    }
    return best;
}

static unsigned next_sound(el_ui_t *ui, unsigned id, int dir)
{
    user_cache(ui);
    if (id < EL_USER_SOUND) {
        int i = next_factory(ui, sound_rank(id), dir);
        if (i >= 0) return (unsigned)i;
        if (dir < 0)
            for (int u = EL_USER_SOUNDS - 1; u >= 0; --u) if (ui->user_used[u]) return EL_USER_SOUND + (unsigned)u;
        return id;
    }
    for (int u = (int)(id - EL_USER_SOUND) + dir; u >= 0 && u < EL_USER_SOUNDS; u += dir)
        if (ui->user_used[u]) return EL_USER_SOUND + (unsigned)u;
    if (dir > 0) {
        int i = next_factory(ui, -1000000, 1);
        if (i >= 0) return (unsigned)i;
    }
    return id;
}

/* GLO + PRESETS: only the user sounds, round and round. From a factory
 * sound the first step lands on the first (right) or last (left) one. */
static unsigned next_user_sound(el_ui_t *ui, unsigned id, int dir)
{
    user_cache(ui);
    int n = 0, first = -1, last = -1, pos = -1;
    for (int u = 0; u < EL_USER_SOUNDS; ++u) {
        if (!ui->user_used[u]) continue;
        if (first < 0) first = u;
        last = u;
        ++n;
        if (id >= EL_USER_SOUND && (unsigned)u == id - EL_USER_SOUND) pos = u;
    }
    if (!n) return id;
    if (pos < 0) return EL_USER_SOUND + (unsigned)(dir > 0 ? first : last);
    for (int u = pos + dir; u >= 0 && u < EL_USER_SOUNDS; u += dir)
        if (ui->user_used[u]) return EL_USER_SOUND + (unsigned)u;
    return EL_USER_SOUND + (unsigned)(dir > 0 ? first : last);
}

/* PRESETS steps through the sounds; EDIT + PRESETS jumps to the other
 * engine's first factory sound. */
static void browse_preset(el_ui_t *ui, int delta, int other_engine, int user_only)
{
    st_track_t *t = track_of(ui);
    unsigned id = t->preset;
    int count = (int)syn_sound_count(), dir = delta > 0 ? 1 : -1, moves = delta > 0 ? delta : -delta;
    if (other_engine) {
        unsigned want = sound_engine_of(ui, id) == SYN_MKS ? SYN_JP6 : SYN_MKS;
        for (int i = 0; i < count; ++i)
            if (syn_sound_engine((unsigned)i) == want && syn_sound_area((unsigned)i) == ui->area) { id = (unsigned)i; break; }
        moves = 0;
    }
    while (moves--) {
        unsigned n = user_only ? next_user_sound(ui, id, dir) : next_sound(ui, id, dir);
        if (n == id) break;
        id = n;
    }
    if (id != t->preset && load_sound_id(ui, id) == 0 && other_engine)
        notice(ui, syn_engine_names[sound_engine_of(ui, id)]);
    /* where the own sounds would be, but none is stored yet: how to make one */
    if (id == t->preset && (user_only || (dir < 0 && id < EL_USER_SOUND))) {
        int any = 0;
        user_cache(ui);
        for (unsigned u = 0; u < EL_USER_SOUNDS; ++u) any |= ui->user_used[u];
        if (!any) notice(ui, "NO OWN SOUNDS YET: GLO + SAVE STORES THIS ONE");
    }
}

/* SAVE in the editor: pick a user slot (PRESETS or SELECT), name it (KNOB 1
 * cursor, KNOB 2 letter), SAVE again stores it; any other button cancels. */
static const char name_chars[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-#&/.+";

static void sound_save_start(el_ui_t *ui)
{
    const st_track_t *t = track_of(ui);
    user_cache(ui);
    unsigned slot = 0;
    if (t->preset >= EL_USER_SOUND) slot = (t->preset - EL_USER_SOUND) % EL_USER_SOUNDS;
    else while (slot + 1u < EL_USER_SOUNDS && ui->user_used[slot]) ++slot;
    const char *base = t->preset >= EL_USER_SOUND && ui->user_used[slot] ? ui->user_name[slot] : syn_sound_name(t->preset);
    memset(ui->sound_name, ' ', EL_SOUND_NAME);
    ui->sound_name[EL_SOUND_NAME] = 0;
    for (unsigned i = 0; i < EL_SOUND_NAME && base[i]; ++i) {
        char c = base[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        ui->sound_name[i] = strchr(name_chars, c) ? c : ' ';
    }
    ui->sound_slot = (uint8_t)slot;
    ui->name_cursor = 0;
    ui->sound_save = 1;
}

static void sound_save_store(el_ui_t *ui)
{
    st_track_t *t = track_of(ui);
    el_sound_t s;
    memset(&s, 0, sizeof s);
    memcpy(s.name, ui->sound_name, EL_SOUND_NAME);
    for (int i = EL_SOUND_NAME - 1; i >= 0 && s.name[i] == ' '; --i) s.name[i] = 0;   /* no trailing blanks */
    s.engine = t->part.engine;
    s.used = 1;
    memcpy(s.v, syn_values(&t->part), syn_value_count(s.engine));
    ui->sound_save = 0;
    if (!ui->sound_put || ui->sound_put(ui->sound_slot, &s) != 0) { notice(ui, "SOUND SAVE FAILED"); return; }
    ui->user_cached = 0;   /* names read again */
    load_sound_id(ui, EL_USER_SOUND + ui->sound_slot);   /* the area now shows the slot */
    {
        static char done[32];
        el_snprintf(done, sizeof done, "SOUND SAVED AS U%02u", ui->sound_slot + 1u);
        notice(ui, done);
    }
}

static void sound_save_edit(el_ui_t *ui, const int16_t *enc)
{
    int slot_turn = enc[0] + enc[6];
    if (slot_turn) ui->sound_slot = (uint8_t)el_clampi((int)ui->sound_slot + slot_turn, 0, EL_USER_SOUNDS - 1);
    if (enc[2]) ui->name_cursor = (uint8_t)el_clampi((int)ui->name_cursor + enc[2], 0, EL_SOUND_NAME - 1);
    if (enc[3]) {
        int n = (int)sizeof name_chars - 1;
        const char *at = strchr(name_chars, ui->sound_name[ui->name_cursor]);
        int i = at ? (int)(at - name_chars) : 0;
        i = ((i + enc[3]) % n + n) % n;
        ui->sound_name[ui->name_cursor] = name_chars[i];
    }
}

/* Black key -> drum part. 11 keys for 12 parts: BD .. ZAP on the black
 * keys, SEQ in BEAT switches to the second layer with PULSE on key 1. */
/* ---- step conditions (docs/adr/0025): hold a step, turn PRESETS ----------- */

static const char *const cond_names[EL_CONDS] = {"1:1", "1:2", "2:2", "1:4", "2:4", "3:4", "4:4"};

/* A step key goes down: a silent step sounds at once; a sounding one goes
 * off when its key is let go, unless an encoder turned meanwhile. */
static void step_hold(el_ui_t *ui, unsigned key, unsigned step, unsigned part, int on, unsigned cond, unsigned prob)
{
    ui->sh_prob = (uint8_t)(on ? prob : 0u);
    ui->sh_show_prob = ui->sh_prob && !(on ? cond : 0u);
    ui->sh_at = ui->now;
    ui->sh_key = (uint8_t)(key + 1u);
    ui->sh_area = ui->area;
    ui->sh_step = (uint8_t)step;
    ui->sh_part = (uint8_t)part;
    ui->sh_cond = (uint8_t)(on ? cond : 0u);
    ui->sh_used = 0;
    ui->sh_remove = (uint8_t)(on != 0);
    ui->sh_lock = 0;
    ui->sh_pitch = 0;
    ui->sh_vol = 0;
}

/* A pitch lock for the panel: +3, -12, 0. */
static void pitch_text(char *out, size_t size, int semitones)
{
    if (semitones) el_snprintf(out, size, "%+d", semitones);
    else el_snprintf(out, size, "0");
}

/* A drum step is held: KNOB 1 and 2 are its pitch and velocity, the footer says so. */
static int lock_knobs(const el_ui_t *ui)
{
    return ui->sh_key && ui->sh_area == EL_AREA_BEAT && !ui->overview && !ui->options;
}

/* Hear the held drum step as it is now (after its pitch or level changed). */
static void step_audition(el_ui_t *ui)
{
    dr_machine_t *m = &ui->engine->drums;
    unsigned velocity = ui->sh_vol ? (unsigned)(dr_vol_velocity(ui->sh_vol) * 127.0f + 0.5f) : (m->pattern[m->current].accent >> ui->sh_step) & 1u ? 127u : 84u;
    dr_post(m, DR_CMD_HIT, ui->sh_part, (uint8_t)velocity, 0, (int16_t)ui->sh_pitch);
}

/* The held step: PRESETS sets its passes (1:1, 1:2 .. 4:4), ALGORITHM its
 * chance (100 .. 10 %, left rarer); the big readout shows the one turned
 * last. On a drum step also KNOB 1 sets its pitch (semitones, the tuned
 * instruments only) and KNOB 2 its velocity (7 steps, one per turn;
 * docs/adr/0028); both are used up here. Other encoders keep their jobs; any turn keeps the
 * step. Returns what is left of PRESETS; *algo is used up likewise. */
static uint32_t m_acc_of(const el_ui_t *ui)
{
    const dr_machine_t *m = &ui->engine->drums;
    return m->pattern[m->current].accent;
}

static int step_hold_encoders(el_ui_t *ui, int16_t *enc, int presets, int *algo)
{
    if (!ui->sh_key) return presets;
    for (unsigned i = 0; i < UI_ENCODERS; ++i) if (enc[i]) ui->sh_used = 1;
    el_engine_t *e = ui->engine;
    int beat = ui->sh_area == EL_AREA_BEAT;
    uint8_t track = (uint8_t)(ui->sh_area - 1u);
    if (beat && enc[ENC_KNOB1]) knob_turned(ui, 0);
    if (beat && enc[ENC_KNOB1 + 1]) knob_turned(ui, 1);
    if (beat && enc[ENC_KNOB1]) {
        if (dr_pitch_slot(ui->sh_part) >= 0) {
            int semis = el_clampi(ui->sh_pitch + enc[ENC_KNOB1], -12, 12);
            if (dr_post(&e->drums, DR_CMD_PITCH, ui->sh_part, ui->sh_step, 0, (int16_t)semis) == 0) {
                ui->sh_pitch = (int8_t)semis;
                step_audition(ui);
            }
        }
        ui->sh_lock = 1;
        enc[ENC_KNOB1] = 0;
    }
    if (beat && enc[ENC_KNOB1 + 1]) {
        /* from what the step plays now (not locked: its accent's level, 7, or the
         * normal one, 5): left quieter, right louder */
        int from = ui->sh_vol ? (int)ui->sh_vol : (((m_acc_of(ui) >> ui->sh_step) & 1u) ? 7 : 5);
        int level = el_clampi(from + (enc[ENC_KNOB1 + 1] > 0 ? 1 : -1), 1, 7);
        if (dr_post(&e->drums, DR_CMD_VOL, ui->sh_part, ui->sh_step, 0, (int16_t)level) == 0) {
            ui->sh_vol = (uint8_t)level;
            step_audition(ui);
        }
        ui->sh_lock = 2;
        enc[ENC_KNOB1 + 1] = 0;
    }
    if (*algo) {
        unsigned prob = (unsigned)el_clampi((int)ui->sh_prob - *algo, 0, EL_PROBS - 1);   /* a detent: 10 % */
        int r = beat ? dr_post(&e->drums, DR_CMD_PROB, ui->sh_part, ui->sh_step, 0, (int16_t)prob)
                     : el_post3(e, EL_CMD_STEP_PROB, track, ui->sh_step, 0, (int16_t)prob);
        if (r == 0) ui->sh_prob = (uint8_t)prob;
        ui->sh_show_prob = 1;
        ui->sh_lock = 0;
        *algo = 0;
    }
    if (presets) {
        unsigned cond = (unsigned)el_clampi((int)ui->sh_cond + presets, 0, EL_CONDS - 1);
        int r = beat ? dr_post(&e->drums, DR_CMD_COND, ui->sh_part, ui->sh_step, 0, (int16_t)cond)
                     : el_post3(e, EL_CMD_STEP_COND, track, ui->sh_step, 0, (int16_t)cond);
        if (r == 0) ui->sh_cond = (uint8_t)cond;
        ui->sh_show_prob = 0;
        ui->sh_lock = 0;
    }
    return 0;
}

static void step_hold_release(el_ui_t *ui, uint32_t keys)
{
    if (!ui->sh_key || (keys & BIT(ui->sh_key - 1u))) return;
    if (ui->sh_remove && !ui->sh_used) {
        el_engine_t *e = ui->engine;
        if (ui->sh_area == EL_AREA_BEAT) dr_post(&e->drums, DR_CMD_TOGGLE, ui->sh_part, ui->sh_step, 0, 0);
        else el_post3(e, EL_CMD_STEP_TOGGLE, (uint8_t)(ui->sh_area - 1u), ui->sh_step, 0, 0);
    }
    ui->sh_key = 0;
}

static int beat_part(const el_ui_t *ui, int black)
{
    (void)ui;
    return black >= 0 && black < UI_PARTS ? ui_parts[black] : -1;
}

/* Row of a part in the list of instruments (0 if it is not in it). */
static unsigned part_row(unsigned part)
{
    for (unsigned i = 0; i < UI_PARTS; ++i) if (ui_parts[i] == part) return i;
    return 0;
}

static void keys_beat(el_ui_t *ui, unsigned key, unsigned hold)
{
    dr_machine_t *m = &ui->engine->drums;
    const dr_pattern_t *p = &m->pattern[m->current];
    int part = beat_part(ui, key_black(key)), step = key_white(key);
    if (key_black(key) == UI_PARTS && !(hold & (HOLD_GLO | HOLD_EDIT))) {
        /* the black key after the instruments: the accent row, as if an instrument */
        ui->acc_lane = 1;
        notice(ui, "ACCENT: STEP KEYS SET ACCENTS");
        return;
    }
    if (part >= 0) ui->acc_lane = 0;
    if (part >= 0) {
        if ((hold & HOLD_GLO) || (ui->mute_mode && !(hold & HOLD_EDIT))) dr_post(m, DR_CMD_MUTE, (uint8_t)part, !(m->mute & BIT(part)), 0, 0);
        else if (hold & HOLD_EDIT) { dr_post(m, DR_CMD_CLEAR_PART, (uint8_t)part, 0, 0, 0); notice(ui, "PART CLEARED"); }
        else {
            if (ui->part != part) ui->page[0] = 0;
            ui->part = (uint8_t)part;
            /* the preview (OCT+, N2): off, the key only picks the part; while recording it records without a sound */
            if (!ui->preview_off) dr_post(m, DR_CMD_HIT, (uint8_t)part, 100, 1, 0);
            else if (m->recording) dr_post(m, DR_CMD_HIT, (uint8_t)part, 100, 2, 0);
        }
        return;
    }
    if (ui->fill_edit && step >= 0) {   /* the fill's bar (N12): EDIT accent, GLO roll */
        if ((hold & HOLD_EDIT) || (ui->acc_lane && !(hold & HOLD_GLO))) dr_post(m, DR_CMD_FILL_ACCENT, 0, (uint8_t)step, 0, 0);
        else if (hold & HOLD_GLO) dr_post(m, DR_CMD_FILL_ROLL, ui->part, (uint8_t)step, 0, 0);
        else dr_post(m, DR_CMD_FILL_TOGGLE, ui->part, (uint8_t)step, 0, 0);
        return;
    }
    unsigned s = (unsigned)step + ui->step_page[0] * 16u;
    if (s >= p->length) return;
    if ((hold & HOLD_EDIT) || (ui->acc_lane && !(hold & HOLD_GLO))) dr_post(m, DR_CMD_ACCENT, 0, (uint8_t)s, 0, 0);
    else if (hold & HOLD_GLO) dr_post(m, DR_CMD_ROLL, ui->part, (uint8_t)s, 0, 0);
    else {
        int on = (p->hit[ui->part] >> s) & 1u;
        step_hold(ui, key, s, ui->part, on, dr_cond(m, m->current, ui->part, s), dr_prob(m, m->current, ui->part, s));
        if (on) {
            ui->sh_pitch = (int8_t)dr_pitch(m, m->current, ui->part, s);
            ui->sh_vol = (uint8_t)dr_vol(m, m->current, ui->part, s);
        }
        if (!on) dr_post(m, DR_CMD_TOGGLE, ui->part, (uint8_t)s, 0, 0);
    }
}

/* Step record while stopped, as on the SH-101 and the KeyStep: every key
 * writes the next step and the sequence ends after it; a key pressed while
 * the one before is still held ties the two (legato / slide). The last key
 * of the keyboard writes a rest, GLO + key holds the note before for one
 * more step. The
 * first key after REC starts a new sequence. */
/* REC mode of the area (GLO + REC): step by step like the SH-101, or live. */
/* The areas whose keys can play chords (GLO + white key 1-9). */
static int chord_area(const el_ui_t *ui)
{
    return ui->area == EL_AREA_STRINGS || ui->area == EL_AREA_RHYTHM;
}

static int rec_step_mode(const el_ui_t *ui)
{
    return synth_area(ui) && (ui->engine->option[EL_OPT_REC_STEP] >> (ui->area - 1u)) & 1u;
}

/* The live loop takes this area's live takes (docs/adr/0058): a synth area in LIVE mode. */
static int loop_area(const el_ui_t *ui)
{
    return EL_LIVE_LOOP && synth_area(ui) && !rec_step_mode(ui);
}
static int loop_overlay(const el_ui_t *ui);
static int loop_busy(const el_ui_t *ui) { return EL_LIVE_LOOP && ui->area != EL_AREA_BEAT && el_live_busy(ui->area - 1u); }

static void step_record(el_ui_t *ui, unsigned key, int note, unsigned hold)
{
    el_engine_t *e = ui->engine;
    st_track_t *t = track_of(ui);
    uint8_t track = (uint8_t)(ui->area - 1u);
    unsigned step = ui->rec_fresh ? 0u : ui->cursor[ui->area];
    int written = el_clampi(note - t->transpose, 0, 127);   /* plays back as played (N27) */
    if (step >= ST_STEPS) { notice(ui, "32 STEPS: REC TO FINISH"); return; }
    if (ui->rec_fresh) { el_post3(e, EL_CMD_TRACK_CLEAR, track, 0, 0, 0); ui->rec_fresh = 0; }
    if (key == UI_KEYS - 1u) {   /* the last key of the keyboard: a rest */
        el_post3(e, EL_CMD_STEP_WRITE, track, (uint8_t)step, (uint8_t)note, 0);
        ui->rec_key = ui->rec_note = 0xff;   /* a rest: nothing to tie to */
    } else if ((hold & HOLD_GLO) && step > 0 && ui->rec_note != 0xff) {
        el_post3(e, EL_CMD_STEP_TIE, track, (uint8_t)(step - 1u), 1, 0);
        el_post3(e, EL_CMD_STEP_WRITE, track, (uint8_t)step, ui->rec_note, (int16_t)(ST_ON | t->chord << 8));
    } else {
        if (step > 0 && ui->rec_key != 0xff) el_post3(e, EL_CMD_STEP_TIE, track, (uint8_t)(step - 1u), 1, 0);
        el_post3(e, EL_CMD_STEP_WRITE, track, (uint8_t)step, (uint8_t)written, (int16_t)(ST_ON | t->chord << 8));
        if (el_post3(e, EL_CMD_NOTE, track, (uint8_t)note, 1, 100) == 0) {   /* hear it, not live-recorded */
            ui->key_note[key] = (uint8_t)note;
            ui->key_track[key] = track;
        }
        ui->rec_key = (uint8_t)key;
        ui->rec_note = (uint8_t)written;
    }
    ui->cursor[ui->area] = (uint8_t)(step + 1u);
    ui->step_page[ui->area] = (uint8_t)(step / 16u);
}

static void keys_synth_down(el_ui_t *ui, unsigned key, unsigned hold)
{
    el_engine_t *e = ui->engine;
    st_track_t *t = track_of(ui);
    uint8_t track = (uint8_t)(ui->area - 1u);
    const st_pattern_t *p = &t->pattern[t->current];
    int step = key_white(key);
    if (ui->step_mode[ui->area] && !ui->editor) {   /* the editor always plays */
        if (step < 0) return;
        unsigned s = (unsigned)step + ui->step_page[ui->area] * 16u;
        if (s >= p->length) return;
        ui->cursor[ui->area] = (uint8_t)s;
        if (hold & HOLD_EDIT) el_post3(e, EL_CMD_STEP_FLAG, track, (uint8_t)s, ST_ACCENT, 0);
        else if (hold & HOLD_GLO) el_post3(e, EL_CMD_STEP_FLAG, track, (uint8_t)s, ST_TIE, 0);
        else {
            int on = (p->step[s].flags & ST_ON) != 0;
            step_hold(ui, key, s, 0, on, ST_COND(p->step[s].flags), ST_PROB(&p->step[s]));
            if (!on) el_post3(e, EL_CMD_STEP_TOGGLE, track, (uint8_t)s, 0, 0);
        }
        return;
    }
    if (chord_area(ui) && (hold & HOLD_GLO) && step >= 0 && step <= MKS_CHORDS && !(t->recording && rec_step_mode(ui))) {   /* step rec: GLO + key ties */
        el_post3(e, EL_CMD_TRACK_CHORD, track, (uint8_t)step, 0, 0);
        notice(ui, step ? mks_chord_names[step - 1] : "SINGLE NOTES");
        return;
    }
    int note = el_clampi(53 + (int)key + 12 * ui->octave[ui->area], 0, 127);
    if (ui->transpose_mode[ui->area]) {
        /* TRANSPOSE (KeyStep): the key moves the whole sequence, C4 = 0. */
        int shift = el_clampi(note - 60, -36, 36);
        int all = (hold & HOLD_EDIT) != 0;   /* EDIT + key: RHYTHM, STRINGS and BASS together (N27) */
        for (unsigned i = 0; i < EL_TRACKS; ++i)
            if (all || i == track) el_post3(e, EL_CMD_TRACK_TRANSPOSE, (uint8_t)i, 0, 0, (int16_t)shift);
        static char text[24];
        el_snprintf(text, sizeof text, all ? "TRANSPOSE ALL %+d" : "TRANSPOSE %+d", shift);
        notice(ui, text);
        keep_later(ui);
        return;
    }
    if (t->recording && rec_step_mode(ui)) {
        step_record(ui, key, note, hold);
        return;
    }
    (void)p;
    if (el_post3(e, EL_CMD_NOTE, track, (uint8_t)note, 0, 100) == 0) {
        ui->key_note[key] = (uint8_t)note;
        ui->key_track[key] = track;
    }
}

static void release_keys(el_ui_t *ui, uint32_t released)
{
    for (unsigned key = 0; key < UI_KEYS; ++key)
        if ((released & BIT(key)) && ui->key_note[key] != 0xff) {
            if (el_post3(ui->engine, EL_CMD_NOTE, ui->key_track[key], ui->key_note[key], 0, 0) == 0) ui->key_note[key] = 0xff;
        }
}

/* Tap on ARP: arpeggiator of the area on / off; with EDIT: HOLD. Keys held
 * now are let go first, so no note hangs between the two paths. */
static void toggle_arp(el_ui_t *ui, int hold)
{
    if (!synth_area(ui)) return;
    st_track_t *t = track_of(ui);
    unsigned param = hold ? ARP_HOLD : ARP_ON;
    int on = !t->arp.v[param];
    release_keys(ui, ~0u);
    if (el_post3(ui->engine, EL_CMD_TRACK_ARP, (uint8_t)(ui->area - 1u), (uint8_t)param, 0, (int16_t)on)) return;
    if (hold) notice(ui, on ? "ARP HOLD ON" : "ARP HOLD OFF");
    else {
        notice(ui, on ? "ARP ON" : "ARP OFF");
        if (on && ui->step_mode[ui->area]) ui->step_mode[ui->area] = 0;   /* the keys play the arp */
        if (on) ui->page[ui->area] = PAGE_ARP;
    }
}

/* ---- OPTIONS (HOME + SAVE): settings made once ----------------------------- */

enum { OPT_MIDI_BEAT, OPT_MIDI_BASS = OPT_MIDI_BEAT + 3, OPT_CLOCK, OPT_MASTER, OPT_THRESHOLD, OPT_RATIO, OPT_ATTACK,
       OPT_RELEASE, OPT_MAKEUP, OPT_MIX, OPT_DIST_BD, OPT_LEVEL, OPT_START, OPT_HINTS,
#if EL_ANIM
       OPT_ANIM,
#endif
       OPT_ITEMS };
static const char *const opt_names[OPT_ITEMS] = {"MIDI CH BEAT", "MIDI CH RHYTHM", "MIDI CH STRINGS", "MIDI CH BASS",
                                                 "MIDI CLOCK", "MASTER FX", "  COMP THRESHOLD", "  COMP RATIO", "  COMP ATTACK",
                                                 "  COMP RELEASE", "  COMP MAKEUP", "  COMP MIX", "DIST BASS DRUM", "OUTPUT LEVEL",
                                                 "POWER-ON", "HELP LINE",
#if EL_ANIM
                                                 "ANIMATION",
#endif
};
/* Engine option behind each menu line (the MIDI lines use midi_channel). */
static const uint8_t opt_option[OPT_ITEMS] = {0, 0, 0, 0, EL_OPT_MIDI_CLOCK, EL_OPT_MASTER, EL_OPT_COMP_THRESHOLD, EL_OPT_COMP_RATIO,
                                              EL_OPT_COMP_ATTACK, EL_OPT_COMP_RELEASE, EL_OPT_COMP_MAKEUP, EL_OPT_COMP_DRY, EL_OPT_DIST_KICK_FULL,
                                              EL_OPT_OUT_LEVEL, EL_OPT_START, EL_OPT_HINTS,
#if EL_ANIM
                                              EL_OPT_ANIM_OFF,
#endif
};

static int opt_value(const el_ui_t *ui, unsigned item, int *max)
{
    const el_engine_t *e = ui->engine;
    if (item <= OPT_MIDI_BASS) { *max = EL_MIDI_OFF; return e->midi_channel[item - OPT_MIDI_BEAT]; }
    *max = el_option_max(opt_option[item]);
    /* COMP MIX shows the compressed share: 100 % = all compressed (the option counts the dry steps) */
    if (item == OPT_MIX) return *max - e->option[EL_OPT_COMP_DRY];
#if EL_ANIM
    if (item == OPT_ANIM) return *max - e->option[EL_OPT_ANIM_OFF];   /* the menu shows ON (right) / OFF (left) */
#endif
    return e->option[opt_option[item]];
}

static void opt_text(const el_ui_t *ui, unsigned item, char *out, size_t size)
{
    int max, v = opt_value(ui, item, &max);
    if (item <= OPT_MIDI_BASS) { if (v >= EL_MIDI_OFF) el_snprintf(out, size, "OFF"); else el_snprintf(out, size, "%d", v + 1); }
    else if (item == OPT_CLOCK) el_snprintf(out, size, v ? "FOLLOW" : "IGNORE");
    else if (item == OPT_DIST_BD) el_snprintf(out, size, v ? "FULL LOWS" : "PEDAL");
    else if (item == OPT_START) el_snprintf(out, size, v == EL_START_SLOT_A ? "SLOTS A" : "LAST");
    else if (item == OPT_LEVEL) el_snprintf(out, size, "%d", v);
    else if (item == OPT_THRESHOLD) el_snprintf(out, size, "-%d DB", v);
    else if (item == OPT_RATIO) {
        int r10 = (int)(el_comp_ratios[v % EL_COMP_RATIOS] * 10.0f + 0.5f);
        if (v % EL_COMP_RATIOS == EL_COMP_CLUB) el_snprintf(out, size, "CLUB");
        else if (r10 == 10) el_snprintf(out, size, "OFF (1:1)");
        else if (r10 % 10) el_snprintf(out, size, "%d.%d:1", r10 / 10, r10 % 10);
        else el_snprintf(out, size, "%d:1", r10 / 10);
    }
    else if (item == OPT_ATTACK) el_snprintf(out, size, "%u MS", el_comp_attacks[v % EL_COMP_ATTACKS]);
    else if (item == OPT_RELEASE) el_snprintf(out, size, "%u MS", el_comp_releases[v % EL_COMP_RELEASES]);
    else if (item == OPT_MAKEUP) el_snprintf(out, size, "+%d.%d DB", v / 2, v % 2 ? 5 : 0);
    else if (item == OPT_MIX) el_snprintf(out, size, "%d %%", v * 5);
    else el_snprintf(out, size, v ? "ON" : "OFF");
}

static void options_input(el_ui_t *ui, const struct fm1_controls *c, uint32_t pressed)
{
    el_engine_t *e = ui->engine;
    const int16_t *enc = c->encoders;
    if (pressed & (BIT(BTN_HOME) | BIT(BTN_SAVE))) {
        ui->options = 0;
        /* Only what changed, and not while the groove plays: a flash erase
         * holds every interrupt for ~50 ms a sector (a gap in the sound).
         * It waits for STOP (the autosave below). */
        int changed = 0;
        for (unsigned i = 0; i < EL_OPTIONS; ++i) changed |= ui->opt_snap[i] != e->option[i];
        if (!changed) notice(ui, "OPTIONS");
        else if (e->transport.running) { ui->autosave = 1; ui->autosave_at = ui->now; notice(ui, "OPTIONS SET: SAVED AT STOP"); }
        else { notice(ui, ui->save && ui->save(e) == 0 ? "OPTIONS SAVED" : "OPTIONS SET"); ui->prep_pending = 1; }
        return;
    }
    int move = enc[ENC_SELECT] + enc[ENC_ALGORITHM];
    if (move) ui->opt_item = (uint8_t)el_clampi((int)ui->opt_item + move, 0, OPT_ITEMS - 1);
    int turn = enc[ENC_PRESETS];
    for (unsigned k = 0; k < 4; ++k) turn += enc[ENC_KNOB1 + k];
    if (!turn) return;
    unsigned item = ui->opt_item;
    int max, v = opt_value(ui, item, &max);
    v = el_clampi(v + (max > 32 ? turn * 2 : turn), 0, max);
    if (item <= OPT_MIDI_BASS) el_post(e, EL_CMD_MIDI_CHANNEL, (uint8_t)(item - OPT_MIDI_BEAT), (int16_t)v);
    else {
        int inverted = item == OPT_MIX;
#if EL_ANIM
        inverted |= item == OPT_ANIM;
#endif
        el_post(e, EL_CMD_OPTION, opt_option[item], (int16_t)(inverted ? max - v : v));
        /* CLUB comes with its 30 % of the dry signal (docs/adr/0029, 0031): 70 % MIX */
        if (item == OPT_RATIO && v % EL_COMP_RATIOS == EL_COMP_CLUB && e->option[EL_OPT_COMP_RATIO] % EL_COMP_RATIOS != EL_COMP_CLUB &&
            !e->option[EL_OPT_COMP_DRY])
            el_post(e, EL_CMD_OPTION, EL_OPT_COMP_DRY, 6);
    }
}

static int wrap(int v, int n) { v %= n; return v < 0 ? v + n : v; }

/* Steps of a bar at a step length (BEAT: 16ths); 1 for steps of a bar and longer. */
static unsigned bar_steps(unsigned rate)
{
    return rate < ST_RATE_BAR ? 16u >> rate : 1u;
}

/* GLO + ALGORITHM: the length in whole bars, shown big (N11); in STEP mode step by step. */
static unsigned bar_length(el_ui_t *ui, unsigned length, unsigned spb, unsigned max, int delta)
{
    unsigned bars = (length + spb - 1u) / spb, most = max / spb;
    bars = (unsigned)el_clampi((int)bars + (delta > 0 ? 1 : -1), 1, (int)most);
    ui->bars_shown = (uint8_t)(spb > 1u ? bars : 0u);
    ui->bars_loop = 0;
    ui->bars_at = (ui->now ? ui->now : 1u);
    return bars * spb;
}

/* STRINGS (feedback 07.11.): 1, 2, 4, 8 ... bars, never odd ones: the length
 * in steps doubles or halves (a step shorter than a bar: whole bars of it). */
static unsigned strings_length(el_ui_t *ui, const st_pattern_t *p, int delta)
{
    unsigned spb = bar_steps(p->rate), len = p->length ? p->length : 1u, unit = spb, n = 1;
    while (n * unit < len && n * unit < ST_STEPS) n <<= 1;   /* the power of two at or above */
    int exact = n * unit == len;   /* an odd length (older patterns) goes to the next power of two first */
    if (delta > 0 && exact && n * unit * 2u <= ST_STEPS) n <<= 1;
    else if (delta < 0 && n > 1u) n >>= 1;
    if (n * unit > ST_STEPS) n = ST_STEPS / unit;
    unsigned steps = n * unit, ticks = 1u << (p->rate < ST_RATES ? p->rate : 0);
    ui->bars_shown = (uint8_t)el_clampi((int)(steps * ticks / 16u), 1, 255);
    ui->bars_loop = 0;
    ui->bars_at = (ui->now ? ui->now : 1u);
    return steps;
}

static void handle_input(el_ui_t *ui, const struct fm1_controls *c)
{
    el_engine_t *e = ui->engine;
    dr_machine_t *m = &e->drums;
    uint32_t pressed = c->buttons & ~ui->prev_buttons, keys_down = c->keys & ~ui->prev_keys;
    unsigned hold = hold_mask(c->buttons);
    ui->hold = hold;
    /* A pending generator question goes with any other button or ARP let go. */
    if ((pressed & ~BIT(BTN_ARP)) || (ui->prev_buttons & ~c->buttons & BIT(BTN_ARP))) ui->ask = ASK_NONE;
    if (ui->options) {
        options_input(ui, c, pressed);
        ui->prev_buttons = c->buttons;
        ui->prev_keys = c->keys;
        return;
    }
    if ((pressed & BIT(BTN_SAVE)) && (c->buttons & BIT(BTN_HOME))) {
        /* HOME held + SAVE: OPTIONS. HOME's own press switched the overview;
         * undo that so the menu returns where it was opened. */
        if (!(pressed & BIT(BTN_HOME))) ui->overview = !ui->overview;
        release_keys(ui, ~0u);
        ui->options = 1;
        ui->opt_item = 0;
        for (unsigned i = 0; i < EL_OPTIONS; ++i) ui->opt_snap[i] = ui->engine->option[i];
        ui->prev_buttons = c->buttons;
        ui->prev_keys = c->keys;
        return;
    }
    if (ui->sound_save && !in_editor(ui)) ui->sound_save = 0;
    if (ui->sound_save && (pressed & ~BIT(BTN_SAVE))) {
        ui->sound_save = 0;
        notice(ui, "SOUND SAVE CANCELLED");
        pressed = 0;   /* the cancelling press does nothing else */
    }
    if (ui->sound_save) keys_down = 0;   /* naming: the keys rest */
    /* ARP tapped (nothing else used while it was down): arpeggiator. */
    if (pressed & BIT(BTN_ARP)) ui->arp_tap = 1;
    if ((pressed & ~BIT(BTN_ARP)) || keys_down) ui->arp_tap = 0;
    for (unsigned i = 0; i < UI_ENCODERS; ++i) if (c->encoders[i]) ui->arp_tap = 0;
    if ((ui->prev_buttons & ~c->buttons & BIT(BTN_ARP)) && ui->arp_tap) {
        ui->arp_tap = 0;
        toggle_arp(ui, (hold & HOLD_EDIT) != 0);
    }
    /* GLO tapped alone in BEAT: the mute mode on / off (N13); held it stays the shift key. */
    if (pressed & BIT(BTN_GLO)) ui->glo_tap = 1;
    if ((pressed & ~BIT(BTN_GLO)) || keys_down) ui->glo_tap = 0;   /* as ARP: anything else pressed meanwhile (the device's word has more bits held) */
    for (unsigned i = 0; i < UI_ENCODERS; ++i) if (c->encoders[i]) ui->glo_tap = 0;
    if ((ui->prev_buttons & ~c->buttons & BIT(BTN_GLO)) && ui->glo_tap) {
        ui->glo_tap = 0;
        if (!ui->overview && ui->area == EL_AREA_BEAT) {
            ui->mute_mode = (uint8_t)!ui->mute_mode;
            notice(ui, ui->mute_mode ? "MUTE MODE: KEYS MUTE / UNMUTE" : "MUTE MODE OFF");
        }
    }
    /* EDIT tapped alone: the editor of the area shown, again: back (N8). */
    if (pressed & BIT(BTN_EDIT)) ui->edit_tap = 1;
    if ((pressed & ~BIT(BTN_EDIT)) || keys_down) ui->edit_tap = 0;   /* as ARP: anything else pressed meanwhile (the device's word has more bits held) */
    for (unsigned i = 0; i < UI_ENCODERS; ++i) if (c->encoders[i]) ui->edit_tap = 0;
    if ((ui->prev_buttons & ~c->buttons & BIT(BTN_EDIT)) && ui->edit_tap) {
        ui->edit_tap = 0;
        if (synth_area(ui)) { release_keys(ui, ~0u); ui->editor = (uint8_t)!ui->editor; }
        else notice(ui, "EDITOR: RHYTHM STRINGS BASS");
    }

    for (unsigned a = 0; a < EL_AREAS; ++a) {
        if (!(pressed & BIT(area_buttons[a]))) continue;
        if (hold & HOLD_GLO) {
            set_area_mute(ui, a, !area_muted(ui, a));
            continue;
        }
        if (hold & HOLD_EDIT) {
            /* EDIT + area button: the synth editor of that area, again: back. */
            if (a == EL_AREA_BEAT) { notice(ui, "EDITOR: RHYTHM STRINGS BASS"); continue; }
            int leave = in_editor(ui) && ui->area == a;
            release_keys(ui, ~0u);
            ui->area = (uint8_t)a;
            ui->overview = 0;
            ui->editor = (uint8_t)!leave;
            continue;
        }
        if (in_editor(ui) && ui->area == a) {
            ui->editor = 0;
        } else if (!ui->overview && ui->area == a) {
            unsigned pages = a == EL_AREA_BEAT ? ((unsigned)tr808_nparams(ui->part) + 3u) / 4u : SYNTH_PAGES;
            ui->page[a] = (uint8_t)((ui->page[a] + 1u) % pages);
        } else {
            release_keys(ui, ~0u);
            ui->area = (uint8_t)a;
            ui->overview = 0;
            if (a == EL_AREA_BEAT) ui->editor = 0;
        }
    }
    if (pressed & BIT(BTN_HOME)) { ui->overview = !ui->overview; ui->editor = 0; }
    if ((pressed & BIT(BTN_PLAY)) && loop_busy(ui)) {   /* docs/adr/0058: PLAY drops the take's pass, the groove runs on */
        el_live_drop(ui->area - 1u);
        notice(ui, "LOOP: PASS DROPPED");
        pressed &= ~BIT(BTN_PLAY);
    }
    if (pressed & BIT(BTN_PLAY)) {
        el_post(e, e->transport.running ? EL_CMD_STOP : EL_CMD_START, 0, 0);
        ui->follow = 1;
    }
    if ((pressed & BIT(BTN_REC)) && (hold & HOLD_GLO)) {
        /* GLO + REC: how this area records, kept with the settings. */
        if (synth_area(ui)) {
            int bit = 1 << (ui->area - 1u), step = !(e->option[EL_OPT_REC_STEP] & bit);
            el_post(e, EL_CMD_OPTION, EL_OPT_REC_STEP, (int16_t)(step ? e->option[EL_OPT_REC_STEP] | bit : e->option[EL_OPT_REC_STEP] & ~bit));
            el_post3(e, EL_CMD_RECORD_AREA, ui->area, 0, 0, 0);   /* a running take ends */
            notice(ui, step ? "REC MODE: MONO STEP" : "REC MODE: LIVE");
            keep_later(ui);
        } else notice(ui, "BEAT RECORDS LIVE");
        pressed &= ~BIT(BTN_REC);
    }
    if (pressed & BIT(BTN_REC)) {
        if ((hold & HOLD_EDIT) && loop_area(ui) && el_live_bars(ui->area - 1u)) {   /* the loop first (docs/adr/0058) */
            el_live_clear(ui->area - 1u);
            notice(ui, "LOOP CLEARED");
        } else if (hold & HOLD_EDIT) {
            if (ui->area == EL_AREA_BEAT) dr_post(m, DR_CMD_CLEAR_PART, DR_PARTS, 0, 0, 0);
            else el_post3(e, EL_CMD_TRACK_CLEAR, (uint8_t)(ui->area - 1u), 0, 0, 0);
            notice(ui, "PATTERN CLEARED");
        } else if (loop_area(ui)) {
            /* Live take after the RK-008 (docs/adr/0058): REC at once, REC twice a bar's count-in, REC again keeps,
             * PLAY drops the pass. An empty loop: the first take sets its length in whole bars. */
            uint8_t track = (uint8_t)(ui->area - 1u);
            int r = el_live_rec(track, ui->now ? ui->now : 1u);
            if (r && !e->transport.running) el_post(e, EL_CMD_START, 0, 0);   /* stopped: the groove starts */
            ui->rec_at = (ui->now ? ui->now : 1u);   /* held on: a new take (N28) */
            ui->rec_renewed = 0;
            if (r == 2) notice(ui, "LOOP: COUNT-IN, ONE BAR");
            else if (r) notice(ui, el_live_bars(track) ? "LOOP OVERDUB: REC KEEPS, PLAY DROPS" : "LOOP REC: REC SETS THE LENGTH, PLAY DROPS");
            else notice(ui, "LOOP KEPT");
        } else {
            int armed = ui->area == EL_AREA_BEAT ? m->recording : track_of(ui)->recording;
            int grid = !armed && ui->area != EL_AREA_BEAT && !rec_step_mode(ui) &&
                       st_live_grid_needed(&track_of(ui)->pattern[track_of(ui)->current], track_of(ui)->area, 1);
            el_post3(e, EL_CMD_RECORD_AREA, ui->area, (uint8_t)!armed, 0, 0);
            ui->rec_at = (ui->now ? ui->now : 1u);   /* held on: a new take (N28) */
            ui->rec_renewed = 0;
            ui->cursor[ui->area] = 0;
            ui->rec_key = ui->rec_note = 0xff;
            ui->rec_fresh = (uint8_t)(!armed && rec_step_mode(ui));
            if (ui->rec_fresh) notice(ui, "STEP REC: KEYS WRITE A NEW SEQUENCE");
            else if (grid) notice(ui, ui->area == EL_AREA_BASS ? "BASS REC: 16THS, NOTES AS LONG AS HELD" : "STRINGS REC: 8THS, NOTES AS LONG AS HELD");
            else if (!armed && !e->transport.running) notice(ui, "LIVE REC: PLAY TO START");
        }
    }
    /* N28: REC held a second: the pattern cleared and a new take armed (a short
     * press keeps overdubbing). */
    if (!(c->buttons & BIT(BTN_REC))) ui->rec_at = 0;
    else if (ui->rec_at && !ui->rec_renewed && !ui->overview && ui->now - ui->rec_at >= 1000u) {
        ui->rec_renewed = 1;
        if (ui->area == EL_AREA_BEAT) {
            dr_post(m, DR_CMD_CLEAR_PART, DR_PARTS, 0, 0, 0);
            el_post3(e, EL_CMD_RECORD_AREA, ui->area, 1, 0, 0);
        } else if (loop_area(ui)) {   /* docs/adr/0058: the loop emptied, a new first take */
            el_live_new(ui->area - 1u, ui->now ? ui->now : 1u);
            if (!e->transport.running) el_post(e, EL_CMD_START, 0, 0);
            notice(ui, "NEW TAKE: LOOP CLEARED, REC ON");
            ui->rec_at = 0;
        } else {
            uint8_t track = (uint8_t)(ui->area - 1u);
            el_post3(e, EL_CMD_RECORD_AREA, ui->area, 0, 0, 0);   /* a running take ends ... */
            el_post3(e, EL_CMD_TRACK_CLEAR, track, 0, 0, 0);
            el_post3(e, EL_CMD_RECORD_AREA, ui->area, 1, 0, 0);   /* ... and starts on the empty pattern */
            ui->rec_key = ui->rec_note = 0xff;
            ui->cursor[ui->area] = 0;
            ui->rec_fresh = (uint8_t)rec_step_mode(ui);
        }
        notice(ui, "NEW TAKE: PATTERN CLEARED, REC ON");
    }
    if ((pressed & BIT(BTN_SAVE)) && (hold & HOLD_GLO) && synth_area(ui) && ui->sound_put && !ui->sound_save) {
        /* GLO + SAVE in RHYTHM / STRINGS / BASS: store the sound as it sounds now
         * as an own sound (feedback 08.11.: plain SAVE keeps the groove) */
        release_keys(ui, ~0u);
        ui->editor = 1;
        sound_save_start(ui);
        notice(ui, "OWN SOUND: PRESETS SLOT, KNOB 1-2 NAME, SAVE");
    } else if ((pressed & BIT(BTN_SAVE)) && in_editor(ui) && ui->sound_put) {
        if (ui->sound_save) sound_save_store(ui);
        else sound_save_start(ui);
    } else if ((pressed & BIT(BTN_SAVE)) && ui->save) {
        notice(ui, ui->save(e) == 0 ? "SAVED" : "SAVE FAILED");   /* everything, all slots */
        ui->prep_pending = 1;
    }
    /* BEAT and HOME: SEQ plays the fill in the bar after this one, whenever
     * it is pressed (held: every bar while held), GLO + SEQ the fill by itself
     * every 8 / 16 / 32 bars, EDIT + SEQ (BEAT) edits it (N12). */
    if (ui->overview && ui->fill_edit) { ui->fill_edit = 0; dr_post(m, DR_CMD_FILL_EDIT, 0, 0, 0, 0); }
    if (ui->overview || ui->area == EL_AREA_BEAT) {
        if ((pressed & BIT(BTN_SEQ)) && (hold & HOLD_GLO)) {
            static const uint8_t every[4] = {0, 8, 16, 32};
            unsigned k = 0;
            while (k < 4u && every[k] != m->fill_auto) ++k;
            unsigned next = every[(k + 1u) % 4u];
            if (dr_post(m, DR_CMD_FILL_AUTO, 0, (uint8_t)next, 0, 0) == 0)
                notice(ui, next == 8 ? "FILL EVERY 8 BARS" : next == 16 ? "FILL EVERY 16 BARS" : next == 32 ? "FILL EVERY 32 BARS" : "FILL AUTO OFF");
        } else if ((pressed & BIT(BTN_SEQ)) && (hold & HOLD_EDIT) && !ui->overview) {
            ui->fill_edit = (uint8_t)!ui->fill_edit;
            dr_post(m, DR_CMD_FILL_EDIT, 0, ui->fill_edit, 0, 0);
            notice(ui, ui->fill_edit ? "FILL EDIT: STEP KEYS 1-16" : "FILL EDIT OFF");
        } else if (pressed & BIT(BTN_SEQ)) {
            if (dr_post(m, DR_CMD_FILL, 0, 1, 0, 0) == 0) notice(ui, "FILL IN THE NEXT BAR");
            ui->seq_at = (ui->now ? ui->now : 1u);
            ui->fill_held = 0;
        }
        if ((c->buttons & BIT(BTN_SEQ)) && ui->seq_at && !ui->fill_held && ui->now - ui->seq_at >= 300u &&
            dr_post(m, DR_CMD_FILL, 0, 2, 0, 0) == 0)
            ui->fill_held = 1;
        if (!(c->buttons & BIT(BTN_SEQ)) && ui->seq_at) {
            if (ui->fill_held) dr_post(m, DR_CMD_FILL, 0, 0, 0, 0);
            ui->seq_at = 0;
            ui->fill_held = 0;
        }
        pressed &= ~BIT(BTN_SEQ);
    } else if (ui->fill_edit) {   /* left BEAT: the fill edit ends */
        ui->fill_edit = 0;
        dr_post(m, DR_CMD_FILL_EDIT, 0, 0, 0, 0);
    }
    if ((pressed & BIT(BTN_SEQ)) && synth_area(ui) && (hold & HOLD_GLO)) {
        /* GLO + SEQ: TRANSPOSE, the keys move the sequence (KeyStep). */
        release_keys(ui, ~0u);
        ui->transpose_mode[ui->area] = (uint8_t)!ui->transpose_mode[ui->area];
        /* off: the keys play again, the transposition stays (N27; C4 sets it back to 0) */
        notice(ui, ui->transpose_mode[ui->area] ? "TRANSPOSE: KEY = AREA, EDIT+KEY = ALL" : "TRANSPOSE KEYS OFF, SHIFT KEPT");
        pressed &= ~BIT(BTN_SEQ);
    }
    if ((pressed & BIT(BTN_SEQ)) && synth_area(ui)) {
        release_keys(ui, ~0u);
        ui->editor = 0;
        ui->step_mode[ui->area] = !ui->step_mode[ui->area];
    }
    if (pressed & (BIT(BTN_OCT_DOWN) | BIT(BTN_OCT_UP))) {
        int up = (pressed & BIT(BTN_OCT_UP)) != 0;
        if (ui->overview) {
            /* HOME: nothing on OCT */
        } else if (ui->area == EL_AREA_BEAT) {
            /* BEAT (N2): OCT+ the drum preview on / off, OCT- the step page 1-16 / 17-32 */
            if (up) {
                ui->preview_off = (uint8_t)!ui->preview_off;
                notice(ui, ui->preview_off ? "DRUM PREVIEW OFF" : "DRUM PREVIEW ON");
            } else if (m->pattern[m->current].length > 16 && !ui->fill_edit) {
                ui->step_page[0] = (uint8_t)!ui->step_page[0];
                ui->follow = 0;
            }
        } else if (synth_area(ui) && !ui->step_mode[ui->area]) {
            release_keys(ui, ~0u);
            ui->octave[ui->area] = (int8_t)el_clampi(ui->octave[ui->area] + (up ? 1 : -1), EL_OCT_MIN, EL_OCT_MAX);
        } else if (!ui->overview) {
            unsigned length = ui->area == EL_AREA_BEAT ? m->pattern[m->current].length
                                                       : track_of(ui)->pattern[track_of(ui)->current].length;
            ui->step_page[ui->area] = (uint8_t)(up && length > 16);
            ui->follow = 0;
        }
    }

    if (ui->rec_key != 0xff && (ui->prev_keys & ~c->keys & BIT(ui->rec_key))) ui->rec_key = 0xff;
    /* Punch-in effects end when their key is let go, wherever the UI is. */
    unsigned punch_held = 0;
    for (unsigned i = 0; i < EL_PUNCHES; ++i) {
        if (ui->punch_key[i] && !(c->keys & BIT(ui->punch_key[i] - 1u)) && el_post3(e, EL_CMD_PUNCH, BIT(i), 0, 0, 0) == 0)
            ui->punch_key[i] = 0;
        if (ui->punch_key[i]) punch_held |= BIT(i);
    }
    release_keys(ui, ui->prev_keys & ~c->keys);
    for (unsigned a = 0; a < EL_AREAS; ++a)   /* S16: the held slot key let go (or HOME left) */
        if (ui->chain_key[a] && (!ui->overview || !(c->keys & BIT(white_keys[a * 4u + ui->chain_key[a] - 1u])))) ui->chain_key[a] = 0;
    step_hold_release(ui, c->keys);
    for (unsigned key = 0; key < UI_KEYS; ++key) {
        if (!(keys_down & BIT(key))) continue;
        if (hold & HOLD_GEN) {
            if (ui->overview || key_white(key) >= 0) generator_key(ui, key);
        } else if (ui->overview) {
            /* White keys 1-4 BEAT A-D, 5-8 RHYTHM, 9-12 STRINGS, 13-16 BASS. */
            int w = key_white(key), b = key_black(key);
            if (w >= 0 && punch_held) {
                /* While punch-ins are held, white keys 1-6 set their note
                 * value (or strength), 1-16 the step repeat plays; the
                 * slots stay. */
                unsigned bits = 0, shown = ui->punch_last;
                for (unsigned n = 0; n < EL_PUNCHES; ++n)
                    if ((punch_held & BIT(n)) && el_punch_value_name(n, (unsigned)w)) bits |= BIT(n);
                if (bits && !(bits & BIT(shown))) while (!(bits & BIT(shown))) shown = (shown + 1u) % EL_PUNCHES;
                if (bits && el_post3(e, EL_CMD_PUNCH_RATE, (uint8_t)bits, (uint8_t)w, 0, 0) == 0) {
                    punch_notice(ui, shown, (unsigned)w);
                    /* Repeat only starts with its step chosen. */
                    if (bits & EL_PUNCH_REPEAT) el_post3(e, EL_CMD_PUNCH, EL_PUNCH_REPEAT, 1, 0, 0);
                }
            } else if (w >= 0) home_slot_key(ui, (unsigned)w / 4u, (unsigned)w % 4u);
            else if (b >= 0 && b < EL_AREAS) set_area_mute(ui, (unsigned)b, !area_muted(ui, (unsigned)b));
            else if (b >= EL_AREAS && b < EL_AREAS + EL_PUNCHES) {
                /* Black keys 5-11: punch-in effects while held. */
                unsigned n = (unsigned)b - EL_AREAS;
                /* Repeat waits for a white key (its step). */
                if (BIT(n) == EL_PUNCH_REPEAT || el_post3(e, EL_CMD_PUNCH, BIT(n), 1, 0, 0) == 0) {
                    ui->punch_key[n] = (uint8_t)(key + 1u);
                    punch_held |= BIT(n);
                }
                ui->punch_last = (uint8_t)n;
                if (BIT(n) == EL_PUNCH_REPEAT) notice(ui, "REPEAT: WHITE KEY = STEP");
                else punch_notice(ui, n, e->punch_div[n]);
            }
        } else if (ui->area == EL_AREA_BEAT) {
            keys_beat(ui, key, hold);
        } else {
            keys_synth_down(ui, key, hold);
        }
    }

    /* Encoders by where they sit: the left column is structure (SELECT
     * pattern, ALGORITHM tempo and length, PRESETS sound or kit), the four
     * knobs on the right are the sound. */
    if (ui->sound_save) {
        sound_save_edit(ui, c->encoders);
        ui->prev_buttons = c->buttons;
        ui->prev_keys = c->keys;
        return;
    }
    int16_t enc_now[UI_ENCODERS];   /* a copy: the held step's encoders are used up */
    for (unsigned i = 0; i < UI_ENCODERS; ++i) enc_now[i] = c->encoders[i];
    const int16_t *enc = enc_now;
    int algo_left = enc_now[ENC_ALGORITHM];
    const int presets = step_hold_encoders(ui, enc_now, enc_now[ENC_PRESETS], &algo_left);
    const int select = enc[ENC_SELECT];
    const int algo = algo_left;
    int dist_page = ui->overview && (hold & HOLD_EDIT);
    if (dist_page) {
        /* HOME + EDIT: KNOB 1-4 send per area, PRESETS type, ALGORITHM drive, SELECT tone. */
        const uint8_t *fv = e->fx.v;
        if (presets) el_post(e, EL_CMD_FX, FX_DIST_MODE, (int16_t)fx_dist_mode_step(fv[FX_DIST_MODE], presets));
        if (algo) el_post(e, EL_CMD_FX, FX_DIST_DRIVE, (int16_t)el_clampi(fv[FX_DIST_DRIVE] + algo * 2, 0, 127));
        if (select) el_post(e, EL_CMD_FX, FX_DIST_TONE, (int16_t)el_clampi(fv[FX_DIST_TONE] + select * 2, 0, 127));
    }
    int editor_nav = in_editor(ui) && !(hold & (HOLD_GLO | HOLD_EDIT | HOLD_GEN));
    if (select && editor_nav) {
        unsigned n = ed_sections(track_of(ui)->part.engine);
        ui->ed_section[ui->area] = (uint8_t)wrap((int)ui->ed_section[ui->area] + select, (int)n);   /* in a circle (N9) */
        ui->ed_page[ui->area] = 0;
    } else if (select && !dist_page) {
        if ((hold & HOLD_GLO) && !ui->overview && ui->area == EL_AREA_BEAT) {
            /* GLO + SELECT: the instrument, PULSE included, without playing it. */
            ui->part = ui_parts[el_clampi((int)part_row(ui->part) + select, 0, UI_PARTS - 1)];
            ui->page[0] = 0;
        } else if ((hold & HOLD_GLO) && synth_area(ui) && ui->step_mode[ui->area]) {
            /* GLO + SELECT in STEP mode: the step being edited. */
            const st_pattern_t *p = &track_of(ui)->pattern[track_of(ui)->current];
            ui->cursor[ui->area] = (uint8_t)el_clampi((int)ui->cursor[ui->area] + select, 0, p->length - 1);
            ui->step_page[ui->area] = (uint8_t)(ui->cursor[ui->area] / 16u);
            ui->follow = 0;
        } else {
            /* Slot A-D of this area; in HOME of all four together. */
            for (unsigned a = 0; a < EL_AREAS; ++a)
                if (ui->overview || a == ui->area)
                    select_slot(ui, a, (unsigned)el_clampi((int)area_slot(ui, a, 1) + select, 0, DR_PATTERNS - 1));
        }
    }
    if (algo && editor_nav) {
        unsigned section, page;
        ed_position(ui, &section, &page);
        unsigned pages = ed_pages(ed_section(track_of(ui)->part.engine, section));
        ui->ed_page[ui->area] = (uint8_t)wrap((int)page + algo, (int)pages);
    } else if (algo && !dist_page) {
        int bpm = (int)(e->transport.bpm * 10.0f + 0.5f);
        if (ui->overview || !(hold & (HOLD_GLO | HOLD_EDIT))) {
            /* Tempo; in HOME, GLO + ALGORITHM is the fine tempo. */
            el_post(e, EL_CMD_BPM, 0, (int16_t)el_clampi(bpm + algo * ((hold & HOLD_GLO) ? 1 : 10), 300, 3000));
        } else if (ui->area == EL_AREA_BEAT) {
            const dr_pattern_t *p = &m->pattern[m->current];
            if (hold & HOLD_GLO) dr_post(m, DR_CMD_LENGTH, 0, (uint8_t)bar_length(ui, p->length, 16u, DR_STEPS, algo), 0, 0);
            else dr_post(m, DR_CMD_SWING, 0, (uint8_t)el_clampi(p->swing + algo, 50, 75), 0, 0);
        } else {
            const st_pattern_t *p = &track_of(ui)->pattern[track_of(ui)->current];
            uint8_t track = (uint8_t)(ui->area - 1u);
            unsigned loop_bars = loop_area(ui) ? el_live_bars(track) : 0u;
            if ((hold & HOLD_GLO) && loop_bars) {   /* the live loop (docs/adr/0058); EDIT too: longer empty, shorter the end */
                unsigned bars = (unsigned)el_clampi((int)loop_bars + (algo > 0 ? 1 : -1), 1, (int)el_live_max_bars());
                el_live_set_bars(track, bars, (hold & HOLD_EDIT) != 0);
                ui->bars_shown = (uint8_t)bars;
                ui->bars_loop = 1;
                ui->bars_at = (ui->now ? ui->now : 1u);
            } else if ((hold & HOLD_GLO) && (ui->area == EL_AREA_STRINGS || ui->area == EL_AREA_BASS))   /* 1, 2, 4, 8 ... bars only */
                el_post3(e, EL_CMD_TRACK_LENGTH, track, (uint8_t)strings_length(ui, p, algo), 0, 0);
            else if ((hold & HOLD_GLO) && ui->step_mode[ui->area])   /* odd lengths only here */
                el_post3(e, EL_CMD_TRACK_LENGTH, track, (uint8_t)el_clampi(p->length + algo, 1, ST_STEPS), 0, 0);
            else if (hold & HOLD_GLO)
                el_post3(e, EL_CMD_TRACK_LENGTH, track, (uint8_t)bar_length(ui, p->length, bar_steps(p->rate), ST_STEPS, algo), 0, 0);
            else if (ui->area == EL_AREA_STRINGS)   /* step length 1/16 .. 2 bars, for long chord sequences */
                el_post3(e, EL_CMD_TRACK_RATE, track, (uint8_t)el_clampi(p->rate + (algo > 0 ? 1 : -1), 0, ST_RATES - 1), 0, 0);
            else
                el_post3(e, EL_CMD_TRACK_GATE, track, (uint8_t)el_clampi(p->gate + algo * 5, 10, 100), 0, 0);
        }
    }
    if (hold & HOLD_GEN) {
        unsigned a = ui->overview ? 0 : ui->area, styles = a == EL_AREA_BEAT ? DR_STYLES : st_styles(a);
        if (enc[ENC_KNOB1]) ui->gen_style[a] = (uint8_t)el_clampi(ui->gen_style[a] + enc[ENC_KNOB1], 0, (int)styles - 1);
        if (enc[ENC_KNOB1 + 1]) ui->gen_density[a] = (uint8_t)el_clampi(ui->gen_density[a] + enc[ENC_KNOB1 + 1] * 4, 0, 127);
        if (enc[ENC_KNOB1 + 2] && a == EL_AREA_BEAT) ui->gen_keep = enc[ENC_KNOB1 + 2] > 0;
    } else if (synth_area(ui) && ui->step_mode[ui->area] && !ui->editor) {
        uint8_t track = (uint8_t)(ui->area - 1u), s = ui->cursor[ui->area];
        const int16_t *k = enc + ENC_KNOB1;
        for (unsigned i = 0; i < 4; ++i) if (k[i]) knob_turned(ui, i);   /* U7: highlighted in the footer */
        if (k[0]) el_post3(e, EL_CMD_STEP_NOTE, track, s, 0, k[0]);
        if (k[1]) el_post3(e, EL_CMD_STEP_NOTE, track, s, 0, (int16_t)(k[1] * 12));
        if (k[2]) {
            if (ui->area == EL_AREA_STRINGS) {
                const st_step_t *st = &track_of(ui)->pattern[track_of(ui)->current].step[s];
                el_post3(e, EL_CMD_STEP_CHORD, track, s, 0, (int16_t)el_clampi((int)ST_CHORD_TYPE(st->chord) + k[2], 0, MKS_CHORDS));
            } else el_post3(e, EL_CMD_STEP_FLAG, track, s, ST_ACCENT, 0);
        }
        if (k[3]) {
            if (ui->area == EL_AREA_STRINGS) {
                const st_step_t *st = &track_of(ui)->pattern[track_of(ui)->current].step[s];
                el_post3(e, EL_CMD_STEP_INV, track, s, 0, (int16_t)el_clampi((int)ST_CHORD_INV(st->chord) + (k[3] > 0 ? 1 : -1), 0, 2));
            } else el_post3(e, EL_CMD_STEP_FLAG, track, s, ST_TIE, 0);
        }
    } else {
        for (unsigned i = 0; i < 4; ++i) edit_knob(ui, i, enc[ENC_KNOB1 + i]);
    }
    if (presets && !dist_page) {
        if (ui->overview) {
            el_post(e, EL_CMD_FX, (hold & HOLD_GLO) ? FX_DELAY_RETURN : FX_REVERB_RETURN,
                    (int16_t)el_clampi(e->fx.v[(hold & HOLD_GLO) ? FX_DELAY_RETURN : FX_REVERB_RETURN] + presets * 2, 0, 127));
        } else if (ui->area == EL_AREA_BEAT) {
            /* The beat's "sound" is its kit, as a synth area's is its sound. */
            /* the kit as you last set it (N1); EDIT + PRESETS: its factory sound */
            if (hold & HOLD_EDIT) {
                if (dr_post(m, DR_CMD_KIT, m->kit_index, 1, 0, 0) == 0) notice(ui, "KIT: FACTORY SOUND");
            } else dr_post(m, DR_CMD_KIT, (uint8_t)el_clampi((int)m->kit_index + (presets > 0 ? 1 : -1), 0, DR_KITS - 1), 0, 0, 0);
        } else {
            browse_preset(ui, presets, (hold & HOLD_EDIT) != 0, (hold & HOLD_GLO) != 0);
        }
    }
    ui->prev_buttons = c->buttons;
    ui->prev_keys = c->keys;
}

/* ---- what is on screen: signatures per region ------------------------------ */

/* ---- Pixel-Animationen (docs/adr/0062) ------------------------------------------ */
/* The corner figure: top right in the piano roll of the synth pages, behind the notes (drawn before them) so no note
 * is hidden; the playing column's highlight lies under it. The BEAT grid, the overview and the editor have no free
 * corner and stay as they were. */
enum { ANIM_X = GRID_X + 16 * CELL - 2 - 50 - 2, ANIM_Y = ROLL_Y + 2, ANIM_H = 55 };
static int anim_corner_on(const el_ui_t *ui)
{
    return EL_ANIM && !ui->intro && !ui->engine->option[EL_OPT_ANIM_OFF] && synth_area(ui) && !in_editor(ui) && !ui->options;
}
/* The figure (the ramen cook, 16 pictures for two quarters, the beat pictures 4 and 12) in time with the transport:
 * picture = position within two quarters x 16, so a beat picture lands on every quarter. Stopped: picture 0.
 * (0.5.9 showed the boxer: 8 pictures for two quarters, stopped picture 6.) */
enum { ANIM_REST = 0, ANIM_FRAMES = 16 };
static unsigned anim_frame(const el_ui_t *ui)
{
    const el_transport_t *t = &ui->engine->transport;
    if (!t->running) return ANIM_REST;
    uint32_t step = t->step ? t->step - 1u : 0u;   /* (step: the next one to fire) */
    float len = t->last_length, ph = len > 1.0f ? t->since_step / len : 0.0f;
    if (ph < 0.0f) ph = 0.0f;
    if (ph > 0.999f) ph = 0.999f;
    return (unsigned)(((float)(step % 8u) + ph) * (ANIM_FRAMES / 8.0f)) % ANIM_FRAMES;
}
static void mix(uint32_t *h, uint32_t v) { *h = (*h ^ v) * 16777619u; }

static unsigned shown_step_page(el_ui_t *ui, unsigned length, unsigned pos, int playing)
{
    unsigned page = ui->step_page[ui->area];
    if (ui->follow && playing) page = pos / 16u;
    if (length <= 16) page = 0;
    ui->step_page[ui->area] = (uint8_t)page;
    return page;
}

static int step_overlay(const el_ui_t *ui);
static unsigned punch_shown(const el_ui_t *ui);
static int chord_board(const el_ui_t *ui);
static unsigned knob_phase(const el_ui_t *ui, unsigned i);
static int bars_overlay(const el_ui_t *ui);
static void signatures(el_ui_t *ui, uint32_t sig[4])
{
    el_engine_t *e = ui->engine;
    const dr_machine_t *m = &e->drums;
    int playing = e->transport.running && m->playing;
    for (unsigned i = 0; i < 4; ++i) sig[i] = 2166136261u;
    /* the corner figure's picture: repaints only its rows (mark_dirty) */
    mix(&sig[3], anim_corner_on(ui) ? 0x100u | anim_frame(ui) : 0u);
    if (ui->intro) mix(&sig[0], 0x1270u | (ui->now - ui->intro_t0) / 120u << 12);
    mix(&sig[0], ui->area | ui->overview << 3 | (uint32_t)playing << 4);
    mix(&sig[0], m->current | (uint32_t)m->next << 8 | (uint32_t)m->kit_index << 16);
    for (unsigned a = 1; a < EL_AREAS; ++a) mix(&sig[0], area_slot(ui, a, 0) | area_slot(ui, a, 1) << 4 | a << 8);
    mix(&sig[0], (uint32_t)(e->transport.bpm * 10.0f + 0.5f));
    if (ui->batt_valid)   /* the battery: its state, the blink (1 Hz) and the charging fill (400 ms) */
        mix(&sig[0], 0xba770000u | (uint32_t)ui->batt_level | (uint32_t)ui->batt_charging << 4 | (uint32_t)ui->batt_low << 5 |
                         (ui->batt_low ? (ui->now / 500u & 1u) << 6 : 0u) | (ui->batt_charging ? (ui->now / 400u % 4u) << 8 : 0u));
    mix(&sig[1], ui->acc_lane | (uint32_t)ui->mute_mode << 1);
    mix(&sig[1], chord_board(ui) ? 0x0c000000u | track_of(ui)->chord : 0u);
    if (ui->overview && punch_shown(ui))   /* the tiles' animation, ~12 frames a second (N10) */
        mix(&sig[1], 0x70000000u | punch_shown(ui) | (ui->now / 80u) << 8 | (uint32_t)e->punch << 24 | (uint32_t)e->punch_div[3] << 16);
    mix(&sig[2], ui->mute_mode | (uint32_t)ui->fill_edit << 1 | (uint32_t)e->drums.fill_now << 2 | (uint32_t)e->drums.fill_auto << 3 |
                 (uint32_t)(e->drums.fill_auto ? e->drums.bars % e->drums.fill_auto : 0) << 10);
    mix(&sig[1], bars_overlay(ui) ? 0x40000000u | ui->bars_shown | (uint32_t)ui->bars_loop << 8 : 0u);
    if (loop_overlay(ui)) {   /* docs/adr/0058 */
        unsigned bar, bars, state;
        el_live_status(ui->area - 1u, &bar, &bars, &state);
        mix(&sig[1], 0x20000000u | bar | bars << 8 | state << 16);
    }
    mix(&sig[1], step_overlay(ui) ? 0x80000000u | ui->sh_step | ui->sh_cond << 8 | (uint32_t)ui->sh_prob << 12 | (uint32_t)ui->sh_show_prob << 16 |
                                      (uint32_t)((ui->sh_pitch + 16) & 31) << 17 | (uint32_t)ui->sh_vol << 22 | (uint32_t)ui->sh_lock << 25 : 0u);
    mix(&sig[0], (uint32_t)(uint16_t)ui->load | (uint32_t)ui->load_drops << 16);
    for (unsigned a = 0; a < EL_AREAS; ++a)
        mix(&sig[0], (uint32_t)area_muted(ui, a) | (uint32_t)(a ? e->track[a - 1].recording : m->recording) << 1);
    mix(&sig[1], ui->area | ui->overview << 3 | (uint32_t)playing << 4 | (uint32_t)ui->part << 8);
    mix(&sig[1], ui->options | (uint32_t)ui->opt_item << 1);
    if (ui->options) {
        for (unsigned i = 0; i < EL_AREAS; ++i) mix(&sig[1], e->midi_channel[i]);
        for (unsigned i = 0; i < EL_OPTIONS; ++i) mix(&sig[1], e->option[i] | i << 8);
        mix(&sig[1], (uint32_t)(int)(-e->mix.gain_reduction_db * 6.0f));
        mix(&sig[1], ui->batt_raw | (uint32_t)ui->batt_valid << 16);
    }
    mix(&sig[1], (uint32_t)(playing ? ui->show_pos[0] : 0xff) | (uint32_t)m->current << 8);
    if (ui->overview) {
        mix(&sig[1], m->revision | m->mute << 8);
        for (unsigned a = 0; a < EL_AREAS; ++a) {
            const uint8_t *links; unsigned at, chain = area_chain(ui, a, &links, &at);
            mix(&sig[1], area_slot(ui, a, 0) | area_slot(ui, a, 1) << 4 | a << 8 | chain << 12 | at << 16 |
                         (uint32_t)(links[0] | links[1] << 2 | links[2] << 4 | links[3] << 6) << 20);
        }
        for (unsigned t = 0; t < EL_TRACKS; ++t) {
            mix(&sig[1], e->track[t].revision ^ e->track[t].preset << 20 ^ e->track[t].level_value << 12);
            mix(&sig[1], ui->show_pos[1 + t]);
        }
        mix(&sig[1], m->level_value);
    } else if (ui->area == EL_AREA_BEAT) {
        const dr_pattern_t *p = &m->pattern[m->current];
        mix(&sig[1], m->revision | (uint32_t)m->mute << 8 | (uint32_t)m->solo << 20);
        mix(&sig[1], shown_step_page(ui, p->length, ui->show_pos[0], playing) | (uint32_t)p->length << 4 | (uint32_t)p->swing << 12);
        if (ui->fill_edit) {
            const dr_fill_t *f = &m->fill[m->current];
            mix(&sig[1], 0xf1110000u | f->accent);
            for (unsigned i = 0; i < DR_PARTS; ++i) mix(&sig[1], f->hit[i] | (uint32_t)f->roll[i] << 16);
        }
    } else if (in_editor(ui)) {
        st_track_t *t = track_of(ui);
        unsigned section, page;
        ed_position(ui, &section, &page);
        mix(&sig[1], 0x5eed0000u | section | page << 4 | (uint32_t)t->part.engine << 8 | (uint32_t)t->preset << 12 | (uint32_t)t->muted << 24);
        mix(&sig[1], ui->sound_save | (uint32_t)ui->sound_slot << 1 | (uint32_t)ui->name_cursor << 8 | (uint32_t)ui->user_cached << 16);
        for (unsigned i = 0; i < EL_SOUND_NAME; ++i) mix(&sig[1], (uint8_t)ui->sound_name[i]);
        const ed_section_t *sec = ed_section(t->part.engine, section);
        for (unsigned i = 0; i < sec->count; ++i) mix(&sig[1], syn_values(&t->part)[sec->param[i]]);
        /* The filter picture follows the LFO: repaint in 1/16 steps of it. */
        if (sec->kind == ED_VCF && ed_vcf_lfo_octaves(&t->part) > 0.0f)
            mix(&sig[1], (uint32_t)(int)((ed_lfo_value(&t->part) + 1.0f) * 8.0f));
    } else {
        st_track_t *t = track_of(ui);
        const st_pattern_t *p = &t->pattern[t->current];
        mix(&sig[1], t->revision ^ (uint32_t)t->preset << 20);
        mix(&sig[1], (uint32_t)(playing ? ui->show_pos[ui->area] : 0xff) | (uint32_t)t->current << 8 | (uint32_t)t->chord << 16);
        mix(&sig[1], shown_step_page(ui, p->length, ui->show_pos[ui->area], playing) | (uint32_t)p->length << 4 | (uint32_t)p->gate << 12 | (uint32_t)p->rate << 24);
        mix(&sig[1], ui->step_mode[ui->area] | (uint32_t)ui->cursor[ui->area] << 4 | (uint32_t)(ui->octave[ui->area] + 8) << 12);
        mix(&sig[1], t->arp.v[ARP_ON] | (uint32_t)t->arp.v[ARP_HOLD] << 1);
        for (unsigned s = 0; s < p->length; ++s)
            mix(&sig[1], p->step[s].note | (uint32_t)p->step[s].flags << 8 | (uint32_t)p->step[s].chord << 16 | (uint32_t)p->step[s].len << 24);
    }
    mix(&sig[2], ui->area | ui->overview << 3 | ui->hold << 4 | (uint32_t)ui->part << 8 | (uint32_t)ui->page[ui->area] << 16 |
                 (uint32_t)ui->editor << 24 | (uint32_t)ui->ed_section[ui->area] << 25);
    mix(&sig[2], ui->ed_page[ui->area] | (uint32_t)ui->sound_save << 8 | (uint32_t)ui->name_cursor << 9 |
                 (uint32_t)ui->options << 20 | (uint32_t)e->option[EL_OPT_HINTS] << 21);
    if (synth_area(ui))
        mix(&sig[2], ui->transpose_mode[ui->area] | (uint32_t)(uint8_t)track_of(ui)->transpose << 8 | (uint32_t)ui->rec_fresh << 16 |
                     (uint32_t)track_of(ui)->recording << 17 | (uint32_t)e->transport.running << 18 |
                     (uint32_t)e->option[EL_OPT_REC_STEP] << 19);
    if (ui->sound_save) mix(&sig[2], (uint8_t)ui->sound_name[ui->name_cursor]);
    if (ui->options)
        for (unsigned i = 0; i < EL_PROF_STAGES; ++i) mix(&sig[2], ui->prof[i] | i << 8 | (uint32_t)ui->prof_valid << 16);
    mix(&sig[2], ui->engine->fx.v[FX_DIST_MODE] | (uint32_t)ui->engine->fx.v[FX_DIST_TONE] << 8 | (uint32_t)ui->engine->fx.v[FX_DIST_DRIVE] << 16);
    mix(&sig[2], ((ui->notice && (int32_t)(ui->now - ui->notice_until) < 0) ? ui->notice_id : 0) | (uint32_t)ui->ask << 30);
    for (unsigned i = 0; i < 4; ++i) {
        knob_t k = knob(ui, i);
        mix(&sig[2], (uint32_t)k.value | (uint32_t)knob_phase(ui, i) << 28);
    }
    mix(&sig[2], lock_knobs(ui) ? 0x40000000u | (uint32_t)((ui->sh_pitch + 16) & 31) | (uint32_t)ui->sh_vol << 5 : 0u);
    unsigned a = ui->overview ? 0 : ui->area;
    mix(&sig[2], ui->gen_style[a] | (uint32_t)ui->gen_density[a] << 8 | (uint32_t)ui->gen_keep << 16);
    if (synth_area(ui))
        mix(&sig[2], ui->step_mode[ui->area] | (uint32_t)track_of(ui)->chord << 4 | (uint32_t)ui->cursor[ui->area] << 8 |
                     (uint32_t)track_of(ui)->arp.v[ARP_HOLD] << 20);
    if (synth_area(ui) && ui->step_mode[ui->area]) {   /* the step's values in the footer (U7) */
        const st_step_t *st = &track_of(ui)->pattern[track_of(ui)->current].step[ui->cursor[ui->area] % ST_STEPS];
        mix(&sig[2], st->note | (uint32_t)st->flags << 8 | (uint32_t)st->chord << 16);
    }
}

static void mark_dirty(el_ui_t *ui)
{
    uint32_t sig[4];
    /* Rows 0-31 header, 16-191 main, 192-239 footer, in GFX_BAND rows; the corner figure's rows. The start
     * animation (intro) mixes into the header's signature and repaints everything. */
    static const uint32_t bands[4] = {
        (uint32_t)(((1ull << (32 / GFX_BAND)) - 1u)),
        (uint32_t)(((1ull << (192 / GFX_BAND)) - 1u) & ~((1ull << (16 / GFX_BAND)) - 1u)),
        (uint32_t)(((1ull << GFX_BANDS) - 1u) & ~((1ull << (192 / GFX_BAND)) - 1u)),
        (uint32_t)(((1ull << ((ANIM_Y + ANIM_H + GFX_BAND - 1) / GFX_BAND)) - 1u) & ~((1ull << (ANIM_Y / GFX_BAND)) - 1u))};
    /* The sequencer's steps for the screen: taken only when the main area
     * has been painted completely. Painted band by band over several passes,
     * a step that moved meanwhile would show the lower bands one step on. */
    if (!(ui->dirty & bands[1])) {
        ui->show_pos[0] = ui->engine->drums.pos;
        for (unsigned t = 0; t < EL_TRACKS; ++t) ui->show_pos[1 + t] = (uint8_t)ui->engine->track[t].pos;
    }
    signatures(ui, sig);
    for (unsigned i = 0; i < 4; ++i)
        if (sig[i] != ui->sig[i]) { ui->dirty |= i == 0 && ui->intro ? (uint32_t)((1ull << GFX_BANDS) - 1u) : bands[i]; ui->sig[i] = sig[i]; }
}

/* ---- LEDs ---------------------------------------------------------------------- */

/* fm1_led_set(key, EL_LED_DIM): about half bright. Our platform dims
 * (fm1/el_app.c); FM1 Open's SDK knows only on and off, there it is on. */
#if defined(EL_PLATFORM) || defined(FM1_HOST_TEST)
#define EL_LED_DIM 2
#else
#define EL_LED_DIM 1
#endif

static void update_leds(el_ui_t *ui)
{
    el_engine_t *e = ui->engine;
    const dr_machine_t *m = &e->drums;
    int playing = e->transport.running && m->playing;
    /* Function buttons (docs/adr/0020): all lit, so they can be found; a
     * state that is on blinks instead (the LEDs know only on and off):
     * PLAY with the quarter notes, REC fast, ARP / SEQ / EDIT and the page
     * shown on OCT- / OCT+ slowly, SAVE fast while a sound is being named.
     * The area buttons (FX / SEL / ENV / LFO, HOME): the chosen one full,
     * the others dimmed to about half; OCT- / OCT+ blink when the keys'
     * octave is at its end. */
    uint64_t leds = (1ull << BTN_COUNT) - 1u, blink = 0, dim = 0, key_dim = 0;
    int slow = (ui->now / 400u) & 1u, fast = (ui->now / 125u) & 1u;
    if (playing) {
        /* N4: PLAY green while the groove runs (the button's second LED), dark
         * for the second half of each quarter; the white LED off meanwhile */
        uint32_t step = e->transport.step ? e->transport.step - 1u : 0u;   /* the step sounding now */
        if ((step & 3u) < 2u) leds |= 1ull << EL_LED_PLAY_GREEN;
        blink |= 1ull << BTN_PLAY;
    }
    int recording = m->recording || e->track[0].recording || e->track[1].recording || e->track[2].recording ||
                    (EL_LIVE_LOOP && (el_live_busy(0) || el_live_busy(1) || el_live_busy(2)));
    if (recording && fast) blink |= 1ull << BTN_REC;
    if (!recording) dim |= 1ull << BTN_REC;   /* N5: dimmed until it records */
    if (!e->transport.running) dim |= 1ull << BTN_PLAY;   /* N4: dimmed while stopped (the LEDs have no colour) */
    if (((synth_area(ui) && track_of(ui)->arp.v[ARP_ON]) || (ui->hold & HOLD_GEN)) && slow) blink |= 1ull << BTN_ARP;
    if (synth_area(ui) && ui->step_mode[ui->area] && !ui->editor && slow)
        blink |= 1ull << BTN_SEQ;
    if (in_editor(ui) && slow) blink |= 1ull << BTN_EDIT;
    if (ui->mute_mode && !ui->overview && ui->area == EL_AREA_BEAT && slow) blink |= 1ull << BTN_GLO;   /* N13 */
    if (!ui->overview && ui->area == EL_AREA_BEAT && ((m->fill_now && playing && fast) || (ui->fill_edit && slow))) blink |= 1ull << BTN_SEQ;   /* N12 */
    if (ui->sound_save && fast) blink |= 1ull << BTN_SAVE;
    dim |= (1ull << BTN_FX | 1ull << BTN_SEL | 1ull << BTN_ENV | 1ull << BTN_LFO | 1ull << BTN_HOME) &
          ~(1ull << (ui->overview ? BTN_HOME : BTN_FX + ui->area));
    if (!ui->overview && synth_area(ui) && !ui->step_mode[ui->area]) {
        /* OCT -/+ dark at the area's own octave; one down (up) faint, further full,
         * blinking at the end (feedback 12.11.) */
        int d = ui->octave[ui->area] - home_octave[ui->area];
        leds &= ~(1ull << BTN_OCT_DOWN | 1ull << BTN_OCT_UP);
        if (d < 0) { leds |= 1ull << BTN_OCT_DOWN; if (d == -1) dim |= 1ull << BTN_OCT_DOWN; }
        if (d > 0) { leds |= 1ull << BTN_OCT_UP; if (d == 1) dim |= 1ull << BTN_OCT_UP; }
        if (slow && ui->octave[ui->area] <= EL_OCT_MIN) blink |= 1ull << BTN_OCT_DOWN;
        if (slow && ui->octave[ui->area] >= EL_OCT_MAX) blink |= 1ull << BTN_OCT_UP;
    }
    if (ui->overview) {
        /* The slot each area plays; the one it switches to blinks. While a
         * punch-in with a value is held: its value instead. */
        unsigned n = ui->punch_last;
        int value_leds = n < EL_PUNCHES && ui->punch_key[n] && el_punch_value_name(n, 0) &&
                         (BIT(n) != EL_PUNCH_REPEAT || (e->punch & EL_PUNCH_REPEAT));
        if (value_leds) leds |= 1ull << (14u + white_keys[e->punch_div[n]]);
        for (unsigned a = 0; a < EL_AREAS && !value_leds; ++a) {
            unsigned now = area_slot(ui, a, 0), next = area_slot(ui, a, 1);
            const uint8_t *links; unsigned at, chain = area_chain(ui, a, &links, &at);
            for (unsigned i = 0; i < chain; ++i) {   /* the chain's slots dimmed (S16), the one playing full */
                uint64_t bit = 1ull << (14u + white_keys[a * 4u + links[i]]);
                leds |= bit;
                if (links[i] != now) key_dim |= bit;
            }
            if (chain) continue;
            leds |= 1ull << (14u + white_keys[a * 4u + now]);
            if (next != now && (ui->now / 250u) & 1u) leds |= 1ull << (14u + white_keys[a * 4u + next]);
        }
        for (unsigned a = 0; a < EL_AREAS; ++a)
            if (!area_muted(ui, a)) leds |= 1ull << (14u + black_keys[a]);
        for (unsigned i = 0; i < EL_PUNCHES; ++i)
            if (e->punch & BIT(i)) leds |= 1ull << (14u + black_keys[EL_AREAS + i]);
    } else if (ui->area == EL_AREA_BEAT) {
        const dr_pattern_t *p = &m->pattern[m->current];
        unsigned page = ui->step_page[0];
        if (p->length > 16 && page && slow) blink |= 1ull << BTN_OCT_DOWN;   /* N2: OCT- the page (blinks on 17-32) */
        if (ui->preview_off) dim |= 1ull << BTN_OCT_UP;                     /* OCT+ the preview: full on, dimmed off */
        for (unsigned i = 0; i < UI_WHITE; ++i) {
            unsigned s = i + page * 16u;
            if (s >= p->length) continue;
            /* the accent row chosen (11th black key) or EDIT held: the accents; else the part's hits */
            int on = ((ui->hold & HOLD_EDIT) || (ui->acc_lane && !(ui->hold & HOLD_GLO))) ? (p->accent >> s) & 1u :
                     (ui->hold & HOLD_GLO) ? (p->roll[ui->part] >> s) & 1u : (p->hit[ui->part] >> s) & 1u;
            if (ui->fill_edit) {   /* the fill's bar (N12) */
                const dr_fill_t *f = &m->fill[m->current];
                on = ((ui->hold & HOLD_EDIT) || (ui->acc_lane && !(ui->hold & HOLD_GLO))) ? (f->accent >> i) & 1u :
                     (ui->hold & HOLD_GLO) ? (f->roll[ui->part] >> i) & 1u : (f->hit[ui->part] >> i) & 1u;
            }
            if (playing && m->pos == s) on = !on;
            if (on) leds |= 1ull << (14u + white_keys[i]);
            else if (i % 4u == 0) { leds |= 1ull << (14u + white_keys[i]); key_dim |= 1ull << (14u + white_keys[i]); }   /* the beats 1 5 9 13 faintly, to find the steps (feedback 12.11.) */
        }
        for (unsigned k = 0; k < UI_BLACK; ++k) {
            int part = beat_part(ui, (int)k);
            if (part < 0) continue;
            if (ui->mute_mode && !(ui->hold & HOLD_GLO)) {
                /* N13: full = plays and has hits, dimmed = nothing recorded, blinking = muted */
                uint64_t bit = 1ull << (14u + black_keys[k]);
                if (m->mute & BIT(part)) { if (slow) leds |= bit; }
                else { leds |= bit; if (!p->hit[part]) key_dim |= bit; }
                continue;
            }
            int on = (ui->hold & HOLD_GLO) ? !(m->mute & BIT(part)) : part == ui->part;
            if (on) leds |= 1ull << (14u + black_keys[k]);
        }
    } else {
        st_track_t *t = track_of(ui);
        const st_pattern_t *p = &t->pattern[t->current];
        int tplay = playing && t->playing;
        if (ui->step_mode[ui->area] && !ui->editor) {
            unsigned page = ui->step_page[ui->area];
            if (p->length > 16 && slow) blink |= 1ull << (page ? BTN_OCT_UP : BTN_OCT_DOWN);
            for (unsigned i = 0; i < UI_WHITE; ++i) {
                unsigned s = i + page * 16u;
                if (s >= p->length) continue;
                int on = (ui->hold & HOLD_EDIT) ? (p->step[s].flags & ST_ACCENT) != 0 :
                         (ui->hold & HOLD_GLO) ? (p->step[s].flags & ST_TIE) != 0 : (p->step[s].flags & ST_ON) != 0;
                if (tplay && t->pos == s) on = !on;
                if (on) leds |= 1ull << (14u + white_keys[i]);
            }
        } else if (chord_board(ui)) {
            /* GLO held: the chord choice on white keys 1-9, the active one full */
            unsigned active = t->chord <= MKS_CHORDS ? t->chord : 0;
            for (unsigned i = 0; i <= MKS_CHORDS; ++i) {
                uint64_t bit = 1ull << (14u + white_keys[i]);
                leds |= bit;
                if (i != active) key_dim |= bit;
            }
        } else {
            /* KEYS: light the keys of the notes the sequence is playing. */
            int base = 53 + 12 * ui->octave[ui->area];
            for (unsigned i = 0; i < t->sounding_count; ++i) {
                int k = t->sounding[i] - base;
                if (k >= 0 && k < UI_KEYS) leds |= 1ull << (14u + (unsigned)k);
            }
            for (unsigned k = 0; k < UI_KEYS; ++k) if (ui->key_note[k] != 0xff) leds |= 1ull << (14u + k);
        }
    }
    leds &= ~blink;
    dim |= key_dim;
    dim &= leds;
    uint64_t changed = ui->leds_valid ? (leds ^ ui->leds) | (dim ^ ui->leds_dim) : ~0ull;
    for (unsigned i = 0; i <= EL_LED_PLAY_GREEN; ++i)
        if (changed & (1ull << i)) fm1_led_set(i, (dim >> i) & 1u ? EL_LED_DIM : (int)((leds >> i) & 1u));
    ui->leds = leds;
    ui->leds_dim = dim;
    ui->leds_valid = 1;
}

/* ---- drawing ------------------------------------------------------------------ */

/* Battery (ADR 0065, U19, the framework's gm_batt.h): 13 x 7 pixels in the header between the beat's name (at most 10
 * characters, up to x 64) and the tempo (x 150), on every page; drawn as gm_batt_draw does. Three bars from the
 * thresholds of the original firmware (gm_batt.level); charging: green, the bars run up; empty and not charging: red,
 * blinking once a second. Hidden without a valid reading. */
enum { BATT_X = 128, BATT_Y = 19 };
static void draw_battery(el_ui_t *ui, gfx_band_t *b)
{
    if (!ui->batt_valid) return;
    if (ui->batt_low && (ui->now / 500u & 1u)) return;
    uint16_t c = ui->batt_charging ? GREEN : ui->batt_low ? RED : DIM;
    int level = ui->batt_level > 3 ? 3 : ui->batt_level;
    int f = ui->batt_charging && level < 3 ? (int)((ui->now / 400u) % (unsigned)(4 - level)) + level : level;
    if (f > 3) f = 3;
    gfx_frame(b, BATT_X, BATT_Y, 11, 7, c);
    gfx_fill(b, BATT_X + 11, BATT_Y + 2, 2, 3, c);
    for (int k = 0; k < f; ++k) gfx_fill(b, BATT_X + 2 + k * 3, BATT_Y + 2, 2, 3, c);   /* bars 2 px, 1 px apart */
}
static void draw_header(el_ui_t *ui, gfx_band_t *b)
{
    el_engine_t *e = ui->engine;
    const dr_machine_t *m = &e->drums;
    char text[40], bpm[12];
    gfx_fill(b, 0, 0, GFX_W, HEADER_H, PANEL);
    for (unsigned a = 0; a < EL_AREAS; ++a) {
        int x = (int)a * 60, active = !ui->overview && ui->area == a, muted = area_muted(ui, a);
        uint16_t color = muted ? DIM : area_color[a];
        if (active) gfx_fill(b, x + 1, 0, 58, 15, color);
        else gfx_fill(b, x + 1, 13, 58, 2, color);
        gfx_text(b, x + 6, 3, area_tabs[a], active ? BACK : color, 1);
        char slot[2] = {(char)('A' + area_slot(ui, a, 1)), 0};   /* slot it plays (or switches to) */
        gfx_text(b, x + 34, 3, slot, active ? BACK : area_slot(ui, a, 1) != area_slot(ui, a, 0) ? AMBER : color, 1);
        if (muted) gfx_text(b, x + 46, 3, "M", active ? BACK : RED, 1);
        else if (a ? e->track[a - 1].recording : m->recording) gfx_fill(b, x + 48, 4, 6, 6, RED);
    }
    (void)text;
    gfx_text(b, 4, 19, m->pattern[m->next].name, TEXT, 1);   /* the beat's style */
    unsigned x10 = (unsigned)(e->transport.bpm * 10.0f + 0.5f);
    if (x10 % 10) el_snprintf(bpm, sizeof bpm, "%u.%u", x10 / 10, x10 % 10);
    else el_snprintf(bpm, sizeof bpm, "%u", x10 / 10);
    gfx_text(b, 150, 19, bpm, TEXT, 1);
    if (ui->load >= 0 && !ui->overview) {
        /* CPU load: green with headroom, amber near the limit, red from
         * 88 % (the SDK drops a block that is not ready after 7/8 of its
         * time; the sequencer then slows down) or when blocks were dropped. */
        char load[8];
        el_snprintf(load, sizeof load, "%d%%", ui->load > 999 ? 999 : ui->load);
        gfx_text(b, 180, 19, load, ui->load_drops || ui->load >= 88 ? RED : ui->load >= 70 ? AMBER : GREEN, 1);
    } else
        gfx_text(b, 186, 19, ui->overview ? "HOME" : "", AMBER, 1);
    int playing = e->transport.running && m->playing;
    gfx_text(b, 212, 19, playing ? "PLAY" : "STOP", playing ? GREEN : DIM, 1);
    draw_battery(ui, b);
}

static void draw_beat(el_ui_t *ui, gfx_band_t *b)
{
    const dr_machine_t *m = &ui->engine->drums;
    const dr_pattern_t *p = &m->pattern[m->current];
    /* Editing the fill (N12): its bar in the grid instead of the groove. */
    static dr_pattern_t fill_view;
    if (ui->fill_edit) {
        const dr_fill_t *f = &m->fill[m->current];
        fill_view = *p;
        fill_view.length = DR_FILL_STEPS;
        for (unsigned i = 0; i < DR_PARTS; ++i) { fill_view.hit[i] = f->hit[i]; fill_view.roll[i] = f->roll[i]; }
        fill_view.accent = f->accent;
        p = &fill_view;
        ui->step_page[0] = 0;
    }
    unsigned base = ui->step_page[0] * 16u, shown = p->length > base ? p->length - base : 0;
    int playing = ui->engine->transport.running && m->playing;
    unsigned pos = playing ? ui->show_pos[0] : 0xffu;
    if (ui->fill_edit && pos != 0xffu) pos %= DR_FILL_STEPS;
    if (shown > 16) shown = 16;
    for (unsigned row = 0; row < UI_PARTS; ++row) {
        unsigned part = ui_parts[row];
        int y = GRID_Y + (int)row * CELL;
        if (!gfx_touches(b, y, CELL)) continue;
        int muted = (m->mute >> part) & 1u || m->muted;
        if (part == ui->part && !ui->acc_lane) gfx_fill(b, 0, y - 1, GRID_X - 2, CELL, 0x3186);
        gfx_text(b, 3, y + 1, dr_part_names[part], muted ? FAINT : part == ui->part && !ui->acc_lane ? TEXT : DIM, 1);
        if ((m->mute >> part) & 1u) gfx_text(b, 17, y + 1, "M", RED, 1);
        for (unsigned i = 0; i < 16; ++i) {
            int x = GRID_X + (int)i * CELL;
            unsigned s = base + i;
            if (i >= shown) { gfx_fill(b, x + 4, y + 4, 3, 3, PANEL); continue; }
            gfx_fill(b, x, y, CELL - 2, CELL - 2, s == pos ? 0x52aa : (i & 3u) == 0 ? 0x31a6 : GRID);
            if ((p->hit[part] >> s) & 1u) {
                uint16_t c = muted ? DIM : part_color[part];
                if ((p->accent >> s) & 1u) gfx_fill(b, x, y, CELL - 2, CELL - 2, c);
                else gfx_fill(b, x + 2, y + 2, CELL - 6, CELL - 6, c);
                if ((p->roll[part] >> s) & 1u) gfx_fill(b, x + 4, y + 4, 3, 3, BACK);
                if (!ui->fill_edit && (dr_cond(m, m->current, part, s) || dr_prob(m, m->current, part, s))) gfx_fill(b, x, y, 4, 2, TEXT);   /* not every pass (ADR 0025) */
                if (!ui->fill_edit && (dr_pitch(m, m->current, part, s) || dr_vol(m, m->current, part, s))) gfx_fill(b, x, y + CELL - 4, 4, 2, AMBER);   /* a pitch or level lock (ADR 0028) */
            }
        }
    }
    if (gfx_touches(b, ACC_Y, 8)) {
        if (ui->acc_lane) gfx_fill(b, 0, ACC_Y - 1, GRID_X - 2, 8, 0x3186);
        gfx_text(b, 3, ACC_Y, "AC", ui->acc_lane ? TEXT : DIM, 1);
        for (unsigned i = 0; i < shown; ++i)
            if ((p->accent >> (base + i)) & 1u) gfx_fill(b, GRID_X + (int)i * CELL, ACC_Y + 1, CELL - 2, 5, AMBER);
    }
}

static void draw_intro(el_ui_t *ui, gfx_band_t *b)
{
#if EL_ANIM
    unsigned f = (ui->now - ui->intro_t0) / 120u;   /* the loop once (16 x 120 ms), the last picture stays */
    el_spr_draw(b, &spr_ramen_big, f < ANIM_FRAMES ? f : ANIM_FRAMES - 1u, (GFX_W - 108) / 2, 34);
    if (gfx_touches(b, 158, 16)) gfx_text(b, (GFX_W - gfx_text_width("FM1-ELECTRO", 2)) / 2, 158, "FM1-ELECTRO", AMBER, 2);
    if (gfx_touches(b, 184, 8)) gfx_text(b, (GFX_W - gfx_text_width("V" EL_VERSION, 1)) / 2, 184, "V" EL_VERSION, DIM, 1);
#else
    (void)ui; (void)b;
#endif
}

static void draw_synth(el_ui_t *ui, gfx_band_t *b)
{
    el_engine_t *e = ui->engine;
    st_track_t *t = track_of(ui);
    const st_pattern_t *p = &t->pattern[t->current];
    uint16_t color = t->muted ? DIM : area_color[ui->area];
    char text[48];
    int playing = e->transport.running && t->playing;
    unsigned base = ui->step_page[ui->area] * 16u, pos = playing ? ui->show_pos[ui->area] : 0xffu;
    unsigned shown = p->length > base ? p->length - base : 0;
    if (shown > 16) shown = 16;
    gfx_text(b, 4, 35, sound_label(ui, t->preset), color, 2);
    if (4 + gfx_text_width(sound_label(ui, t->preset), 2) < 130)   /* a long name (U01 ...) keeps the room */
        gfx_text(b, 134, 39, syn_engine_names[t->part.engine], DIM, 1);
    if (ui->step_mode[ui->area]) el_snprintf(text, sizeof text, "STEP%s", p->length > 16 ? (base ? " 2/2" : " 1/2") : "");
    else if (ui->transpose_mode[ui->area]) el_snprintf(text, sizeof text, "TRANSP %+d", t->transpose);
    else el_snprintf(text, sizeof text, "%s O%+d", t->arp.v[ARP_ON] ? (t->arp.v[ARP_HOLD] ? "ARP-H" : "ARP") : "KEYS",
                  ui->octave[ui->area]);
    if (t->transpose && !ui->transpose_mode[ui->area]) {   /* a kept transposition stays in sight (N27) */
        size_t l = 0;
        while (text[l]) ++l;
        el_snprintf(text + l, sizeof text - l, " T%+d", t->transpose);
    }
    gfx_text(b, GFX_W - 4 - gfx_text_width(text, 1), 39, text,
             ui->step_mode[ui->area] || t->arp.v[ARP_ON] || ui->transpose_mode[ui->area] || t->transpose ? AMBER : DIM, 1);

    /* Piano roll: the pattern's note range, at least one octave. */
    int lo = 127, hi = 0;
    for (unsigned s = 0; s < p->length; ++s)
        if (p->step[s].flags & ST_ON) {
            int top = p->step[s].note;
            if (ST_CHORD_TYPE(p->step[s].chord)) top += 26;
            if (p->step[s].note < lo) lo = p->step[s].note;
            if (top > hi) hi = top;
        }
    if (lo > hi) { lo = t->last_note - 6; hi = t->last_note + 6; }
    if (hi - lo < 12) { int mid = (lo + hi) / 2; lo = mid - 6; hi = mid + 6; }
    int range = hi - lo + 1;
    if (gfx_touches(b, ROLL_Y, ROLL_H)) {
        gfx_fill(b, GRID_X, ROLL_Y, 16 * CELL - 2, ROLL_H, 0x0861);
        for (int n = lo; n <= hi; ++n)
            if (n % 12 == 0) {
                int y = ROLL_Y + ROLL_H - 1 - (n - lo) * ROLL_H / range;
                gfx_fill(b, GRID_X, y, 16 * CELL - 2, 1, FAINT);
                note_name(text, sizeof text, n);
                gfx_text(b, 2, y - 3, text, DIM, 1);
            }
        /* Few long steps (chord sequences) get wide columns with the chord name. */
        int col = shown && shown < 16 ? (16 * CELL) / (int)shown : CELL;
#if EL_ANIM   /* the highlights, then the figure, then the notes (on top of both) */
        for (unsigned i = 0; i < shown; ++i) {
            unsigned s = base + i;
            int x = GRID_X + (int)i * col;
            if (s == pos) gfx_fill(b, x, ROLL_Y, col - 2, ROLL_H, 0x2945);
            if (ui->step_mode[ui->area] && s == ui->cursor[ui->area]) gfx_frame(b, x - 1, ROLL_Y, col, ROLL_H, AMBER);
        }
        if (anim_corner_on(ui)) el_spr_draw(b, &spr_ramen, anim_frame(ui), ANIM_X, ANIM_Y);
#endif
        for (unsigned i = 0; i < shown; ++i) {
            unsigned s = base + i;
            int x = GRID_X + (int)i * col;
#if !EL_ANIM
            if (s == pos) gfx_fill(b, x, ROLL_Y, col - 2, ROLL_H, 0x2945);
            if (ui->step_mode[ui->area] && s == ui->cursor[ui->area]) gfx_frame(b, x - 1, ROLL_Y, col, ROLL_H, AMBER);
#endif
            const st_step_t *st = &p->step[s];
            if (!(st->flags & ST_ON)) continue;
            int16_t notes[MKS_CHORD_NOTES];
            unsigned count = st_chord_notes(st->note, st->chord, notes);
            for (unsigned k = 0; k < count; ++k) {
                int y = ROLL_Y + ROLL_H - 1 - (notes[k] - lo) * ROLL_H / range - 3;
                int w = (st->flags & ST_TIE) ? col : col - 2;
                if (st->len) {   /* a recorded note as long as it was held (N6), up to the roll's end */
                    w = (int)st->len * col / (2 << (p->rate < ST_RATES ? p->rate : 0)) - 1;
                    if (w < 2) w = 2;
                    if (x + w > GRID_X + 16 * CELL - 2) w = GRID_X + 16 * CELL - 2 - x;
                }
                /* Root bright when accented, chord tones and plain notes dimmer. */
                uint16_t c = k == 0 && (st->flags & ST_ACCENT) ? color : (uint16_t)((color >> 1) & 0x7bef);
                gfx_fill(b, x, y, w, 5, c);
            }
            if (ST_COND(st->flags) || ST_PROB(st)) gfx_fill(b, x, ROLL_Y + ROLL_H - 3, 4, 2, TEXT);   /* not every pass (ADR 0025) */
            if (col >= 30 && ST_CHORD_TYPE(st->chord)) {
                char label[12];
                note_name(label, sizeof label, st->note);
                gfx_text(b, x + 3, ROLL_Y + 3, label, color, 1);
                gfx_text(b, x + 3, ROLL_Y + 13, mks_chord_names[ST_CHORD_TYPE(st->chord) - 1], DIM, 1);
            }
        }
    }
    /* Step / chord info line. */
    if (ui->step_mode[ui->area]) {
        const st_step_t *st = &p->step[ui->cursor[ui->area]];
        char n[8];
        note_name(n, sizeof n, st->note);
        unsigned type = ST_CHORD_TYPE(st->chord), inv = ST_CHORD_INV(st->chord);
        static const char *const inv_names[3] = {"", " INV1", " INV2"};
        el_snprintf(text, sizeof text, "STEP %02u %s %s%s%s%s%s%s", ui->cursor[ui->area] + 1u, (st->flags & ST_ON) ? n : "---",
                 type ? mks_chord_names[type - 1] : "", type ? inv_names[inv] : "",
                 (st->flags & ST_ACCENT) ? " ACC" : "", (st->flags & ST_TIE) ? " TIE" : "",
                 ST_COND(st->flags) ? " " : "", ST_COND(st->flags) ? cond_names[ST_COND(st->flags) % EL_CONDS] : "");
        if (ST_PROB(st)) { size_t l = 0; while (text[l]) ++l; el_snprintf(text + l, sizeof text - l, " %d%%", el_prob_percent(ST_PROB(st))); }
    } else if (ui->area == EL_AREA_STRINGS) {
        /* Long sequences: show the step length and the whole duration. */
        static const uint8_t ticks[ST_RATES] = {1, 2, 4, 8, 16, 32, 64, 128};
        unsigned sixteenths = p->length * ticks[p->rate < ST_RATES ? p->rate : 0];
        el_snprintf(text, sizeof text, "%u x %s = %u BARS  CHORD %s", p->length, st_rate_names[p->rate < ST_RATES ? p->rate : 0],
                 (sixteenths + 15u) / 16u, t->chord ? mks_chord_names[ST_CHORD_TYPE(t->chord) - 1] : "OFF");
    } else {
        el_snprintf(text, sizeof text, "LEN %u  GATE %u%%", p->length, p->gate);
    }
    gfx_text(b, 4, 176, text, TEXT, 1);
    /* REC mode, red while recording. */
    int step = rec_step_mode(ui);
    gfx_text(b, step ? 182 : 194, 176, step ? "REC 101" : "REC LIVE", t->recording ? RED : DIM, 1);
}

/* OPTIONS: one line per setting, the chosen one highlighted. */
static void draw_options(el_ui_t *ui, gfx_band_t *b)
{
    if (gfx_touches(b, 34, 10)) {
        gfx_text(b, 4, 34, "OPTIONS", AMBER, 1);
        if (ui->batt_valid || ui->batt_raw) {   /* the battery's raw ADC value, to set its limits on the device (ADR 0065) */
            char bat[12];
            el_snprintf(bat, sizeof bat, "BAT %u", (unsigned)ui->batt_raw);
            gfx_text(b, 52, 34, bat, DIM, 1);
        }
        /* Master compressor gain reduction, 0 .. -12 dB. */
        float gr = ui->engine->mix.enabled ? -ui->engine->mix.gain_reduction_db : 0.0f;
        int w = (int)(dsp_min(gr, 12.0f) * 6.0f);
        if (ui->clk_pll && !ui->plat) {
            /* The clock, read from the chip (ADR 0019). */
            char clk[32];
            el_snprintf(clk, sizeof clk, "PLL%u S%u=%u T%u", ui->clk_pll, ui->clk_src, ui->clk_sys, ui->clk_timer);
            gfx_text(b, 70, 34, clk, ACCENT, 1);
        } else {
            gfx_text(b, 100, 34, "COMP GR", DIM, 1);
            gfx_fill(b, 150, 35, 72, 6, GRID);
            if (w > 0) gfx_fill(b, 222 - w, 35, w, 6, AMBER);
        }
    }
    for (unsigned i = 0; i < OPT_ITEMS; ++i) {
        enum { PITCH = OPT_ITEMS > 16 ? 8 : 9 };   /* (16 lines in 9 pixels each end above the footer, 17 in 8) */
        int y = 44 + (int)i * PITCH;
        if (!gfx_touches(b, y - 1, PITCH)) continue;
        int on = i == ui->opt_item;
        char value[16];
        opt_text(ui, i, value, sizeof value);
        if (on) gfx_fill(b, 0, y - 1, GFX_W, PITCH, PANEL);
        uint16_t c = i <= OPT_MIDI_BASS ? area_color[i] : TEXT;
        gfx_text(b, 6, y, opt_names[i], on ? c : DIM, 1);
        gfx_text(b, 150, y, value, on ? ACCENT : TEXT, 1);
    }
}

/* Synth editor: sound and engine, then the section tabs and picture. */
static void draw_editor(el_ui_t *ui, gfx_band_t *b)
{
    st_track_t *t = track_of(ui);
    uint16_t color = t->muted ? DIM : area_color[ui->area];
    unsigned section, page;
    ed_position(ui, &section, &page);
    if (gfx_touches(b, 35, 16)) {
        gfx_text(b, 4, 35, sound_label(ui, t->preset), color, 2);
        const char *engine = syn_engine_names[t->part.engine];
        if (4 + gfx_text_width(sound_label(ui, t->preset), 2) < GFX_W - 8 - gfx_text_width(engine, 1))
            gfx_text(b, GFX_W - 4 - gfx_text_width(engine, 1), 39, engine, AMBER, 1);
    }
    if (!ui->sound_save) {
        ed_draw(b, &t->part, section, page, color, 56, FOOT_Y - 6 - 56);
        return;
    }
    /* Storing the sound: slot, what it replaces, the name with its cursor. */
    char text[32];
    user_cache(ui);
    unsigned slot = ui->sound_slot;
    if (gfx_touches(b, 60, 10)) gfx_text(b, 4, 60, "SAVE SOUND TO USER SLOT", AMBER, 1);
    el_snprintf(text, sizeof text, "U%02u", slot + 1u);
    if (gfx_touches(b, 78, 24)) gfx_text(b, 4, 78, text, color, 3);
    if (ui->user_used[slot]) el_snprintf(text, sizeof text, "REPLACES %s", ui->user_name[slot]);
    else el_snprintf(text, sizeof text, "EMPTY");
    if (gfx_touches(b, 108, 10)) gfx_text(b, 4, 108, text, ui->user_used[slot] ? RED : DIM, 1);
    if (gfx_touches(b, 128, 22)) {
        gfx_fill(b, 2, 126, GFX_W - 4, 22, PANEL);
        gfx_text(b, 6, 130, ui->sound_name, TEXT, 2);
        gfx_fill(b, 6 + (int)ui->name_cursor * 12, 147, 10, 2, AMBER);
    }
    if (gfx_touches(b, 160, 10)) gfx_text(b, 4, 160, syn_engine_names[t->part.engine], DIM, 1);
}

/* Live effects held (N10): a tile per punch-in, name and a small animation,
 * side by side over the lower part of HOME. */
static unsigned punch_shown(const el_ui_t *ui)
{
    unsigned bits = ui->engine->punch;
    for (unsigned i = 0; i < EL_PUNCHES; ++i) if (ui->punch_key[i]) bits |= 1u << i;
    return bits & ((1u << EL_PUNCHES) - 1u);
}

enum { PT_Y = 116, PT_H = 70 };
static void draw_punch_tiles(el_ui_t *ui, gfx_band_t *b)
{
    unsigned bits = punch_shown(ui), n = 0;
    if (!bits || !gfx_touches(b, PT_Y, PT_H)) return;
    for (unsigned i = 0; i < EL_PUNCHES; ++i) n += (bits >> i) & 1u;
    static const char *const short_names[EL_PUNCHES] = {"STUT", "THROW", "TAPE", "REPT", "DLY", "CRSH", "PHSR"};
    static const char *const names[EL_PUNCHES] = {"STUTTER", "THROW", "TAPE", "REPEAT", "DELAY", "CRUSH", "PHASER"};
    int gap = 4, w = (GFX_W - 8 - (int)(n - 1u) * gap) / (int)n, x = 4;
    uint32_t t = ui->now;
    gfx_fill(b, 0, PT_Y - 3, GFX_W, PT_H + 6, BACK);
    for (unsigned i = 0; i < EL_PUNCHES; ++i) {
        if (!((bits >> i) & 1u)) continue;
        uint16_t c = ACCENT;
        gfx_frame(b, x, PT_Y, w, PT_H, c);
        const char *name = gfx_text_width(names[i], 1) <= w - 6 ? names[i] : short_names[i];
        gfx_text(b, x + (w - gfx_text_width(name, 1)) / 2, PT_Y + 4, name, TEXT, 1);
        int ax = x + 4, ay = PT_Y + 16, aw = w - 8, ah = PT_H - 22;
        switch (i) {
        case 0: {   /* stutter: bars in time, the lit one moves */
            int lit = (int)(t / 125u) % 4;
            for (int k = 0; k < 4; ++k) gfx_fill(b, ax + k * aw / 4, ay, aw / 4 - 2, ah, k == lit ? c : GRID);
            break;
        }
        case 1:     /* reverb throw: rings going out */
            for (int k = 0; k < 3; ++k) {
                int r = (int)((t / 50u + (uint32_t)k * 7u) % 21u) * (aw < ah ? aw : ah) / 42;
                gfx_frame(b, ax + aw / 2 - r, ay + ah / 2 - r, 2 * r + 1, 2 * r + 1, k ? DIM : c);
            }
            break;
        case 2: {   /* tape stop: the curve sinks */
            int drop = (int)(t % 1200u) * ah / 1200;
            for (int k = 0; k < aw; k += 2) {
                int y = ay + drop * k * k / (aw * aw);
                if (y > ay + ah - 2) y = ay + ah - 2;
                gfx_fill(b, ax + k, y, 2, 2, c);
            }
            break;
        }
        case 3: {   /* repeat: the chosen step, blinking */
            char st[4];
            el_snprintf(st, sizeof st, "%u", (unsigned)ui->engine->punch_div[3] + 1u);
            if ((t / 125u) & 1u || !(ui->engine->punch & EL_PUNCH_REPEAT)) {
                int sc = gfx_text_width(st, 3) <= aw ? 3 : 1;
                gfx_text(b, ax + (aw - gfx_text_width(st, sc)) / 2, ay + (ah - 7 * sc) / 2, st, (ui->engine->punch & EL_PUNCH_REPEAT) ? c : DIM, sc);
            }
            break;
        }
        case 4: {   /* delay: echoes, each lower */
            int off = (int)(t / 60u) % 6;
            for (int k = 0; k < 4; ++k) {
                int hh = ah * (4 - k) / 4, xx = ax + k * aw / 4 + off * aw / 48;
                if (xx + 3 <= ax + aw) gfx_fill(b, xx, ay + ah - hh, 3, hh, k ? DIM : c);
            }
            break;
        }
        case 5:     /* bitcrush: a staircase */
            for (int k = 0; k < 6; ++k) {
                int hh = ah * ((k + (int)(t / 200u)) % 6 + 1) / 6;
                gfx_fill(b, ax + k * aw / 6, ay + ah - hh, aw / 6, hh, (k & 1) ? c : DIM);
            }
            break;
        default: {  /* phaser: a notch moving through */
            int notch = (int)(t / 30u) % (2 * aw);
            if (notch >= aw) notch = 2 * aw - 1 - notch;
            for (int k = 0; k < aw; k += 2) {
                int d = k - notch;
                if (d < 0) d = -d;
                int hh = d < aw / 6 ? ah * d / (aw / 6 + 1) : ah;
                gfx_fill(b, ax + k, ay + ah - hh, 2, hh < 2 ? 2 : hh, c);
            }
            break;
        }
        }
        x += w + gap;
    }
}

static void draw_overview(el_ui_t *ui, gfx_band_t *b)
{
    el_engine_t *e = ui->engine;
    const dr_machine_t *m = &e->drums;
    int playing = e->transport.running && m->playing;
    for (unsigned a = 0; a < EL_AREAS; ++a) {
        int y = GRID_Y + (int)a * 36;
        if (!gfx_touches(b, y, 36)) continue;
        int muted = area_muted(ui, a);
        uint16_t color = muted ? DIM : area_color[a];
        const char *sound = a ? sound_label(ui, e->track[a - 1].preset) : dr_kit_names[m->kit_index];
        unsigned level = a ? e->track[a - 1].level_value : m->level_value;
        gfx_text(b, 4, y + 2, area_names[a], color, 1);
        const uint8_t *links; unsigned at, chain = area_chain(ui, a, &links, &at);
        int sound_x = 74;
        if (chain) {   /* the chain (S16): its slots, the one playing bright */
            for (unsigned i = 0; i < chain; ++i) {
                char one[2] = {(char)('A' + links[i]), 0};
                gfx_text(b, 52 + (int)i * 6, y + 2, one, i == at && links[i] == area_slot(ui, a, 0) ? AMBER : DIM, 1);
            }
            sound_x = el_clampi(52 + (int)chain * 6 + 6, 74, 82);   /* a gap after the letters */
        } else {
            char slot[4] = {(char)('A' + area_slot(ui, a, 0)), 0, 0, 0};
            if (area_slot(ui, a, 1) != area_slot(ui, a, 0)) { slot[1] = '>'; slot[2] = (char)('A' + area_slot(ui, a, 1)); }
            gfx_text(b, 52, y + 2, slot, AMBER, 1);
        }
        gfx_text(b, sound_x, y + 2, sound, muted ? DIM : TEXT, 1);
        if (muted) gfx_text(b, 140, y + 2, "MUTE", RED, 1);
        gfx_fill(b, 170, y + 3, 64, 5, GRID);
        gfx_fill(b, 170, y + 3, (int)(level * 64u / 127u), 5, color);
        unsigned length, pos;
        if (a == 0) length = m->pattern[m->current].length;
        else length = e->track[a - 1].pattern[e->track[a - 1].current].length;
        pos = ui->show_pos[a];   /* held for the whole frame */
        unsigned base = playing && length > 16 ? (pos / 16u) * 16u : 0;
        for (unsigned i = 0; i < 16; ++i) {
            unsigned s = base + i;
            int x = 4 + (int)i * 14, cy = y + 14;
            if (s >= length) continue;
            int on = 0, accent = 0;
            if (a == 0) {
                const dr_pattern_t *p = &m->pattern[m->current];
                for (unsigned part = 0; part < DR_PARTS; ++part) on |= (p->hit[part] >> s) & 1u;
                accent = (p->accent >> s) & 1u;
            } else {
                const st_step_t *st = &e->track[a - 1].pattern[e->track[a - 1].current].step[s];
                on = (st->flags & ST_ON) != 0;
                accent = (st->flags & ST_ACCENT) != 0;
            }
            gfx_fill(b, x, cy, 12, 17, playing && s == pos ? 0x52aa : GRID);
            if (on) gfx_fill(b, x + 2, accent ? cy + 2 : cy + 6, 8, accent ? 13 : 9, color);
        }
    }
    gfx_text(b, 4, 180, "5 STUT 6 HALL 7 STOP 8 REP 9 DLY 10 BIT 11 PHA", DIM, 1);
}

/* The value being turned (U3, N3, U7): an amber panel behind name and value.
 * It opens once when a turn starts (two frames), stays still while the knob
 * keeps turning (no jump per detent) and closes half a second after the
 * last detent. Phase 0: off, 1-2 opening, 3 open, 4-5 closing. */
static unsigned knob_phase(const el_ui_t *ui, unsigned i)
{
    /* (feedback: the opening frames flickered when a turn went on) no animation: open at once, closed 0.5 s after the last detent */
    if (!ui->knob_at[i]) return 0;
    return ui->now - ui->knob_at[i] < 500u ? 3u : 0u;
}

/* A detent of KNOB i: a turn starts when the panel was closed. */
static void knob_turned(el_ui_t *ui, unsigned i)
{
    if (!ui->knob_at[i] || ui->now - ui->knob_at[i] >= 500u) ui->knob_start[i] = ui->now;
    ui->knob_at[i] = (ui->now ? ui->now : 1u);
}

static void draw_knob_cell(gfx_band_t *b, int x, const char *name, const char *value, int small, uint16_t color, unsigned phase, int steady)
{
    /* the panel with room around the letters: 4 px left and top, the value well inside */
    static const uint8_t inset[6] = {0, 6, 3, 0, 3, 6};
    int lit = phase || steady, in = phase ? inset[phase] : 0;
    if (lit) gfx_fill(b, x - 4 + in, FOOT_Y - 4 + in / 2, 56 - 2 * in, 34 - in, AMBER);
    gfx_text(b, x, FOOT_Y, name, lit ? BACK : DIM, 1);
    if (small) { gfx_text(b, x, FOOT_Y + 14, value, lit ? BACK : color, 1); return; }
    gfx_text(b, x, FOOT_Y + 12, value, lit ? BACK : color, 2);
}

static void draw_footer(el_ui_t *ui, gfx_band_t *b)
{
    char value[24];
    gfx_fill(b, 0, FOOT_Y - 4, GFX_W, GFX_H - FOOT_Y + 4, PANEL);
    if (ui->options) {
        if (ui->bench[0]) {
            /* The render stages (percent of a block, ADR 0019) and the CPU
             * test from the start (ns per step: SRAM loop, SRAM FMUL,
             * sequential and random load, call). */
            char l1[44], l2[44];
            const uint16_t *k = ui->bench;
            const uint8_t *p = ui->prof;
#define NS(i) (unsigned)(k[i] / 10u), (unsigned)(k[i] % 10u)
            if (ui->prof_valid)
                el_snprintf(l1, sizeof l1, "DR%u RH%u ST%u BA%u FX%u MB%u PU%u", p[EL_PROF_DRUMS], p[EL_PROF_RHYTHM],
                            p[EL_PROF_STRINGS], p[EL_PROF_BASS], p[EL_PROF_FX], p[EL_PROF_MASTER], p[EL_PROF_PUNCH]);
            else
                el_snprintf(l1, sizeof l1, "NS LOOP %u.%u INT %u.%u ADD %u.%u", NS(EL_BENCH_LOOP), NS(EL_BENCH_INT), NS(EL_BENCH_FADD));
            el_snprintf(l2, sizeof l2, "R%u.%u RM%u.%u LD%u.%u RND%u.%u C%u.%u", NS(EL_BENCH_RLOOP), NS(EL_BENCH_RMUL),
                        NS(EL_BENCH_LDSEQ), NS(EL_BENCH_LDRND), NS(EL_BENCH_CALL));
            char l3[44];
            el_snprintf(l3, sizeof l3, "IA%u.%u IM%u.%u M64 %u.%u FA%u.%u IM4 %u.%u", NS(EL_BENCH_RIADD), NS(EL_BENCH_RIMUL),
                        NS(EL_BENCH_RMUL64), NS(EL_BENCH_RFADD), NS(EL_BENCH_RIMUL4));
#undef NS
            if (ui->plat) {   /* own platform: peaks and gaps instead of the SDK build's CPU test */
                el_snprintf(l2, sizeof l2, "PEAK %u%% MAX %u%% C1 %u%%%s", (unsigned)(ui->load < 0 ? 0 : ui->load),
                            (unsigned)ui->load_max, (unsigned)ui->c1_peak, ui->cpu1_on ? "" : " 1CORE");
                /* with the clock as the chip reports it (PLL, source, system clock in MHz) */
                el_snprintf(l3, sizeof l3, "LATE %u ADD %u IND %u/US", (unsigned)ui->drops, ui->clk_timer, ui->clk_ind);
            }
            gfx_text(b, 4, FOOT_Y, l1, ACCENT, 1);
            gfx_text(b, 4, FOOT_Y + 12, l2, ACCENT, 1);
            gfx_text(b, 4, GFX_H - 12, l3, ACCENT, 1);
            return;
        } else {
            gfx_text(b, 4, FOOT_Y, "SELECT / ALGO: SETTING", DIM, 1);
            gfx_text(b, 4, FOOT_Y + 12, "PRESETS / KNOBS: VALUE", DIM, 1);
        }
        gfx_text(b, 4, GFX_H - 12, "HOME OR SAVE: DONE", AMBER, 1);
        gfx_text(b, GFX_W - 4 - gfx_text_width("V" EL_VERSION, 1), GFX_H - 12, "V" EL_VERSION, DIM, 1);   /* which firmware this is (ADR 0035) */
        return;
    }
    unsigned a = ui->overview ? 0 : ui->area;
    if (ui->hold & HOLD_GEN) {
        int beat = a == EL_AREA_BEAT;
        gfx_text(b, 4, FOOT_Y, "STYLE", DIM, 1);
        gfx_text(b, 4, FOOT_Y + 12, beat ? dr_styles[ui->gen_style[a]].name : st_style_name(a, ui->gen_style[a]), ACCENT, 1);
        gfx_text(b, 64, FOOT_Y, "AMOUNT", DIM, 1);
        el_snprintf(value, sizeof value, "%u", ui->gen_density[a]);
        gfx_text(b, 64, FOOT_Y + 12, value, ACCENT, 2);
        if (beat) {
            gfx_text(b, 124, FOOT_Y, "KICK", DIM, 1);
            gfx_text(b, 124, FOOT_Y + 12, ui->gen_keep ? "KEEP" : "NEW", ACCENT, 2);
        }
        int asking = ui->ask && (int32_t)(ui->now - ui->ask_until) < 0 && ui->notice;
        gfx_text(b, 4, GFX_H - 12, asking ? ui->notice : ui->overview ? "ALL AREAS: KEY 1 VARY, KEY 2 NEW" : "KEY 1 VARIATION, KEY 2 NEW", AMBER, 1);
        return;
    }
    if (in_editor(ui) && ui->sound_save) {
        static const char *const labels[4] = {"CURSOR", "LETTER", "", ""};
        for (unsigned i = 0; i < 2; ++i) gfx_text(b, 4 + (int)i * 59, FOOT_Y, labels[i], DIM, 1);
        gfx_text(b, 180, FOOT_Y, "PRESETS", DIM, 1);
        gfx_text(b, 180, FOOT_Y + 12, "SLOT", area_color[ui->area], 1);
        char pos[8];
        el_snprintf(pos, sizeof pos, "%u", ui->name_cursor + 1u);
        gfx_text(b, 4, FOOT_Y + 12, pos, area_color[ui->area], 2);
        char letter[2] = {ui->sound_name[ui->name_cursor] == ' ' ? '_' : ui->sound_name[ui->name_cursor], 0};
        gfx_text(b, 63, FOOT_Y + 12, letter, area_color[ui->area], 2);
    } else if (synth_area(ui) && ui->step_mode[ui->area] && !ui->editor) {
        /* STEP mode (U7): the step's values on KNOB 1-4, the turned one highlighted */
        static const char *const labels[4] = {"NOTE", "OCTAVE", "CHORD", "INVERS"};
        static const char *const other[4] = {"NOTE", "OCTAVE", "ACCENT", "TIE"};
        const st_track_t *t = track_of(ui);
        const st_step_t *st = &t->pattern[t->current].step[ui->cursor[ui->area] % ST_STEPS];
        static const char *const inv_names[3] = {"ROOT", "INV 1", "INV 2"};
        for (unsigned i = 0; i < 4; ++i) {
            char v[12];
            int small = 0;
            if (i == 0) note_name(v, sizeof v, st->note);
            else if (i == 1) el_snprintf(v, sizeof v, "%d", st->note / 12 - 1);
            else if (ui->area == EL_AREA_STRINGS && i == 2) { el_snprintf(v, sizeof v, "%s", ST_CHORD_TYPE(st->chord) ? mks_chord_names[ST_CHORD_TYPE(st->chord) - 1] : "NOTE"); small = 1; }
            else if (ui->area == EL_AREA_STRINGS) { el_snprintf(v, sizeof v, "%s", inv_names[ST_CHORD_INV(st->chord) % 3u]); small = 1; }
            else el_snprintf(v, sizeof v, "%s", (st->flags & (i == 2 ? ST_ACCENT : ST_TIE)) ? "ON" : "OFF");
            draw_knob_cell(b, 4 + (int)i * 59, ui->area == EL_AREA_STRINGS ? labels[i] : other[i], (st->flags & ST_ON) || i ? v : "---",
                           small, area_color[ui->area], knob_phase(ui, i), 0);
        }
    } else {
        for (unsigned i = 0; i < 4; ++i) {
            knob_t k = knob(ui, i);
            int x = 4 + (int)i * 59;
            if (i < 2 && lock_knobs(ui)) {
                /* the held step's pitch and velocity (docs/adr/0028) on the first two knobs */
                int pitch = i == 0, turning = ui->sh_lock == (pitch ? 1u : 2u);
                if (pitch && dr_pitch_slot(ui->sh_part) < 0) el_snprintf(value, sizeof value, "---");
                else if (pitch) pitch_text(value, sizeof value, ui->sh_pitch);
                else if (ui->sh_vol) el_snprintf(value, sizeof value, "%d%%", dr_vol_percent(ui->sh_vol));
                else el_snprintf(value, sizeof value, "AUTO");
                draw_knob_cell(b, x, pitch ? "PITCH" : "VELOCITY", value, 0, part_color[ui->sh_part], turning ? knob_phase(ui, i) : 0, turning);
                continue;
            }
            if (!k.name) continue;
            if (!k.text) el_snprintf(value, sizeof value, "%d", k.value);
            draw_knob_cell(b, x, k.name, k.text ? k.text : value, k.text != 0, k.color, knob_phase(ui, i), 0);
        }
    }
    const char *hint = (ui->notice && (int32_t)(ui->now - ui->notice_until) < 0) ? ui->notice : 0;
    char line[48];
    if (!hint && synth_area(ui) && !ui->overview && !in_editor(ui) && track_of(ui)->recording && rec_step_mode(ui)) {
        el_snprintf(line, sizeof line, "STEP REC %u/32  TOP KEY=REST GLO=TIE", ui->rec_fresh ? 0u : ui->cursor[ui->area]);
        hint = line;
    } else if (!hint && !ui->overview && ui->area == EL_AREA_BEAT && (ui->fill_edit || ui->engine->drums.fill_now || ui->engine->drums.fill_auto)) {
        const dr_machine_t *dm = &ui->engine->drums;
        if (ui->fill_edit) el_snprintf(line, sizeof line, "FILL %c: KEYS 1-16  EDIT+SEQ = DONE", 'A' + dm->current);
        else if (dm->fill_now && ui->engine->transport.running) el_snprintf(line, sizeof line, "FILL PLAYING");
        else el_snprintf(line, sizeof line, "FILL EVERY %u BARS: NEXT IN %u", dm->fill_auto, dm->fill_auto - (unsigned)(dm->bars % dm->fill_auto));
        hint = line;
    } else if (!hint && ui->mute_mode && !ui->overview && ui->area == EL_AREA_BEAT) {
        el_snprintf(line, sizeof line, "MUTE: KEYS MUTE / UNMUTE  GLO = OFF");
        hint = line;
    } else if (!hint && synth_area(ui) && !ui->overview && ui->transpose_mode[ui->area]) {
        el_snprintf(line, sizeof line, "TRANSP %+d C4=0 EDIT+KEY=ALL", track_of(ui)->transpose);
        hint = line;
    }
    if (!hint) {
        if (ui->overview && (ui->hold & HOLD_EDIT)) {
            const uint8_t *fv = ui->engine->fx.v;
            el_snprintf(line, sizeof line, "PRESETS %s ALGO DRV %u SEL TONE %u", fx_dist_mode_name(fv[FX_DIST_MODE]),
                     fv[FX_DIST_DRIVE], fv[FX_DIST_TONE]);
            hint = line;
        } else if (ui->overview) hint = (ui->hold & HOLD_GLO) ? "GLO: FX  PRESETS=DELAY ALGO=FINE BPM" : "LEVELS PRESETS=REV GLO=FX EDIT=DIST";
        else if (ui->area == EL_AREA_BEAT) {
            const dr_pattern_t *p = &ui->engine->drums.pattern[ui->engine->drums.current];
            unsigned pages = ((unsigned)tr808_nparams(ui->part) + 3u) / 4u;
            el_snprintf(line, sizeof line, "%s %u/%u KIT %s SW%u L%u%s", dr_part_names[ui->part], ui->page[0] + 1u, pages,
                     dr_kit_names[ui->engine->drums.kit_index], p->swing, p->length,
                     p->length > 16 ? (ui->step_page[0] ? " 2/2" : " 1/2") : "");
            hint = (ui->hold & HOLD_EDIT) ? "EDIT: ACCENT/CLEAR  ALGO=SWING" :
                   (ui->hold & HOLD_GLO) ? "GLO: ROLL/MUTE SEL=PART ALGO=LENGTH" : line;
        } else if (in_editor(ui) && ui->sound_save) {
            hint = "SAVE=STORE  OTHER BUTTON=CANCEL";
        } else if (in_editor(ui)) {
            hint = (ui->hold & HOLD_EDIT) ? "EDIT: PRESETS=OTHER ENGINE  AREA=BACK" : "SEL=SECTION ALGO=PAGE SAVE=SOUND";
        } else {
            unsigned page = ui->page[ui->area];
            const st_track_t *t = track_of(ui);
            if (page == PAGE_ARP)
                el_snprintf(line, sizeof line, "ARP %s%s  TAP ARP  EDIT+ARP=HOLD", t->arp.v[ARP_ON] ? "ON" : "OFF",
                         t->arp.v[ARP_HOLD] ? " HOLD" : "");
            else
                el_snprintf(line, sizeof line, "%s %u/%u  PRESETS=SOUND SEQ=STEP", synth_page_names[page], page + 1u, SYNTH_PAGES);
            hint = (ui->hold & HOLD_GLO) ? (ui->step_mode[ui->area] ? "GLO: KEY=TIE SEL=STEP ALGO=LENGTH" :
                                            chord_area(ui) ? "GLO: KEY 1-9=CHORD ALGO=LENGTH" : "GLO: ALGO=PATTERN LENGTH") :
                   (ui->hold & HOLD_EDIT) ? (ui->area == EL_AREA_STRINGS ? "EDIT: ACC/REST ALGO=STEP LEN" : "EDIT: ACC/REST ALGO=GATE") : line;
        }
    }
    if (hint == ui->notice || ui->engine->option[EL_OPT_HINTS]) gfx_text(b, 4, GFX_H - 12, hint, hint == ui->notice ? AMBER : DIM, 1);
}

/* A step held a moment (docs/adr/0025): its condition and probability big,
 * and a picture of the passes: a box per pass of the cycle (1, 2 or 4),
 * filled where the step may play, and a bar for its chance there. */
static int step_overlay(const el_ui_t *ui)
{
    return ui->sh_key && !ui->options && !ui->overview && (ui->sh_used || ui->now - ui->sh_at >= 250u);
}

/* The held drum step's pitch (KNOB 1) and velocity (KNOB 2) side by side,
 * the one turned last framed in the instrument's colour: the value big, its
 * scale under it (docs/adr/0028). */
static void draw_lock_panels(const el_ui_t *ui, gfx_band_t *b, int ox, int oy, int ow)
{
    enum { PH = 74, PW = 88 };
    uint16_t color = part_color[ui->sh_part % DR_PARTS];
    int tuned = dr_pitch_slot(ui->sh_part) >= 0;
    char text[16];
    for (unsigned k = 0; k < 2; ++k) {
        int x = ox + 8 + (int)k * (ow - 16 - PW), y = oy + 18, active = ui->sh_lock == k + 1u;
        int off = k == 0 && !tuned;
        gfx_frame(b, x, y, PW, PH, active ? color : FAINT);
        if (active) gfx_frame(b, x + 1, y + 1, PW - 2, PH - 2, color);
        gfx_text(b, x + 7, y + 6, k == 0 ? "PITCH" : "VELOCITY", active ? TEXT : DIM, 1);
        if (k == 0) {
            if (off) el_snprintf(text, sizeof text, "---");
            else pitch_text(text, sizeof text, ui->sh_pitch);
        } else if (ui->sh_vol) el_snprintf(text, sizeof text, "%d%%", dr_vol_percent(ui->sh_vol));
        else el_snprintf(text, sizeof text, "AUTO");
        gfx_text(b, x + (PW - gfx_text_width(text, 3)) / 2, y + 17, text, off ? FAINT : active ? AMBER : TEXT, 3);
        int bx = x + 8, by = y + 47, bw = PW - 16;
        if (k == 0) {
            /* a bar around the middle: left down, right up */
            gfx_frame(b, bx, by, bw, 12, off ? FAINT : DIM);
            gfx_fill(b, bx + bw / 2, by - 2, 1, 16, off ? FAINT : DIM);
            int half = bw / 2 - 2, w = off ? 0 : half * ui->sh_pitch / 12;
            if (w) gfx_fill(b, w > 0 ? bx + bw / 2 + 1 : bx + bw / 2 + w, by + 2, w > 0 ? w : -w, 8, color);
            gfx_text(b, bx, by + 15, off ? "NOT TUNED" : "-12", FAINT, 1);
            if (!off) gfx_text(b, bx + bw - gfx_text_width("+12", 1), by + 15, "+12", FAINT, 1);
        } else {
            /* seven steps, rising: filled up to the level */
            static const uint8_t height[7] = {3, 4, 6, 7, 9, 10, 12};
            for (unsigned i = 0; i < 7; ++i) {
                int h = height[i];
                gfx_fill(b, bx + (int)i * 10, by + 12 - h, 8, h, i < ui->sh_vol ? color : GRID);
            }
            gfx_text(b, bx, by + 15, "SOFT", FAINT, 1);
            gfx_text(b, bx + bw - gfx_text_width("LOUD", 1), by + 15, "LOUD", FAINT, 1);
        }
    }
}

static void draw_step_overlay(el_ui_t *ui, gfx_band_t *b)
{
    enum { OX = 20, OY = 50, OW = 200, OH = 120 };
    if (!gfx_touches(b, OY, OH)) return;
    uint16_t color = area_color[ui->sh_area % EL_AREAS];
    gfx_fill(b, OX, OY, OW, OH, BACK);
    gfx_frame(b, OX, OY, OW, OH, color);
    char text[24];
    el_snprintf(text, sizeof text, ui->sh_area == EL_AREA_BEAT ? "STEP %u  %s" : "STEP %u", ui->sh_step + 1u, dr_part_names[ui->sh_part % DR_PARTS]);
    gfx_text(b, OX + 8, OY + 6, text, DIM, 1);
    unsigned cond = ui->sh_cond % EL_CONDS;
    if (ui->sh_lock) {
        draw_lock_panels(ui, b, OX, OY, OW);
    } else if (ui->sh_show_prob) {
        /* chance: the percent big, a bar */
        int pct = el_prob_percent(ui->sh_prob);
        el_snprintf(text, sizeof text, "%d%%", pct);
        gfx_text(b, OX + (OW - gfx_text_width(text, 4)) / 2, OY + 22, text, AMBER, 4);
        gfx_frame(b, OX + 20, OY + 66, OW - 40, 24, DIM);
        gfx_fill(b, OX + 22, OY + 68, (OW - 44) * pct / 100, 20, color);
    } else {
        /* passes: the condition big, a box per pass of the cycle, filled where it plays */
        gfx_text(b, OX + (OW - gfx_text_width(cond_names[cond], 4)) / 2, OY + 22, cond_names[cond], TEXT, 4);
        static const uint8_t every[EL_CONDS] = {1, 2, 2, 4, 4, 4, 4}, which[EL_CONDS] = {0, 0, 1, 0, 1, 2, 3};
        unsigned n = every[cond], bw = 40, gap = 6, x0 = OX + (OW - (n * bw + (n - 1u) * gap)) / 2u;
        for (unsigned i = 0; i < n; ++i) {
            int x = (int)(x0 + i * (bw + gap)), y = OY + 66;
            gfx_frame(b, x, y, (int)bw, 24, DIM);
            if (i == which[cond]) gfx_fill(b, x + 2, y + 2, (int)bw - 4, 20, color);
        }
    }
    gfx_text(b, OX + 8, OY + OH - 14, "PRESETS: PASSES  ALGO: CHANCE", DIM, 1);
    if (ui->sh_area == EL_AREA_BEAT) {
        if (ui->sh_lock) gfx_text(b, OX + 8, OY + OH - 25, "KNOB 1: PITCH  KNOB 2: VELOCITY", DIM, 1);
        else {
            /* the locks in a line while the passes or the chance are shown */
            if (dr_pitch_slot(ui->sh_part) < 0) el_snprintf(text, sizeof text, "K1 NO PITCH");
            else { char n[8]; pitch_text(n, sizeof n, ui->sh_pitch); el_snprintf(text, sizeof text, "K1 PITCH %s", n); }
            gfx_text(b, OX + 8, OY + OH - 25, text, DIM, 1);
            if (ui->sh_vol) el_snprintf(text, sizeof text, "K2 VELOCITY %d%%", dr_vol_percent(ui->sh_vol));
            else el_snprintf(text, sizeof text, "K2 VELOCITY AUTO");
            gfx_text(b, OX + 98, OY + OH - 25, text, DIM, 1);
        }
    }
}

/* The pattern length in bars, big, while GLO + ALGORITHM turns (N11). */
static int bars_overlay(const el_ui_t *ui)
{
    return ui->bars_at && ui->bars_shown && ui->now - ui->bars_at < 900u && !ui->options && !ui->overview;
}

static void draw_bars_overlay(el_ui_t *ui, gfx_band_t *b)
{
    enum { OX = 50, OY = 70, OW = 140, OH = 80 };
    if (!gfx_touches(b, OY, OH)) return;
    uint16_t color = area_color[ui->area % EL_AREAS];
    char text[12];
    gfx_fill(b, OX, OY, OW, OH, BACK);
    gfx_frame(b, OX, OY, OW, OH, color);
    gfx_text(b, OX + 8, OY + 6, ui->bars_loop ? "LOOP LENGTH" : "LENGTH", DIM, 1);
    el_snprintf(text, sizeof text, "%u", ui->bars_shown);
    gfx_text(b, OX + (OW - gfx_text_width(text, 4)) / 2, OY + 20, text, AMBER, 4);
    const char *unit = ui->bars_shown == 1 ? "BAR" : "BARS";
    gfx_text(b, OX + (OW - gfx_text_width(unit, 2)) / 2, OY + 56, unit, TEXT, 2);
}

/* The live take in this area, big (docs/adr/0058): COUNT-IN, the bar of a first take, bar / length while overdubbing. */
static int loop_overlay(const el_ui_t *ui)
{
    return loop_busy(ui) && !ui->options && !ui->overview && !ui->editor;
}

static void draw_loop_overlay(el_ui_t *ui, gfx_band_t *b)
{
    enum { OX = 50, OY = 70, OW = 140, OH = 80 };
    if (!gfx_touches(b, OY, OH)) return;
    unsigned bar, bars, state;
    el_live_status(ui->area - 1u, &bar, &bars, &state);
    char text[12];
    const char *title = state == EL_LIVE_COUNT ? "COUNT-IN" : state == EL_LIVE_FIRST ? "LOOP REC" : "LOOP OVERDUB";
    if (state == EL_LIVE_COUNT) el_snprintf(text, sizeof text, "-");
    else if (state == EL_LIVE_FIRST || !bars) el_snprintf(text, sizeof text, "%u", bar);
    else el_snprintf(text, sizeof text, "%u/%u", bar, bars);
    gfx_fill(b, OX, OY, OW, OH, BACK);
    gfx_frame(b, OX, OY, OW, OH, RED);
    gfx_text(b, OX + 8, OY + 6, title, DIM, 1);
    gfx_text(b, OX + (OW - gfx_text_width(text, 4)) / 2, OY + 20, text, AMBER, 4);
    const char *unit = state == EL_LIVE_FIRST ? "BAR, REC = LENGTH" : "REC KEEP  PLAY DROP";
    gfx_text(b, OX + (OW - gfx_text_width(unit, 1)) / 2, OY + 62, unit, TEXT, 1);
}

/* STRINGS and RHYTHM, GLO held (feedback 07.11. / 12.11.): the chord the keys play, chosen with
 * white keys 1-9. A board of the nine choices, the active one filled, and its
 * notes on a small keyboard. */
static int chord_board(const el_ui_t *ui)
{
    return (ui->hold & HOLD_GLO) && !ui->overview && !ui->options && chord_area(ui) && !ui->editor &&
           !(ui->engine->track[ui->area - 1u].recording && rec_step_mode(ui)) &&
           !ui->step_mode[ui->area] && !ui->sh_key && !bars_overlay(ui);
}

static void draw_chord_board(el_ui_t *ui, gfx_band_t *b)
{
    enum { OX = 8, OY = 50, OW = 224, OH = 136 };
    if (!gfx_touches(b, OY, OH)) return;
    uint16_t color = area_color[ui->area];
    unsigned active = track_of(ui)->chord <= MKS_CHORDS ? track_of(ui)->chord : 0;
    gfx_fill(b, OX, OY, OW, OH, BACK);
    gfx_frame(b, OX, OY, OW, OH, color);
    gfx_text(b, OX + 8, OY + 6, "CHORD", color, 2);
    gfx_text(b, OX + OW - 8 - gfx_text_width("WHITE KEY 1-9", 1), OY + 10, "WHITE KEY 1-9", DIM, 1);
    for (unsigned i = 0; i <= MKS_CHORDS; ++i) {
        int cx = OX + 8 + (int)(i % 3u) * 70, cy = OY + 26 + (int)(i / 3u) * 22, cw = 66, ch = 19;
        const char *name = i ? mks_chord_names[i - 1] : "NOTE";
        char num[3] = {(char)('1' + i), 0, 0};
        if (i == active) gfx_fill(b, cx, cy, cw, ch, color);
        else gfx_frame(b, cx, cy, cw, ch, FAINT);
        gfx_text(b, cx + 4, cy + 6, num, i == active ? BACK : DIM, 1);
        gfx_text(b, cx + 16, cy + 6, name, i == active ? BACK : TEXT, 1);
    }
    /* the active chord's notes on an octave and a half of keys (C = the played key) */
    int16_t notes[MKS_CHORD_NOTES];
    unsigned count = st_chord_notes(60, active ? active : 0, notes);
    int kx = OX + 8, ky = OY + 96;
    static const uint8_t white_semis[7] = {0, 2, 4, 5, 7, 9, 11}, has_black[7] = {1, 1, 0, 1, 1, 1, 0};
    unsigned lit_mask = 0;
    for (unsigned n = 0; n < count; ++n) if (notes[n] >= 60 && notes[n] < 60 + 24) lit_mask |= 1u << (notes[n] - 60);
    for (int w = 0; w < 11; ++w) {   /* white keys C .. F an octave up */
        int semi = white_semis[w % 7] + 12 * (w / 7);
        gfx_fill(b, kx + w * 14, ky, 13, 32, (lit_mask >> semi) & 1u ? color : DIM);
    }
    for (int w = 0; w < 10; ++w) {   /* black keys over them */
        if (!has_black[w % 7]) continue;
        int semi = white_semis[w % 7] + 1 + 12 * (w / 7);
        gfx_fill(b, kx + w * 14 + 9, ky, 9, 19, (lit_mask >> semi) & 1u ? color : BACK);
    }
    gfx_text(b, OX + OW - 8 - gfx_text_width(active ? mks_chord_names[active - 1] : "SINGLE", 2), ky + 8,
             active ? mks_chord_names[active - 1] : "SINGLE", AMBER, 2);
}

void el_ui_draw_band(el_ui_t *ui, unsigned band)
{
    gfx_band_t *b = &ui->band;
    gfx_begin(b, band, BACK);
    if (ui->intro) { draw_intro(ui, b); return; }
    if (gfx_touches(b, 0, HEADER_H)) draw_header(ui, b);
    if (gfx_touches(b, HEADER_H, FOOT_Y - 4 - HEADER_H)) {
        if (ui->options) draw_options(ui, b);
        else if (ui->overview) { draw_overview(ui, b); draw_punch_tiles(ui, b); }
        else if (ui->area == EL_AREA_BEAT) draw_beat(ui, b);
        else if (in_editor(ui)) draw_editor(ui, b);
        else draw_synth(ui, b);
    }
    if (step_overlay(ui)) draw_step_overlay(ui, b);
    else if (bars_overlay(ui)) draw_bars_overlay(ui, b);
    else if (loop_overlay(ui)) draw_loop_overlay(ui, b);
    else if (chord_board(ui)) draw_chord_board(ui, b);
    if (gfx_touches(b, FOOT_Y - 4, GFX_H)) draw_footer(ui, b);
}

#ifndef EL_PAINT_MS
#define EL_PAINT_MS 40u
#endif
static void paint(el_ui_t *ui)
{
    uint32_t started = fm1_millis();
    for (unsigned visited = 0; visited < GFX_BANDS && ui->dirty; ++visited) {
        int pending = fm1_screen_pending();
        while (pending > 0 && fm1_millis() - started < EL_PAINT_MS) pending = fm1_screen_pending();   /* the strip before still going out */
        if (pending > 0) break;
        if (pending < 0) ui->dirty = (uint32_t)((1ull << GFX_BANDS) - 1u);
        unsigned band = ui->paint_next;
        ui->paint_next = (uint8_t)((band + 1u) % GFX_BANDS);
        if (!(ui->dirty & BIT(band))) continue;
        el_ui_draw_band(ui, band);
        if (fm1_screen_submit(0, band * GFX_BAND, GFX_W, GFX_BAND, ui->band.px, GFX_W * GFX_BAND) != 0) break;
        ui->dirty &= ~BIT(band);
        /* a whole frame in one go (the screen shows no half-new frames;
         * the audio runs in its interrupt meanwhile) */
        if (fm1_millis() - started >= EL_PAINT_MS) break;
    }
}

void el_ui_control(el_ui_t *ui, const struct fm1_controls *controls, uint32_t now)
{
    ui->now = now;
    if (ui->intro) {   /* the start animation: at most ~2 s, any key, button, encoder or the volume knob ends it */
        int any = controls->buttons || controls->keys;
        for (unsigned i = 0; i < 7; ++i) any |= controls->encoders[i] != 0;
        if (!ui->intro_t0) { ui->intro_t0 = now ? now : 1u; ui->intro_knob = controls->knob; }
        int knob = (int)controls->knob - (int)ui->intro_knob;
        if (any || knob > 24 || knob < -24 || now - ui->intro_t0 >= 2000u) {
            ui->intro = 0;
            ui->prev_buttons = controls->buttons;   /* the skipping press does nothing else */
            ui->prev_keys = controls->keys;
            ui->dirty = (uint32_t)((1ull << GFX_BANDS) - 1u);
            for (unsigned i = 0; i < 4; ++i) ui->sig[i] = 0xffffffffu;
        }
        mark_dirty(ui);
        update_leds(ui);
        paint(ui);
        return;
    }
    handle_input(ui, controls);
    run_jobs(ui);
    mark_dirty(ui);
    update_leds(ui);
    paint(ui);
}
