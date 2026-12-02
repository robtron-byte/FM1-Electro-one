/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* Device build: all code and constants of this file run in internal SRAM,
 * like FM1 Open's own DSP (safe while Flash is written). */
#if defined(EL_PLATFORM)   /* own platform: the constants in SRAM with the audio code */
#pragma const_seg(".dsp_rodata")
#elif !defined(FM1_HOST_TEST)   /* FM1 Open SDK build */
#pragma const_seg(".volatile_ram.fm1")
#endif
#include "electro.h"
#include "el_live.h"
#include "dsp_math.h"
#include <string.h>

static void bus_reset(void);
EL_CTRL_CODE void el_init(el_engine_t *e)
{
    dist_init_tables();   /* (own platform: the distortion's curves as tables) */
    bus_reset();
    memset(e, 0, sizeof *e);
    el_transport_init(&e->transport);
    el_live_load(0);   /* the live loops empty (docs/adr/0058); el_store_load brings the saved ones */
    el_queue_init(&e->queue);
    el_queue_init(&e->midi_queue);
    dr_init(&e->drums);
    fx_init(&e->fx);
    mb_init(&e->mix);
    /* Voices per area: RHYTHM 3, STRINGS 4, BASS 1 (always monophonic).
     * On the own platform STRINGS 3 for now: the device is overloaded with 4
     * (docs/adr/0021, measured 2026-11-06). */
#if defined(EL_PLATFORM)
    static const uint8_t voices[EL_TRACKS] = {3, 3, 1};
#else
    static const uint8_t voices[EL_TRACKS] = {3, 4, 1};
#endif
    for (unsigned i = 0; i < EL_TRACKS; ++i) st_init(&e->track[i], i + 1u, voices[i], 0x51ed270bu * (i + 1u));
    el_generate_all(e, 0x2545f491u);
    e->master = 1.0f;
    e->dry_gain = e->stutter_gain = 1.0f;
    /* Stutter 1/16, tape stop over a quarter, delay 1/8, crusher
     * 8 bit, phaser once a bar. */
    static const uint8_t punch_init[EL_PUNCHES] = {3, 0, 3, 0, 1, 2, 2};
    memcpy(e->punch_div, punch_init, sizeof punch_init);
    static const uint8_t channels[EL_AREAS] = {9, 0, 1, 2};   /* drums 10, RHYTHM 1, STRINGS 2, BASS 3 */
    for (unsigned a = 0; a < EL_AREAS; ++a) e->midi_channel[a] = channels[a];
    e->option[EL_OPT_MIDI_CLOCK] = 1;
    e->option[EL_OPT_MASTER] = 1;
    e->option[EL_OPT_OUT_LEVEL] = 127;
    e->option[EL_OPT_START] = EL_START_LAST;
    e->option[EL_OPT_HINTS] = 1;
    /* The master compressor as it always was: -14 dB, 1.8:1, 25 / 220 ms, +4.5 dB. */
    e->option[EL_OPT_COMP_THRESHOLD] = 14;
    e->option[EL_OPT_COMP_RATIO] = 2;
    e->option[EL_OPT_COMP_ATTACK] = 4;
    e->option[EL_OPT_COMP_RELEASE] = 3;
    e->option[EL_OPT_COMP_MAKEUP] = 9;
    el_apply_comp(e);
}

const float el_comp_ratios[EL_COMP_RATIOS] = {1.0f, 1.4f, 1.8f, 2.0f, 3.0f, 4.0f, 6.0f, 10.0f, 4.0f /* CLUB */};
const uint16_t el_comp_attacks[EL_COMP_ATTACKS] = {1, 3, 5, 10, 25, 50, 80, 120};
const uint16_t el_comp_releases[EL_COMP_RELEASES] = {50, 100, 150, 220, 300, 500, 800, 1200};

int el_option_max(unsigned option)
{
    switch (option) {
    case EL_OPT_OUT_LEVEL: return 127;
    case EL_OPT_COMP_THRESHOLD: return 30;
    case EL_OPT_COMP_RATIO: return EL_COMP_RATIOS - 1;
    case EL_OPT_COMP_ATTACK: return EL_COMP_ATTACKS - 1;
    case EL_OPT_COMP_RELEASE: return EL_COMP_RELEASES - 1;
    case EL_OPT_COMP_MAKEUP: return 24;
    case EL_OPT_COMP_DRY: return 20;
    case EL_OPT_REC_STEP: return (1 << EL_TRACKS) - 1;
    case EL_OPT_DIST_KICK_FULL: return 1;
    default: return 1;
    }
}

void el_apply_comp(el_engine_t *e)
{
    const volatile uint8_t *o = e->option;
    mb_master_comp(&e->mix, -(float)o[EL_OPT_COMP_THRESHOLD], el_comp_ratios[o[EL_OPT_COMP_RATIO] % EL_COMP_RATIOS],
                   el_comp_attacks[o[EL_OPT_COMP_ATTACK] % EL_COMP_ATTACKS], el_comp_releases[o[EL_OPT_COMP_RELEASE] % EL_COMP_RELEASES],
                   0.5f * o[EL_OPT_COMP_MAKEUP]);
    mb_master_club(&e->mix, o[EL_OPT_COMP_RATIO] % EL_COMP_RATIOS == EL_COMP_CLUB);
    mb_master_dry(&e->mix, 0.05f * (float)o[EL_OPT_COMP_DRY]);
}

/* Default sounds per area. */
#if EL_SYNTH_JX   /* JX-8P factory sounds (docs/adr/0039) */
static const char *const default_sounds[EL_TRACKS] = {"SYNC PLUK", "HI STRINGS", "SYNTH BASS"};
#else
static const char *const default_sounds[EL_TRACKS] = {"S&H BLEEP", "JX STRINGS", "ROBO BASS"};
#endif
/* Generator density per area: the rhythmic sounds stay sparse. */
static const uint8_t gen_density[EL_TRACKS] = {28, 64, 56};
/* Keys a generated groove may land in: C D A E G F Bb Eb (minor). */
static const int8_t gen_keys[8] = {0, 2, -3, 4, -5, 5, -2, 3};

static uint32_t mix_seed(uint32_t s)
{
    s ^= s >> 16; s *= 0x7feb352du; s ^= s >> 15; s *= 0x846ca68bu; s ^= s >> 16;
    return s ? s : 0x9e3779b9u;
}

EL_CTRL_CODE void el_generate_parts(const dr_pattern_t *d, uint32_t seed, st_pattern_t out[EL_TRACKS])
{
    const dr_style_t *s = &dr_styles[d->style < DR_STYLES ? d->style : 0];
    const uint8_t styles[EL_TRACKS] = {s->rhythm_style, s->strings_style, s->bass_style};
    int key = gen_keys[mix_seed(seed) % 8u];
    for (unsigned i = 0; i < EL_TRACKS; ++i) {
        st_pattern_t *p = &out[i];
        st_generate(p, i + 1u, styles[i], gen_density[i], mix_seed(seed + 7919u * (i + 1u)), d->length, s->harmony);
        for (unsigned k = 0; k < ST_STEPS; ++k) p->step[k].note = (uint8_t)el_clampi(p->step[k].note + key, 0, 127);
    }
}

/* The sound a track starts with (its default_sounds entry), or -1. */
EL_CTRL_CODE int el_start_sound(unsigned track)
{
    return track < EL_TRACKS ? syn_sound_find(SYN_MKS, default_sounds[track]) : -1;
}

EL_CTRL_CODE void el_generate_all(el_engine_t *e, uint32_t seed)
{
    /* Slot A of every area from the drums' style; B-D stay empty. */
    st_pattern_t parts[EL_TRACKS];
    el_generate_parts(&e->drums.pattern[0], mix_seed(seed + 0x632be5abu) ^ 0x5bd1e995u, parts);
    for (unsigned i = 0; i < EL_TRACKS; ++i) e->track[i].pattern[0] = parts[i];
    for (unsigned i = 0; i < EL_TRACKS; ++i) {
        st_track_t *t = &e->track[i];
        int s = syn_sound_find(SYN_MKS, default_sounds[i]);
        if (s >= 0) {
            syn_load(&t->part, SYN_MKS, syn_sound_values((unsigned)s));
            t->preset = (uint8_t)s;
            st_keep_sound(t, 1);
        }
    }
    e->transport.swing = e->drums.pattern[e->drums.current].swing;
}

void el_blank_start(el_engine_t *e, uint32_t seed)
{
    dr_machine_t *m = &e->drums;
    uint32_t r = seed ? seed : 0x2545f491u;
    unsigned kit = el_rnd(&r) % DR_KITS;
    for (unsigned i = 0; i < DR_PATTERNS; ++i) {
        dr_empty_pattern(&m->pattern[i], "EMPTY");
        m->pattern[i].kit = (uint8_t)kit;
        dr_kit_sound(&m->sound[i], kit);
    }
    m->current = m->next = 0;
    tr808_sound_apply(&m->kit, &m->sound[0]);
    m->kit_index = (uint8_t)kit;
    for (unsigned i = 0; i < DR_PATTERNS; ++i) memset(&m->fill[i], 0, sizeof m->fill[i]);
    m->fill_auto = m->fill_req = m->fill_now = m->fill_edit = 0;
    m->kit_mem_used = 0;
    m->chain_len = m->chain_pos = 0;   /* no chains (S16) */
    memset(m->cond, 0, sizeof m->cond);
    memset(m->prob, 0, sizeof m->prob);
    memset(m->pitch, 0, sizeof m->pitch);
    memset(m->vol, 0, sizeof m->vol);
    e->transport.swing = m->pattern[0].swing;
    for (unsigned i = 0; i < EL_TRACKS; ++i) {
        st_track_t *t = &e->track[i];
        t->chain_len = t->chain_pos = 0;
        for (unsigned p = 0; p < ST_PATTERNS; ++p)
            for (unsigned s = 0; s < ST_STEPS; ++s) t->pattern[p].step[s].flags = 0;
        /* a factory sound of this area, at random */
        unsigned n = syn_sound_count(), pick = el_rnd(&r) % n;
        for (unsigned k = 0; k < n; ++k) {
            unsigned s = (pick + k) % n;
            if (syn_sound_area(s) != i + 1u) continue;
            const char *nm = syn_sound_name(s);
            if (nm[0] == 'I' && nm[1] == 'N' && nm[2] == 'I' && nm[3] == 'T') continue;   /* a start sound with character, not the plain INIT */
            syn_load(&t->part, syn_sound_engine(s), syn_sound_values(s));
            t->preset = (uint8_t)s;
            st_keep_sound(t, 1);
            break;
        }
        t->current = t->next = 0;
    }
}

int el_load_preset(el_engine_t *e, unsigned track, unsigned preset)
{
    if (preset >= syn_sound_count()) return -1;
    return el_load_sound(e, track, preset, syn_sound_engine(preset), syn_sound_values(preset));
}

int el_load_sound(el_engine_t *e, unsigned track, unsigned id, unsigned engine, const uint8_t *values)
{
    if (track >= EL_TRACKS || id > 255 || engine >= SYN_ENGINES || !values) return -1;
    if (e->staged_posted != e->staged_taken) return -2;
    unsigned n = syn_value_count(engine);
    for (unsigned i = 0; i < n; ++i) e->staged_patch[i] = values[i];
    EL_FENCE();
    if (el_post3(e, EL_CMD_TRACK_PRESET, (uint8_t)track, (uint8_t)id, (uint8_t)engine, 0)) return -1;
    ++e->staged_posted;
    return 0;
}

int el_load_pattern(el_engine_t *e, unsigned track, unsigned slot, const st_pattern_t *p)
{
    if (track >= EL_TRACKS || slot >= ST_PATTERNS || !p) return -1;
    if (e->staged_posted != e->staged_taken) return -2;
    e->staged_pattern = *p;
    EL_FENCE();
    if (el_post3(e, EL_CMD_TRACK_PATTERN, (uint8_t)track, (uint8_t)slot, 0, 0)) return -1;
    ++e->staged_posted;
    return 0;
}

int el_post3(el_engine_t *e, uint8_t type, uint8_t a, uint8_t b, uint8_t c, int16_t value)
{
    el_cmd_t cmd = {type, a, b, c, value};
    return el_queue_push(&e->queue, cmd);
}

int el_post(el_engine_t *e, uint8_t type, uint8_t a, int16_t value)
{
    el_cmd_t cmd = {type, a, 0, 0, value};
    return el_queue_push(&e->queue, cmd);
}

int el_midi_input(el_engine_t *e, const uint8_t *m, size_t n)
{
    el_cmd_t cmd = {0, 0, 0, 0, 0};
    if (!m || !n) return 0;
    if (m[0] >= 0xf8u && m[0] <= 0xfcu && !e->option[EL_OPT_MIDI_CLOCK]) return 0;   /* OPTIONS: clock ignored */
    switch (m[0]) {
    case 0xf8: cmd.type = EL_CMD_MIDI_TICK; break;
    case 0xfa: cmd.type = EL_CMD_START; cmd.c = 1; break;
    case 0xfb: cmd.type = EL_CMD_CONTINUE; cmd.c = 1; break;
    case 0xfc: cmd.type = EL_CMD_STOP; break;
    default: {
        /* Multitimbral: each area on its own channel (EL_CMD_MIDI_CHANNEL). */
        unsigned status = m[0] & 0xf0u, channel = m[0] & 15u;
        if (n < 3 || (status != 0x90u && status != 0x80u)) return 0;
        int pushed = 0, failed = 0;
        if (status == 0x90u && m[2] && e->midi_channel[EL_AREA_BEAT] == channel) {
            int part = dr_note_part(m[1]);
            if (part >= 0) {
                el_cmd_t hit = {EL_CMD_DRUM_HIT, (uint8_t)part, 0, 0, m[2]};
                failed |= el_queue_push(&e->midi_queue, hit) != 0;
                pushed = 1;
            }
        }
        for (unsigned t = 0; t < EL_TRACKS; ++t) {
            if (e->midi_channel[t + 1u] != channel) continue;
            el_cmd_t note = {EL_CMD_NOTE, (uint8_t)t, (uint8_t)(m[1] & 127u), 0,
                             status == 0x90u ? (int16_t)(m[2] & 127u) : 0};
            failed |= el_queue_push(&e->midi_queue, note) != 0;
            pushed = 1;
        }
        return pushed && !failed;
    }
    }
    return el_queue_push(&e->midi_queue, cmd) == 0;
}

static EL_DSP_CODE void apply_track(el_engine_t *e, const el_cmd_t *c)
{
    st_track_t *t = &e->track[c->a];
    st_pattern_t *p = &t->pattern[t->current];
    st_step_t *s = c->b < ST_STEPS ? &p->step[c->b] : &p->step[0];
    switch (c->type) {
    case EL_CMD_NOTE: {
        uint8_t armed = t->recording;
        if (c->c) t->recording = 0;   /* step record listens only */
        st_live(t, c->b, el_clampi(c->value, 0, 127) / 127.0f);
        t->recording = armed;
#if EL_LIVE_LOOP
        if (!c->c) el_live_hear(c->a, c->b, el_clampi(c->value, 0, 127));   /* the live loop listens (docs/adr/0058) */
#endif
        break;
    }
    case EL_CMD_STEP_TOGGLE:
        if (!(s->flags & ST_ON)) { s->note = t->last_note; s->chord = t->chord; }
        s->flags ^= ST_ON;
        if (!(s->flags & ST_ON)) { s->flags &= (uint8_t)~ST_COND_MASK; ST_SET_PROB(s, 0); }   /* a step switched off forgets its condition */
        break;
    case EL_CMD_STEP_PROB:
        ST_SET_PROB(s, (unsigned)el_clampi(c->value, 0, EL_PROBS - 1));
        break;
    case EL_CMD_STEP_COND:
        s->flags = (uint8_t)((s->flags & ~ST_COND_MASK) | (unsigned)el_clampi(c->value, 0, EL_CONDS - 1) << 3);
        break;
    case EL_CMD_STEP_FLAG:
        s->flags = (uint8_t)((s->flags ^ c->c) | ST_ON);
        break;
    case EL_CMD_STEP_NOTE:
        if (!(s->flags & ST_ON)) { s->flags |= ST_ON; s->note = t->last_note; }
        else s->note = (uint8_t)el_clampi(s->note + c->value, 0, 127);
        t->last_note = s->note;
        break;
    case EL_CMD_STEP_CHORD:
        s->chord = (uint8_t)((s->chord & 0xf0u) | (unsigned)el_clampi(c->value, 0, MKS_CHORDS));
        break;
    case EL_CMD_STEP_INV:
        s->chord = (uint8_t)((s->chord & 0xcfu) | (unsigned)el_clampi(c->value, 0, 2) << 4);
        break;
    case EL_CMD_TRACK_RATE:
        p->rate = (uint8_t)el_clampi(c->b, 0, ST_RATES - 1);
        t->tick = 0;
        break;
    case EL_CMD_STEP_SET:
    case EL_CMD_STEP_WRITE:
        s->note = c->c;
        s->flags = (uint8_t)(c->value & 0xff);
        s->chord = (uint8_t)((c->value >> 8) & 0x3f);
        if (c->type == EL_CMD_STEP_WRITE) p->length = (uint8_t)el_clampi(c->b + 1, 1, ST_STEPS);
        break;
    case EL_CMD_STEP_TIE:
        s->flags = (uint8_t)(c->c ? s->flags | ST_TIE : s->flags & ~ST_TIE);
        break;
    case EL_CMD_TRACK_TRANSPOSE:
        t->transpose = (int8_t)el_clampi(c->value, -36, 36);
        break;
    case EL_CMD_TRACK_LENGTH:
        p->length = (uint8_t)el_clampi(c->b, 1, ST_STEPS);
        if (t->pos >= p->length) t->pos = (uint8_t)(t->pos % p->length);   /* keeps its place in the bar */
        break;
    case EL_CMD_TRACK_GATE:
        p->gate = (uint8_t)el_clampi(c->b, 10, 100);
        break;
    case EL_CMD_TRACK_PARAM: {
        unsigned old = syn_chord_memory(&t->part);
        syn_set(&t->part, c->b, c->value);
        st_follow_chord(t, old);   /* KEY MODE / CHORD in the editor */
        if (c->b < SYN_VALUES) t->sound[t->current].v[c->b] = syn_values(&t->part)[c->b];
        break;
    }
    case EL_CMD_TRACK_PRESET: {
        unsigned old = syn_chord_memory(&t->part);
        syn_load(&t->part, c->c, e->staged_patch);
        t->preset = c->b;
        st_follow_chord(t, old);
        st_keep_sound(t, 0);
        EL_FENCE();
        ++e->staged_taken;
        break;
    }
    case EL_CMD_TRACK_PATTERN:
        if (c->b < ST_PATTERNS) t->pattern[c->b] = e->staged_pattern;
        EL_FENCE();
        ++e->staged_taken;
        break;
    case EL_CMD_TRACK_MUTE:
        st_mute(t, c->b);
        break;
    case EL_CMD_TRACK_LEVEL:
        t->level_value = (uint8_t)el_clampi(c->value, 0, 127);
        break;
    case EL_CMD_TRACK_CHORD:
        t->chord = t->area == MKS_AREA_BASS ? 0u : (uint8_t)el_clampi(c->b, 0, MKS_CHORDS);   /* BASS: single notes (N26) */
        break;
    case EL_CMD_TRACK_CLEAR:
        for (unsigned i = 0; i < ST_STEPS; ++i) p->step[i].flags = 0;
        break;
    case EL_CMD_TRACK_ARP:
        st_arp_set(t, c->b, c->value);
        break;
    case EL_CMD_TRACK_CHAIN:
        st_chain(t, c->b, (unsigned)c->value);
        ++t->revision;
        break;
    case EL_CMD_TRACK_COPY:
        if (c->b < ST_PATTERNS && c->c < ST_PATTERNS) {
            t->pattern[c->c] = t->pattern[c->b];
            t->sound[c->c] = t->sound[c->b];
            ++t->revision;
        }
        break;
    default:
        return;
    }
    ++t->revision;
}

static EL_DSP_CODE void apply(el_engine_t *e, const el_cmd_t *c)
{
    el_transport_t *t = &e->transport;
    if ((c->type >= EL_CMD_NOTE && c->type <= EL_CMD_TRACK_ARP) || c->type == EL_CMD_STEP_COND || c->type == EL_CMD_STEP_PROB ||
        c->type == EL_CMD_TRACK_CHAIN || c->type == EL_CMD_TRACK_COPY) {
        if (c->a < EL_TRACKS) apply_track(e, c);
        return;
    }
    switch (c->type) {
    case EL_CMD_FX:
        if (c->a < FX_PARAMS) e->fx.v[c->a] = (uint8_t)el_clampi(c->value, 0, fx_param_max(c->a));
        break;
    case EL_CMD_MIDI_CHANNEL:
        if (c->a < EL_AREAS) e->midi_channel[c->a] = (uint8_t)el_clampi(c->value, 0, EL_MIDI_OFF);
        break;
    case EL_CMD_PUNCH_RATE:
        for (unsigned n = 0; n < EL_PUNCHES; ++n)
            if ((c->a & (1u << n)) && el_punch_value_name(n, c->b)) e->punch_div[n] = c->b;
        break;
    case EL_CMD_PUNCH:
        e->punch = (uint8_t)(c->b ? e->punch | c->a : e->punch & ~c->a);
        if (c->a & EL_PUNCH_THROW) {
            e->fx.throw_on = c->b ? 1 : 0;
            if (c->b) e->throw_fed = 0;
        }
        break;
    case EL_CMD_OPTION:
        if (c->a >= EL_OPTIONS) break;
        e->option[c->a] = (uint8_t)el_clampi(c->value, 0, el_option_max(c->a));
        if ((c->a >= EL_OPT_COMP_THRESHOLD && c->a <= EL_OPT_COMP_MAKEUP) || c->a == EL_OPT_COMP_DRY) el_apply_comp(e);
        if (c->a == EL_OPT_MASTER) e->mix.enabled = e->option[c->a] ? 1 : 0;
        if (c->a == EL_OPT_OUT_LEVEL) e->master = e->option[c->a] / 127.0f;
        if (c->a == EL_OPT_MIDI_CLOCK && !e->option[c->a]) t->source = EL_CLOCK_INTERNAL;
        break;
    case EL_CMD_RECORD_AREA:
        e->drums.recording = c->a == EL_AREA_BEAT && c->b;
        for (unsigned i = 0; i < EL_TRACKS; ++i) {
            st_track_t *rt = &e->track[i];
            int was = rt->recording;
            rt->recording = c->a == i + 1u && c->b;
#if EL_LIVE_LOOP   /* live takes go to the loop (docs/adr/0058); the steps record only in STEP mode */
            if (!(e->option[EL_OPT_REC_STEP] & (1 << i))) rt->recording = 0;
#endif
            if (was && !rt->recording) st_take_end(rt);
            if (rt->recording && !was && st_live_grid_needed(&rt->pattern[rt->current], rt->area, !(e->option[EL_OPT_REC_STEP] & (1 << i)))) {
                rt->pattern[rt->current].rate = (uint8_t)st_take_rate(rt->area);   /* STRINGS 8ths, BASS 16ths */
                rt->pattern[rt->current].length = ST_STEPS;
                rt->tick = 0;
                rt->grow = 1;   /* cut to the bars the take uses when REC ends (N6) */
                rt->take_started = 0;   /* the take starts with the first key */
            }
        }
        break;
    case EL_CMD_BLANK:
        /* S11: back to an empty start (on the audio side between blocks, like a sound load) */
        el_transport_stop(t);
        dr_rewind(&e->drums);
        for (unsigned i = 0; i < EL_TRACKS; ++i) st_rewind(&e->track[i]);
        tr808_silence(&e->drums.kit);
        el_blank_start(e, (uint32_t)(uint16_t)c->value * 2654435761u + 1u);
        ++e->drums.revision;
        for (unsigned i = 0; i < EL_TRACKS; ++i) ++e->track[i].revision;
        break;
    case EL_CMD_START:
        /* MIDI Start hands the clock to the sender; PLAY on the panel takes
         * it back. c marks commands from the MIDI queue. */
        t->source = c->c ? EL_CLOCK_MIDI : EL_CLOCK_INTERNAL;
        dr_rewind(&e->drums);
        for (unsigned i = 0; i < EL_TRACKS; ++i) st_rewind(&e->track[i]);
        el_transport_start(t);
        el_live_rewind();
        break;
    case EL_CMD_STOP:
        el_transport_stop(t);
        el_live_stop();
        dr_rewind(&e->drums);
        for (unsigned i = 0; i < EL_TRACKS; ++i) st_rewind(&e->track[i]);
        break;
    case EL_CMD_CONTINUE:
        t->source = c->c ? EL_CLOCK_MIDI : EL_CLOCK_INTERNAL;
        el_transport_continue(t);
        break;
    case EL_CMD_BPM:
        el_transport_set_bpm(t, c->value * 0.1f);
        break;
    case EL_CMD_CLOCK_SOURCE:
        el_transport_stop(t);
        dr_rewind(&e->drums);
        for (unsigned i = 0; i < EL_TRACKS; ++i) st_rewind(&e->track[i]);
        t->source = c->a ? EL_CLOCK_MIDI : EL_CLOCK_INTERNAL;
        break;
    case EL_CMD_MIDI_TICK:
        el_transport_midi_tick(t);
        break;
    case EL_CMD_MASTER:
        e->master = el_clampi(c->value, 0, 127) / 127.0f;
        break;
    case EL_CMD_DRUM_HIT:
        dr_hit(&e->drums, c->a, el_clampi(c->value, 1, 127) / 127.0f, 1, 0);
        break;
    case EL_CMD_MIX:
        e->mix.enabled = c->a ? 1 : 0;
        break;
    case EL_CMD_TRACK_SELECT:
        if (c->a < EL_TRACKS && c->b < ST_PATTERNS) {
            st_track_t *tr = &e->track[c->a];
            tr->next = c->b;
            if (c->c || !t->running) st_enter(tr, c->b);
            ++tr->revision;
        }
        break;
    default:
        break;
    }
}

/* Buses, static so the audio interrupt's stack stays small. With two cores
 * (par_run set) there are two sets: the sources of block n go to one while
 * the first core runs the effects and master of block n-1 on the other,
 * meanwhile the second renders the synths (one block, 2.9 ms, later;
 * docs/adr/0021). One core: one set, in order, as before. */
typedef struct {
    float kick[EL_BLOCK], drum_l[EL_BLOCK], drum_r[EL_BLOCK], bass_l[EL_BLOCK], bass_r[EL_BLOCK];
    float synth_l[EL_BLOCK], synth_r[EL_BLOCK], rev[EL_BLOCK], gate[EL_BLOCK], dly[EL_BLOCK];
    float left[EL_BLOCK], right[EL_BLOCK];
    float rhythm_l[EL_BLOCK], rhythm_r[EL_BLOCK];
    float syn_rev[EL_BLOCK], syn_dly[EL_BLOCK];   /* the synths' sends (the drums write rev / dly meanwhile) */
    unsigned frames;
    int stutter_sync;   /* a step fired at this frame (-1: none): the punch-ins' grid */
    uint32_t sync_step;
} el_bus_t;
#if defined(FM1_HOST_TEST) || defined(EL_PLATFORM)
#define EL_BUS_SETS 2u
#else
#define EL_BUS_SETS 1u   /* FM1 Open's SDK: one core, and its heap is tight */
#endif
static el_bus_t bus_set[EL_BUS_SETS];
static float dist_send[EL_BLOCK];
static el_bus_t *bus_out = &bus_set[0];   /* the set whose left / right el_render reads */
static unsigned bus_next;                 /* the set the next block's sources go to */
static el_bus_t *bus_pending;             /* two cores: sources done, effects and master not yet */
static void bus_reset(void)
{
    memset(bus_set, 0, sizeof bus_set);
    bus_out = &bus_set[0];
    bus_next = 0;
    bus_pending = 0;
}

/* Stage timing: the SDK's audio time base (0x1EEF0F0, counting 0..PERIOD
 * at 0x1EEF0F4) on the device; nothing on the host. */
#ifdef FM1_HOST_TEST
static inline uint32_t prof_now(void) { return 0; }
static inline void prof_add(el_engine_t *e, unsigned stage, uint32_t *t) { (void)e; (void)stage; (void)t; }
#elif defined(EL_PLATFORM)
/* the platform's free-running 24 MHz counter (fm1/el_app.c) */
uint32_t el_platform_ticks(void);
static inline uint32_t prof_now(void) { return el_platform_ticks(); }
static inline void prof_add(el_engine_t *e, unsigned stage, uint32_t *t)
{
    uint32_t now = el_platform_ticks();
    e->prof[stage] += now - *t;
    *t = now;
}
#else
static inline EL_DSP_HELPER uint32_t prof_now(void) { return *(volatile uint32_t *)0x1EEF0F0u; }
static inline EL_DSP_HELPER void prof_add(el_engine_t *e, unsigned stage, uint32_t *t)
{
    uint32_t now = prof_now(), start = *t;
    e->prof[stage] += now >= start ? now - start : now + *(volatile uint32_t *)0x1EEF0F4u + 1u - start;
    *t = now;
}
#endif

/* The three synth areas of one stretch: on the second core while the first
 * renders the drums (docs/adr/0021), else after them. Their reverb and delay
 * sends go to buffers of their own (the drums write rev / dly meanwhile);
 * render_bus adds them. */
static EL_DSP_CODE void bus_stage(el_engine_t *e, el_bus_t *b);
static EL_DSP_CODE void bus_pre(el_engine_t *e, el_bus_t *b);
static EL_DSP_CODE void bus_dist(el_engine_t *e, el_bus_t *b);
static EL_DSP_CODE void bus_post(el_engine_t *e, el_bus_t *b, uint32_t fx_ticks, int split);
static volatile uint32_t split_pre_ticks, split_dist_ticks;   /* the second core's parts of a split bus */
static struct { el_engine_t *e; el_bus_t *b, *bus, *split; int pos, n; } synth_args;
/* LFO SYNC on the beat (Gerätetest 02.12.2026, ADR 0064): while the transport runs, a synced LFO's phase follows the
 * song position instead of running free at the tempo's rate, so its cycles start on the bar. Stopped: free as before.
 * The engines' division table (quarters per cycle, the same in MKS-50, JUPI-6, POLY-8P); all of them meet again after
 * 192 sixteenths (12 bars), so the position is taken modulo that (no float precision lost in a long session).
 * Switch after ADR 0006: 0 = as before (the bausteine using the engines stay bit-identical); the device builds with 1. */
#ifndef EL_LFO_LOCK
#define EL_LFO_LOCK 0
#endif
#if EL_LFO_LOCK
static const float lock_div[14] EL_DSP_DATA = {0.125f, 1.0f / 6, 0.25f, 0.375f, 1.0f / 3, 0.5f, 0.75f, 2.0f / 3,
                                               1, 1.5f, 2, 4, 8, 16};
static EL_DSP_CODE void lfo_lock(el_engine_t *e)
{
    const el_transport_t *t = &e->transport;
    if (!t->running) return;
    float len = t->last_length, part = len > 1.0f ? t->since_step / len : 0.0f;
    if (part > 1.0f) part = 1.0f;
    if (part < 0.0f) part = 0.0f;
    float quarters = ((float)((t->step ? t->step - 1u : 0u) % 192u) + part) * 0.25f;
    for (unsigned i = 0; i < EL_TRACKS; ++i) {
        syn_part_t *p = &e->track[i].part;
        const uint8_t *v = syn_values(p);
        int jp = p->engine == SYN_JP6;
        if (!v[jp ? JP_LFO_SYNC : SYN_A_LFO_SYNC]) continue;
        unsigned d = v[jp ? JP_LFO_DIV : SYN_A_LFO_DIV];
        float cycles = quarters / lock_div[d < 14 ? d : 13], ph = cycles - (float)(int32_t)cycles;
        float *lp = jp ? &p->u.jp6.lfo_phase : &p->u.mks.lfo_phase;
        if (ph < *lp - 0.5f) ph += 1.0f;   /* across a cycle's end: the engine wraps it (a new S&H value) */
        *lp = ph;
    }
}
#endif
static EL_DSP_CODE void render_synths(el_engine_t *e, el_bus_t *b, int pos, int n)
{
    uint32_t pt = prof_now(), t0 = pt;
    float bpm = e->transport.bpm;
#if EL_LFO_LOCK
    lfo_lock(e);
#endif
    /* RHYTHM on its own pair until its distortion send is taken. */
    for (unsigned i = 0; i < EL_TRACKS; ++i) {
        float *l = i == EL_AREA_BASS - 1u ? b->bass_l : i == EL_AREA_RHYTHM - 1u ? b->rhythm_l : b->synth_l;
        float *r = i == EL_AREA_BASS - 1u ? b->bass_r : i == EL_AREA_RHYTHM - 1u ? b->rhythm_r : b->synth_r;
        st_render(&e->track[i], l + pos, r + pos, b->syn_dly + pos, b->syn_rev + pos, n, bpm);
        prof_add(e, EL_PROF_RHYTHM + i, &pt);
    }
    if (pt - t0 > e->synth_peak) e->synth_peak = pt - t0;
    e->syn_ticks += pt - t0;
}

/* The split bus (render_sources): how far the second core got with the
 * block before's bus_pre (1) and bus_dist (2), on a cache line of its own. */
static volatile int split_done __attribute__((aligned(64)));
static int par_state;   /* this stretch's job: 0 none, 1 handed over, 2 finished, 3 the second core gave up */
static EL_DSP_CODE int job_wait(el_engine_t *e)
{
    if (par_state == 1) par_state = e->par_wait() ? 3 : 2;
    return par_state == 3 ? -1 : 0;
}

static EL_DSP_CODE void synth_job(uint32_t arg)
{
    (void)arg;
    el_engine_t *e = synth_args.e;
    if (synth_args.split) {   /* the block before's sends and distortion first: the first core waits for them */
        uint32_t t0 = prof_now();
        bus_pre(e, synth_args.split);
        uint32_t t1 = prof_now();
        EL_FENCE();
        split_done = 1;
        EL_FENCE();
        bus_dist(e, synth_args.split);
        uint32_t t2 = prof_now();
        split_pre_ticks = t1 - t0;
        split_dist_ticks = t2 - t1;
        EL_FENCE();
        split_done = 2;
        EL_FENCE();
    }
    render_synths(e, synth_args.b, synth_args.pos, synth_args.n);
    if (synth_args.bus) bus_stage(e, synth_args.bus);   /* the block before's effects and master */
}

/* First core: wait until the second core has done part (1 bus_pre, 2
 * bus_dist) of the split bus; when it gave up, do what is missing here. On
 * the host the "second core" runs its job when waited for. */
#ifndef EL_JOIN_TICKS
#define EL_JOIN_TICKS 96000u   /* 4 ms of the platform's 24 MHz counter; then wait for the whole job */
#endif
static EL_DSP_CODE void bus_join(el_engine_t *e, el_bus_t *b, int part)
{
#if defined(EL_PLATFORM)
    uint32_t t0 = prof_now();
    while (split_done < part && par_state == 1) {
        EL_FENCE();
        if (prof_now() - t0 > EL_JOIN_TICKS) job_wait(e);
    }
#else
    if (split_done < part) job_wait(e);
#endif
    if (split_done < 1) { split_pre_ticks = split_dist_ticks = 0; bus_pre(e, b); split_done = 1; }
    if (part >= 2 && split_done < 2) { bus_dist(e, b); split_done = 2; }
}

#if defined(FM1_HOST_TEST)
int el_test_bus_mode;   /* host tests: 0 by the times, else EL_BUS_* + 1 */
#endif
static inline uint32_t umax(uint32_t a, uint32_t b) { return a > b ? a : b; }
/* Where the block before's effects and master go: EL_BUS_C0 all on the
 * first core after the drums, EL_BUS_SPLIT its sends and distortion on the
 * second before its synths (the rest on the first), EL_BUS_C1 all on the
 * second after its synths. Whichever ends soonest by the last block's
 * times: drums D, synths S, bus_pre P, distortion X, the rest Q. */
enum { EL_BUS_C0, EL_BUS_SPLIT, EL_BUS_C1 };
static EL_DSP_CODE int bus_place(const el_engine_t *e)
{
#if defined(FM1_HOST_TEST)
    if (el_test_bus_mode) return el_test_bus_mode - 1;
#endif
    uint32_t D = e->prev_drum_ticks, S = e->prev_syn_ticks, P = e->prev_pre_ticks, X = e->prev_dist_ticks, Q = e->prev_post_ticks;
    uint32_t c0 = umax(D + P + X + Q, S), split = umax(D + Q, P + X + S), c1 = umax(D, S + P + X + Q);
    return split <= c0 && split <= c1 ? EL_BUS_SPLIT : c1 < c0 ? EL_BUS_C1 : EL_BUS_C0;
}

static EL_DSP_CODE void render_sources(el_engine_t *e, el_bus_t *b, int pos, int n)
{
    /* Drum key, Follow BASS: the BASS area's transposition (docs/adr/0016). */
    e->drums.kit.key_shift = e->track[EL_AREA_BASS - 1].transpose;
    synth_args.e = e;
    synth_args.b = b;
    synth_args.pos = pos;
    synth_args.n = n;
    /* Two cores: the effects and master of the block before run meanwhile
     * (bus_place). They touch only the block before's buses and the
     * effects' and master's own state. */
    /* In the stretch that covers at least half of what is left of the block
     * (the last one at the latest): a step splits a block, and a short
     * stretch leaves the second core's synths little to overlap with. */
    el_bus_t *done = bus_pending && 2 * n >= (int)b->frames - pos ? bus_pending : 0;
    int place = done && e->par_run ? bus_place(e) : EL_BUS_C0;
    if (done) bus_pending = 0;
    synth_args.bus = place == EL_BUS_C1 ? done : 0;
    synth_args.split = place == EL_BUS_SPLIT ? done : 0;
    split_done = 0;
    EL_FENCE();
    par_state = e->par_run && e->par_run(synth_job, 0) ? 1 : 0;
    if (!par_state) { place = EL_BUS_C0; synth_args.bus = synth_args.split = 0; }
    uint32_t pt = prof_now(), t0 = pt;
    dr_render(&e->drums, b->kick + pos, b->drum_l + pos, b->drum_r + pos, b->rev + pos, b->gate + pos, b->dly + pos, n);
    prof_add(e, EL_PROF_DRUMS, &pt);
    e->drum_ticks += pt - t0;
    if (done && place == EL_BUS_C0) bus_stage(e, done);
    if (done && place == EL_BUS_SPLIT) bus_post(e, done, 0, 1);
    if (!par_state || job_wait(e)) {             /* one core, or the second gave up */
        render_synths(e, b, pos, n);
        if (place == EL_BUS_C1) bus_stage(e, done);
    }
    par_state = 0;
    if (done) bus_out = done;
}

/* Note values of the punch-ins (white keys while one is held): length in
 * 16ths, and every how many steps their pattern starts again. */
const char *const el_punch_div_names[EL_PUNCH_DIVS] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const float div_16ths[EL_PUNCH_DIVS] = {4.0f, 2.0f, 4.0f / 3.0f, 1.0f, 2.0f / 3.0f, 0.5f};
static const uint8_t div_reset[EL_PUNCH_DIVS] = {4, 2, 4, 1, 2, 1};
static const char *const crush_names[EL_PUNCH_DIVS] = {"12 BIT", "10 BIT", "8 BIT", "6 BIT", "5 BIT", "4 BIT"};
static const char *const phaser_names[EL_PUNCH_DIVS] = {"1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
static const char *const tape_names[EL_PUNCH_DIVS] = {"1/16", "1/8", "3/16", "1/4", "3/8", "1/2"};
static const float tape_16ths[EL_PUNCH_DIVS] = {1.0f, 2.0f, 3.0f, 4.0f, 6.0f, 8.0f};
static const char *const step_names[EL_REPEAT_STEPS] = {"STEP 1", "STEP 2", "STEP 3", "STEP 4", "STEP 5", "STEP 6",
    "STEP 7", "STEP 8", "STEP 9", "STEP 10", "STEP 11", "STEP 12", "STEP 13", "STEP 14", "STEP 15", "STEP 16"};

const char *el_punch_value_name(unsigned n, unsigned v)
{
    if (n >= EL_PUNCHES || (1u << n) == EL_PUNCH_THROW) return NULL;
    if ((1u << n) == EL_PUNCH_REPEAT) return v < EL_REPEAT_STEPS ? step_names[v] : NULL;
    if (v >= EL_PUNCH_DIVS) return NULL;
    if ((1u << n) == EL_PUNCH_CRUSH) return crush_names[v];
    if ((1u << n) == EL_PUNCH_PHASER) return phaser_names[v];
    if ((1u << n) == EL_PUNCH_TAPE) return tape_names[v];
    return el_punch_div_names[v];
}

/* A step fired in this block at frame stutter_sync: the 16th grid. */
static EL_DSP_CODE int on_grid(const el_engine_t *e, unsigned i, unsigned div)
{
    return (int)i == e->stutter_sync && e->sync_step % div_reset[div] == 0;
}

/* Reverb throw (held): the dry mix (and its sends) fades out slowly, over
 * two beats, and while it fades it feeds the big hall (without the kick,
 * which would thump in a big room; darkened to about 2.5 kHz). Then only
 * the hall stays. Let go: the dry mix is back in 20 ms, the hall rings out
 * (fx.c). */
static EL_DSP_CODE void punch_throw(el_engine_t *e, el_bus_t *b, unsigned frames)
{
    float *kick = b->kick, *drum_l = b->drum_l, *drum_r = b->drum_r, *bass_l = b->bass_l, *bass_r = b->bass_r;
    float *synth_l = b->synth_l, *synth_r = b->synth_r, *rhythm_l = b->rhythm_l, *rhythm_r = b->rhythm_r;
    float *rev = b->rev, *gate = b->gate, *dly = b->dly;
    int on = (e->punch & EL_PUNCH_THROW) != 0;
    if (!on && e->dry_gain >= 1.0f) return;
    float beat = 60.0f / dsp_max(e->transport.bpm, 30.0f) * EL_SAMPLE_RATE;
    float down = 1.0f / (2.0f * beat), up = 1.0f / (0.02f * EL_SAMPLE_RATE);
    for (unsigned i = 0; i < frames; ++i) {
        e->dry_gain = dsp_clamp(e->dry_gain + (on ? -down : up), 0.0f, 1.0f);
        float g = e->dry_gain * e->dry_gain;   /* slow at first, then away */
        float mix = 0.5f * (drum_l[i] + drum_r[i] + 0.5f * (bass_l[i] + bass_r[i]) + synth_l[i] + synth_r[i] +
                            rhythm_l[i] + rhythm_r[i]);
        e->throw_lp += (mix - e->throw_lp) * 0.3f;   /* one pole, about 2.5 kHz */
        kick[i] *= g; drum_l[i] *= g; drum_r[i] *= g; bass_l[i] *= g; bass_r[i] *= g;
        synth_l[i] *= g; synth_r[i] *= g; rhythm_l[i] *= g; rhythm_r[i] *= g;
        dly[i] *= g; gate[i] *= g;
        rev[i] = rev[i] * g + (on ? e->throw_lp * e->dry_gain * 1.8f : 0.0f);
    }
}

/* Stutter (held): the finished mix gated at the chosen note value (1/16
 * unless a white key chose another), open for the first half of each, with
 * 1.5 ms edges, on the grid of the steps. */
static EL_DSP_CODE void punch_stutter(el_engine_t *e, el_bus_t *b, unsigned frames)
{
    float *left = b->left, *right = b->right;
    unsigned which = e->punch & EL_PUNCH_STUTTER, div = e->punch_div[0];
    if (!which && e->stutter_gain >= 1.0f) return;
    float sixteenth = 15.0f / dsp_max(e->transport.bpm, 30.0f) * EL_SAMPLE_RATE;
    float rate = 1.0f / (sixteenth * div_16ths[div]), edge = 1.0f / (0.0015f * EL_SAMPLE_RATE);
    for (unsigned i = 0; i < frames; ++i) {
        if (on_grid(e, i, div)) e->stutter_phase = 0.0f;
        e->stutter_phase += rate;
        if (e->stutter_phase >= 1.0f) e->stutter_phase -= 1.0f;
        float target = !which || e->stutter_phase < 0.5f ? 1.0f : 0.0f;
        e->stutter_gain += dsp_clamp(target - e->stutter_gain, -edge, edge);
        left[i] *= e->stutter_gain;
        right[i] *= e->stutter_gain;
    }
}

static EL_DSP_CODE void put(int16_t *m, uint32_t i, float x) { m[i] = (int16_t)(dsp_clamp(x, -1.0f, 1.0f) * 32767.0f); }

/* Tape stop (held): the mix (mono, at half rate in its buffer region) plays
 * at a speed falling from 1 to 0 over the chosen length (white keys: 1/8 ..
 * 4 bars, an 8th unless chosen), pitch and tempo dropping together. The
 * region holds a quarter of a second of lag, enough for a real stop up to
 * about half a second; on longer stops, once the lag is that far behind, the
 * playback slips forward half the region in a 25 ms cross-fade, the pitch
 * still falling. It takes whatever comes before it, the other punch-ins
 * included. Let go: live again in 10 ms. */
static EL_DSP_CODE float tape_read(const int16_t *m, float rp, uint32_t cap)
{
    uint32_t k = (uint32_t)rp, k1 = k + 1u < cap ? k + 1u : 0u;
    return (m[k] + (m[k1] - m[k]) * (rp - (float)k)) * (1.0f / 32767.0f);
}

static EL_DSP_CODE void punch_tape(el_engine_t *e, el_bus_t *b, unsigned frames)
{
    float *left = b->left, *right = b->right;
    el_fx_t *fx = &e->fx;
    int held = (e->punch & EL_PUNCH_TAPE) != 0;
    const uint32_t cap = FX_TAPE_REGION;
    if (!held && !(fx->users & FX_USE_TAPE)) return;
    if (held && !(fx->users & FX_USE_TAPE)) {
        fx_borrow(fx, FX_USE_TAPE);
        e->tape_mix = 0;
        e->tape_wp = 0;
        e->tape_half = 0;
        e->tape_rp = (float)cap - 1.5f;   /* just behind what is written */
        e->tape_xf = -1.0f;
        e->tape_t = 0;
        e->tape_rate = 1;
    }
    int16_t *m = fx_region(fx, FX_USE_TAPE);
    float sixteenth = 15.0f / dsp_max(e->transport.bpm, 30.0f) * EL_SAMPLE_RATE, xf = 1.0f / (0.01f * EL_SAMPLE_RATE);
    float stop_len = dsp_clamp(sixteenth * tape_16ths[e->punch_div[2]], 0.04f * EL_SAMPLE_RATE, 20.0f * EL_SAMPLE_RATE);
    const float slip_at = (float)cap - 800.0f, slip_xf = 1.0f / (0.025f * EL_SAMPLE_RATE);
    for (unsigned i = 0; i < frames; ++i) {
        float l = left[i], r = right[i];
        e->tape_acc += 0.5f * (l + r);
        e->tape_half ^= 1u;
        if (!e->tape_half) {
            put(m, e->tape_wp, 0.5f * e->tape_acc);
            e->tape_acc = 0.0f;
            e->tape_wp = e->tape_wp + 1u < cap ? e->tape_wp + 1u : 0u;
        }
        if (held) {
            e->tape_t += 1.0f;
            e->tape_rate = dsp_max(0.0f, 1.0f - e->tape_t / stop_len);
            e->tape_mix = dsp_min(1.0f, e->tape_mix + xf);
        } else e->tape_mix = dsp_max(0.0f, e->tape_mix - xf);
        float lag = (float)e->tape_wp + 0.5f * e->tape_half - e->tape_rp;
        if (lag < 0.0f) lag += (float)cap;
        if (e->tape_xf < 0.0f && lag > slip_at) {
            /* A second head half the region further on takes over. */
            e->tape_rp2 = e->tape_rp + 0.5f * (float)cap;
            if (e->tape_rp2 >= (float)cap) e->tape_rp2 -= (float)cap;
            e->tape_xf = 0.0f;
        }
        float y = tape_read(m, e->tape_rp, cap), step = 0.5f * e->tape_rate;
        e->tape_rp += step;
        if (e->tape_rp >= (float)cap) e->tape_rp -= (float)cap;
        if (e->tape_xf >= 0.0f) {
            float g = e->tape_xf;
            y = y * dsp_sqrt(1.0f - g) + tape_read(m, e->tape_rp2, cap) * dsp_sqrt(g);
            e->tape_rp2 += step;
            if (e->tape_rp2 >= (float)cap) e->tape_rp2 -= (float)cap;
            e->tape_xf += slip_xf;
            if (e->tape_xf >= 1.0f) { e->tape_rp = e->tape_rp2; e->tape_xf = -1.0f; }
        }
        y *= dsp_min(1.0f, e->tape_rate * 6.0f);   /* the last moments fade: no click at standstill */
        left[i] = l + (y - l) * e->tape_mix;
        right[i] = r + (y - r) * e->tape_mix;
    }
    if (!held && e->tape_mix <= 0.0f) fx_release(fx, FX_USE_TAPE);
}

/* Delay (held): the mix goes into a dub echo (mono, at half rate in its
 * region) at the chosen note value (1/8 unless a white key chose another;
 * at most half a second), feedback 72 %, darkened and thinned on every
 * round. A new note value glides there like a tape echo. Let go: nothing
 * more goes in, the echoes ring out; the region is given back once they are
 * gone. */
static EL_DSP_CODE void punch_delay(el_engine_t *e, el_bus_t *b, unsigned frames)
{
    float *left = b->left, *right = b->right;
    el_fx_t *fx = &e->fx;
    int held = (e->punch & EL_PUNCH_DELAY) != 0;
    const uint32_t cap = FX_DELAY_REGION;
    float sixteenth = 15.0f / dsp_max(e->transport.bpm, 30.0f) * EL_SAMPLE_RATE;
    float target = dsp_clamp(0.5f * sixteenth * div_16ths[e->punch_div[4]], 64.0f, (float)(cap - 4u));
    if (!held && !(fx->users & FX_USE_DELAY)) return;
    if (held && !(fx->users & FX_USE_DELAY)) {
        fx_borrow(fx, FX_USE_DELAY);
        e->dl_wp = 0;
        e->dl_half = 0;
        e->dl_in = e->dl_acc = e->dl_lp = e->dl_hp = e->dl_hpx = e->dl_env = 0.0f;
        e->dl_time = target;
    }
    int16_t *m = fx_region(fx, FX_USE_DELAY);
    const float ramp = 1.0f / (0.005f * EL_SAMPLE_RATE), lp = 0.45f, hp = 0.979f;   /* about 4.5 kHz and 150 Hz */
    for (unsigned i = 0; i < frames; ++i) {
        e->dl_time += (target - e->dl_time) * 0.0004f;
        float pos = (float)e->dl_wp + (e->dl_half ? 0.5f : 0.0f) - e->dl_time;
        if (pos < 0.0f) pos += (float)cap;
        uint32_t k = (uint32_t)pos, k1 = k + 1u < cap ? k + 1u : 0u;
        float f = pos - (float)k, y = (m[k] + (m[k1] - m[k]) * f) * (1.0f / 32767.0f);
        e->dl_in = held ? dsp_min(1.0f, e->dl_in + ramp) : dsp_max(0.0f, e->dl_in - ramp);
        float x = e->dl_in * 0.5f * (left[i] + right[i]) + 0.72f * y;
        e->dl_lp += (x - e->dl_lp) * lp;
        float h = hp * (e->dl_hp + e->dl_lp - e->dl_hpx);
        e->dl_hpx = e->dl_lp;
        e->dl_hp = h;
        e->dl_acc += h;
        e->dl_half ^= 1u;
        if (!e->dl_half) {
            put(m, e->dl_wp, dsp_tanh(0.5f * e->dl_acc));
            e->dl_acc = 0.0f;
            e->dl_wp = e->dl_wp + 1u < cap ? e->dl_wp + 1u : 0u;
        }
        left[i] += 0.8f * y;
        right[i] += 0.8f * y;
        e->dl_env = dsp_max(dsp_abs(y), e->dl_env * 0.9999f);
    }
    if (!held && e->dl_in <= 0.0f && e->dl_env < 0.0002f) fx_release(fx, FX_USE_DELAY);
}

/* Bitcrusher (held): fewer bits and a lower rate (white keys: 12 bit and
 * every sample .. 4 bit and every 8th), 5 ms in and out. */
static EL_DSP_CODE void punch_crush(el_engine_t *e, el_bus_t *b, unsigned frames)
{
    float *left = b->left, *right = b->right;
    static const float levels[EL_PUNCH_DIVS] = {2048.0f, 512.0f, 128.0f, 32.0f, 16.0f, 8.0f};
    static const uint8_t hold[EL_PUNCH_DIVS] = {1, 2, 3, 4, 6, 8};
    int held = (e->punch & EL_PUNCH_CRUSH) != 0;
    if (!held && e->crush_mix <= 0.0f) return;
    unsigned v = e->punch_div[5];
    float q = levels[v], ramp = 1.0f / (0.005f * EL_SAMPLE_RATE);
    for (unsigned i = 0; i < frames; ++i) {
        if (++e->crush_n >= hold[v]) {
            e->crush_n = 0;
            for (unsigned c = 0; c < 2; ++c) {
                float x = dsp_clamp(c ? right[i] : left[i], -1.0f, 1.0f) * q;
                e->crush_hold[c] = (float)(int32_t)(x + (x >= 0.0f ? 0.5f : -0.5f)) / q;
            }
        }
        e->crush_mix = held ? dsp_min(1.0f, e->crush_mix + ramp) : dsp_max(0.0f, e->crush_mix - ramp);
        left[i] += (e->crush_hold[0] - left[i]) * e->crush_mix;
        right[i] += (e->crush_hold[1] - right[i]) * e->crush_mix;
    }
}

/* Phaser (held): six all-passes per side swept between 200 Hz and 3 kHz
 * once per chosen length (white keys: 1/4 .. 8 bars, a bar unless chosen),
 * the sides a quarter turn apart, some feedback. It starts at the bottom of
 * its sweep; 10 ms in and out. */
static EL_DSP_CODE void punch_phaser(el_engine_t *e, el_bus_t *b, unsigned frames)
{
    float *left = b->left, *right = b->right;
    static const float lengths[EL_PUNCH_DIVS] = {4.0f, 8.0f, 16.0f, 32.0f, 64.0f, 128.0f};
    int held = (e->punch & EL_PUNCH_PHASER) != 0;
    if (!held && e->ph_mix <= 0.0f) return;
    if (held && e->ph_mix <= 0.0f) {
        e->ph_phase = 0.0f;
        memset(e->ph_z, 0, sizeof e->ph_z);
        e->ph_fb[0] = e->ph_fb[1] = 0.0f;
    }
    float sixteenth = 15.0f / dsp_max(e->transport.bpm, 30.0f) * EL_SAMPLE_RATE;
    float rate = 1.0f / (sixteenth * lengths[e->punch_div[6]]), ramp = 1.0f / (0.01f * EL_SAMPLE_RATE);
    for (unsigned i = 0; i < frames; ++i) {
        if ((i & 15u) == 0) {
            for (unsigned c = 0; c < 2; ++c) {
                float ph = e->ph_phase + (c ? 0.25f : 0.0f);
                float tri = 0.5f - 0.5f * dsp_cos(2.0f * DSP_PI * ph);   /* 0 at the bottom */
                float fc = 200.0f * dsp_exp2(tri * 3.9f);                /* 200 Hz .. 3 kHz */
                float t = dsp_tan(DSP_PI * fc / EL_SAMPLE_RATE);
                e->ph_a[c] = (t - 1.0f) / (t + 1.0f);
            }
        }
        e->ph_phase += rate;
        if (e->ph_phase >= 1.0f) e->ph_phase -= 1.0f;
        e->ph_mix = held ? dsp_min(1.0f, e->ph_mix + ramp) : dsp_max(0.0f, e->ph_mix - ramp);
        for (unsigned c = 0; c < 2; ++c) {
            float x = c ? right[i] : left[i], a = e->ph_a[c], y = x + 0.5f * e->ph_fb[c];
            for (unsigned s = 0; s < 6; ++s) {
                float o = a * y + e->ph_z[c][s];
                e->ph_z[c][s] = y - a * o;
                y = o;
            }
            e->ph_fb[c] = y;
            float out = 0.5f * (x + y);
            if (c) right[i] = x + (out - x) * e->ph_mix;
            else left[i] = x + (out - x) * e->ph_mix;
        }
    }
}

static EL_DSP_CODE void render_bus(el_engine_t *e, unsigned frames)
{
    el_bus_t *b = &bus_set[bus_next];
    float *kick = b->kick, *drum_l = b->drum_l, *drum_r = b->drum_r, *bass_l = b->bass_l, *bass_r = b->bass_r;
    float *synth_l = b->synth_l, *synth_r = b->synth_r, *rev = b->rev, *gate = b->gate, *dly = b->dly;
    float *rhythm_l = b->rhythm_l, *rhythm_r = b->rhythm_r, *syn_rev = b->syn_rev, *syn_dly = b->syn_dly;
    el_cmd_t c;
    e->prev_syn_ticks = e->syn_ticks; e->prev_drum_ticks = e->drum_ticks;   /* (bus_place) */
    e->prev_pre_ticks = e->pre_ticks; e->prev_dist_ticks = e->dist_ticks; e->prev_post_ticks = e->post_ticks;
    e->syn_ticks = e->drum_ticks = e->pre_ticks = e->dist_ticks = e->post_ticks = 0;
    while (el_queue_pop(&e->queue, &c)) apply(e, &c);
    while (el_queue_pop(&e->midi_queue, &c)) apply(e, &c);
    dr_process_commands(&e->drums);
    el_transport_t *t = &e->transport;
    el_live_begin(e->track, t->running);
    t->swing = e->drums.pattern[e->drums.current].swing;
    for (unsigned i = 0; i < frames; ++i)
        kick[i] = drum_l[i] = drum_r[i] = bass_l[i] = bass_r[i] = synth_l[i] = synth_r[i] = rev[i] = gate[i] = dly[i] =
            rhythm_l[i] = rhythm_r[i] = syn_rev[i] = syn_dly[i] = 0.0f;
    unsigned pos = 0, guard = 0;
    b->stutter_sync = -1;
    b->frames = frames;
    while (pos < frames && guard++ < 64) {
        int n = (int)(frames - pos);
        n = el_transport_frames_until(t, n);
        n = dr_frames_until(&e->drums, n);
        for (unsigned i = 0; i < EL_TRACKS; ++i) n = st_frames_until(&e->track[i], n);
        render_sources(e, b, (int)pos, n);
        uint32_t step;
        if (el_transport_advance(t, n, &step)) {
            b->stutter_sync = (int)(pos + (unsigned)n);   /* the punch-ins' grid starts on the steps */
            b->sync_step = step;
            if (e->punch & EL_PUNCH_REPEAT) {
                /* Repeat (held): every 16th the chosen step of the bar (white
                 * keys 1-16; it starts with one) plays again in
                 * every area, the playheads going on underneath. */
                unsigned target = e->punch_div[3];
                dr_step_at(&e->drums, step, t->last_length, target);
                for (unsigned i = 0; i < EL_TRACKS; ++i) st_step_at(&e->track[i], step, t->last_length, target);
            } else {
                dr_step(&e->drums, step, t->last_length);
                for (unsigned i = 0; i < EL_TRACKS; ++i) st_step(&e->track[i], step, t->last_length);
            }
        }
        if (t->running && t->step) {   /* the live loops: 6 ticks a 16th, as far as the 16th has gone (docs/adr/0058) */
            uint32_t sub = (uint32_t)(t->since_step * 6.0f / dsp_max(t->last_length, 1.0f));
            el_live_ticks((t->step - 1u) * 6u + (sub > 5u ? 5u : sub) + 1u);
        }
        pos += (unsigned)n;
    }
    if (pos < frames) render_sources(e, b, (int)pos, (int)(frames - pos));
    if (bus_pending) {   /* (no stretch took it) */
        el_bus_t *done = bus_pending;
        bus_pending = 0;
        bus_stage(e, done);
        bus_out = done;
    }
    if (e->par_run && EL_BUS_SETS > 1u) {   /* two cores: its effects and master during the next block */
        bus_pending = b;
        bus_next = (bus_next + 1u) % EL_BUS_SETS;
        return;
    }
    bus_stage(e, b);
    bus_out = b;
}

/* Effects, master and punch-ins of one block's buses (b->left / right), in
 * three parts. With two cores the first two can run on the second core
 * (render_sources): bus_pre reads and changes the buses (sends, reverb
 * throw, distortion send), bus_dist turns the distortion send into its wet
 * signal (only its own buffer and state), bus_post does the rest (reverb,
 * delay, gated reverb, the distortion's return, master, punch-ins). */
static EL_DSP_CODE void bus_pre(el_engine_t *e, el_bus_t *b)
{
    unsigned frames = b->frames;
    float *kick = b->kick, *drum_l = b->drum_l, *drum_r = b->drum_r, *bass_l = b->bass_l, *bass_r = b->bass_r;
    float *synth_l = b->synth_l, *synth_r = b->synth_r, *rev = b->rev, *dly = b->dly;
    float *rhythm_l = b->rhythm_l, *rhythm_r = b->rhythm_r, *syn_rev = b->syn_rev, *syn_dly = b->syn_dly;
    for (unsigned i = 0; i < frames; ++i) { rev[i] += syn_rev[i]; dly[i] += syn_dly[i]; }
    /* BASS always in mono (its chorus and unison spread fold to the middle). */
    for (unsigned i = 0; i < frames; ++i) bass_l[i] = bass_r[i] = 0.5f * (bass_l[i] + bass_r[i]);
    punch_throw(e, b, frames);
    /* Distortion send per area (mono), its return on the drum bus. */
    const uint8_t *fv = e->fx.v;
    float sb = fv[FX_DIST_SEND_BEAT] / 127.0f, sr = fv[FX_DIST_SEND_RHYTHM] / 127.0f;
    float ss = fv[FX_DIST_SEND_STRINGS] / 127.0f, sa = fv[FX_DIST_SEND_BASS] / 127.0f;
    sb *= sb; sr *= sr; ss *= ss; sa *= sa;
    /* OPTIONS DIST BASS DRUM: FULL LOWS. Each type cuts below f_t (one
     * pole) before its drive, which leaves little of an 808 kick (a sine
     * around 50 Hz). With FULL LOWS the kick's send gets 1 + (f_t / 25 Hz
     * - 1) x its 25 Hz low-pass, so it reaches the drive as if cut only
     * below 25 Hz. By default (PEDAL) it goes in like the rest. */
    float ft = dist_tight_hz(fv[FX_DIST_MODE]), kick_boost = e->option[EL_OPT_DIST_KICK_FULL] ? ft / 25.0f - 1.0f : 0.0f;
    const float kick_lp = 1.0f - 0.99644f;   /* 25 Hz one pole */
    for (unsigned i = 0; i < frames; ++i) {
        e->kick_low += (kick[i] - e->kick_low) * kick_lp;
        float kick_send = kick[i] + kick_boost * e->kick_low;
        dist_send[i] = sb * (kick_send + 0.5f * (drum_l[i] + drum_r[i])) + sr * 0.5f * (rhythm_l[i] + rhythm_r[i]) +
                       ss * 0.5f * (synth_l[i] + synth_r[i]) + sa * 0.5f * (bass_l[i] + bass_r[i]);
        synth_l[i] += rhythm_l[i];
        synth_r[i] += rhythm_r[i];
    }
}

/* One bus delayed by DIST_LATENCY samples, in place; tail holds the
 * samples of the block before. Plain loops: no libc on the audio path. */
static EL_DSP_CODE void delay_dry(float *x, float *tail, unsigned frames)
{
    enum { N = DIST_LATENCY };
    if (frames >= N) {
        float keep[N];
        for (unsigned k = 0; k < N; ++k) keep[k] = x[frames - N + k];
        for (unsigned i = frames - 1u; i >= N; --i) x[i] = x[i - N];
        for (unsigned k = 0; k < N; ++k) { x[k] = tail[k]; tail[k] = keep[k]; }
    } else {
        for (unsigned i = 0; i < frames; ++i) {
            float out = tail[0];
            for (unsigned k = 0; k + 1u < N; ++k) tail[k] = tail[k + 1u];
            tail[N - 1u] = x[i];
            x[i] = out;
        }
    }
}

/* The distortion send comes back DIST_LATENCY samples late: with little
 * drive, or the soft TUBE, it is nearly a delayed copy of the send, and
 * added to the dry mix as it was it combed it (notches from 920 Hz up).
 * So the dry buses run the same samples late, always (a latency that
 * jumped with the send would click); the wet joins them aligned. */
static EL_DSP_CODE void bus_align_dry(el_engine_t *e, el_bus_t *b)
{
    unsigned frames = b->frames;
    delay_dry(b->kick, e->dry_tail[0], frames);
    delay_dry(b->drum_l, e->dry_tail[1], frames);
    delay_dry(b->drum_r, e->dry_tail[2], frames);
    delay_dry(b->bass_l, e->dry_tail[3], frames);   /* (mono: the right one is a copy) */
    for (unsigned i = 0; i < frames; ++i) b->bass_r[i] = b->bass_l[i];
    delay_dry(b->synth_l, e->dry_tail[4], frames);
    delay_dry(b->synth_r, e->dry_tail[5], frames);
}

static int dist_wet;   /* bus_dist: the distortion has a return to mix */
static EL_DSP_CODE void bus_dist(el_engine_t *e, el_bus_t *b)
{
    dist_wet = fx_distortion_process(&e->fx, dist_send, (int)b->frames);
}

/* fx_ticks: the time of bus_pre and bus_dist when they ran here; split: they
 * run on the second core (render_sources), wait for them */
static EL_DSP_CODE void bus_post(el_engine_t *e, el_bus_t *b, uint32_t fx_ticks, int split)
{
    unsigned frames = b->frames;
    el_transport_t *t = &e->transport;
    if (split) bus_join(e, b, 1);
    e->stutter_sync = b->stutter_sync;
    e->sync_step = b->sync_step;
    uint32_t pt = prof_now(), t0 = pt;
    /* Effect returns sit with the synths (high-passed, gently ducked). */
    fx_render(&e->fx, b->dly, b->rev, b->gate, b->synth_l, b->synth_r, (int)frames, t->bpm);
    if (split) {
        bus_join(e, b, 2);
        fx_ticks = split_pre_ticks + split_dist_ticks;
        e->pre_ticks += split_pre_ticks;
        e->dist_ticks += split_dist_ticks;
    }
    bus_align_dry(e, b);
    if (dist_wet) fx_distortion_mix(&e->fx, dist_send, b->drum_l, b->drum_r, (int)frames);
    e->prof[EL_PROF_FX] += fx_ticks;
    prof_add(e, EL_PROF_FX, &pt);
    mb_process(&e->mix, b->kick, b->drum_l, b->drum_r, b->bass_l, b->bass_r, b->synth_l, b->synth_r, b->left, b->right, (int)frames);
    prof_add(e, EL_PROF_MASTER, &pt);
    punch_delay(e, b, frames);
    punch_crush(e, b, frames);
    punch_phaser(e, b, frames);
    punch_stutter(e, b, frames);
    punch_tape(e, b, frames);
    prof_add(e, EL_PROF_PUNCH, &pt);
    e->post_ticks += pt - t0;
    ++e->blocks;
}

static EL_DSP_CODE void bus_stage(el_engine_t *e, el_bus_t *b)
{
    uint32_t t0 = prof_now();
    bus_pre(e, b);
    uint32_t t1 = prof_now();
    bus_dist(e, b);
    uint32_t t2 = prof_now();
    e->pre_ticks += t1 - t0;
    e->dist_ticks += t2 - t1;
    bus_post(e, b, t2 - t0, 0);
}

EL_DSP_CODE void el_render(el_engine_t *e, int32_t *output, unsigned frames)
{
    if (frames > EL_BLOCK) frames = EL_BLOCK;
    render_bus(e, frames);
    float g = e->master;
    for (unsigned i = 0; i < frames; ++i) {
        output[2 * i] = (int32_t)(el_clampf(g * bus_out->left[i], -1.0f, 1.0f) * 8388607.0f);
        output[2 * i + 1] = (int32_t)(el_clampf(g * bus_out->right[i], -1.0f, 1.0f) * 8388607.0f);
    }
}

EL_DSP_CODE void el_render_float(el_engine_t *e, float *output, unsigned frames)
{
    if (frames > EL_BLOCK) frames = EL_BLOCK;
    render_bus(e, frames);
    float g = e->master;
    for (unsigned i = 0; i < frames; ++i) {
        output[2 * i] = g * bus_out->left[i];
        output[2 * i + 1] = g * bus_out->right[i];
    }
}
