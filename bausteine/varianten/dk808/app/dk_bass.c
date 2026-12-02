/* SPDX-License-Identifier: GPL-3.0-only */
/* Kombi 808 + 101 (ADR 0049): der Bereich BASS mit dem SH-101, bedient wie BASS in FM1-Electro (ui/el_ui.c), Teil von
 * dk_ui.c (DK_WITH_SH). LFO = BASS (noch einmal: nächste Seite), FX = BEAT.
 *
 *   Tasten          spielen den SH-101 (OCT −/+ Oktave); der Sequencer läuft: Tasten transponieren (wie SH-101)
 *   KNOB 1–4        die Regler der Seite: FILTER, ENVELOPE, OSC, MOD, PERFORM, FX, ARP
 *   PRESETS         Sound (INIT, dann die 14 Werkssounds); ALGORITHM Tempo
 *   REC             Step-Aufnahme wie das SH-101: jede Taste ein Step (gedrückt, während die vorige gehalten ist:
 *                   gebunden; die letzte Taste eine Pause; GLO + Taste: die Note davor einen Step länger); REC: fertig
 *   SEQ             Sequencer an/aus; EDIT + REC: Folge löschen
 *   ARP             Arpeggiator an/aus (Seite ARP: Modus, Rate, Oktaven, Gate) */

enum { SHP_FILTER, SHP_ENV, SHP_OSC, SHP_MOD, SHP_MOD2, SHP_PERF, SHP_FX, SHP_ARP, SHP_N };
enum { SK_P, SK_DLY, SK_REV, SK_DST, SK_LVL, SK_ARP };
typedef struct { const char *name; uint8_t kind, idx; } shk_t;
static const char *const shp_names[SHP_N] = {"FILTER", "ENVELOPE", "OSC", "MOD", "MOD 2", "PERFORM", "FX", "ARP"};
static const shk_t shp[SHP_N][4] = {
    {{"CUTOFF", SK_P, P_CUTOFF}, {"RESO", SK_P, P_RESO}, {"ENV", SK_P, P_ENV}, {"KYBD", SK_P, P_KYBD}},
    {{"ATTACK", SK_P, P_ATTACK}, {"DECAY", SK_P, P_DECAY}, {"SUSTAIN", SK_P, P_SUSTAIN}, {"RELEASE", SK_P, P_RELEASE}},
    {{"PULSE", SK_P, P_PULSE}, {"SAW", SK_P, P_SAW}, {"SUB", SK_P, P_SUB}, {"NOISE", SK_P, P_NOISE}},
    {{"RATE", SK_P, P_LFO_RATE}, {"MOD", SK_P, P_MOD}, {"VCF MOD", SK_P, P_VCF_LFO}, {"WAVE", SK_P, P_LFO_WAVE}},
    {{"SYNC", SK_P, P_LFO_SYNC}, {"INVERT", SK_P, P_LFO_INV}, {"KEY TRIG", SK_P, P_LFO_TRIG}, {"SNAP", SK_P, P_MOD_SNAP}},   /* (wie POLY-8P + MONO-101, 0.1.5) */
    {{"DRIVE", SK_P, P_DRIVE}, {"GLIDE", SK_P, P_GLIDE}, {"VCA", SK_P, P_VCA}, {"VOLUME", SK_P, P_VOLUME}},
    {{"DLY SEND", SK_DLY, 0}, {"REV SEND", SK_REV, 0}, {"DST SEND", SK_DST, 0}, {"LEVEL", SK_LVL, 0}},
    {{"ARP", SK_ARP, ARP_ON}, {"MODE", SK_ARP, ARP_MODE}, {"RATE", SK_ARP, ARP_DIV}, {"OCT", SK_ARP, ARP_OCT}},
};
static const uint8_t arp_max_sh[ARP_N] = {1, 4, FX_DIVS - 1, 3, 127, 1};
static const char *const arp_mode_names[5] = {"UP", "DOWN", "UP/DN", "RAND", "ORDER"};
static const char *const arp_div_names[FX_DIVS] = {"1/32", "1/16T", "1/16", "1/16.", "1/8T", "1/8", "1/8.", "1/4T", "1/4", "1/4.", "1/2", "1/1"};
static struct { uint8_t page, rec, rec_cur, rec_key, rec_note; uint32_t keys_prev; uint8_t held[27]; } bs = {0, 0, 0, 0xff, 0xff, 0, {0}};

static void bass_sound(unsigned idx)            /* 0 = INIT, sonst Werkssound idx − 1 */
{
    us.sh_idx = (uint8_t)(idx > NREC ? 0 : idx);
    for (unsigned i = 0; i < SH_NP; i++) us.sh_v[i] = init_sh[i];
    if (us.sh_idx) { const sh_recipe_t *r = &recipes[us.sh_idx - 1u]; for (unsigned k = 0; k < r->n; k++) us.sh_v[r->kv[k][0]] = r->kv[k][1]; }
    for (unsigned i = 0; i < SH_NP; i++) ev_put(EV_SET, 1, i, us.sh_v[i]);
}
static void bass_push(void)
{
    for (unsigned i = 0; i < SH_NP; i++) { if (us.sh_v[i] > prm_sh[i].max) us.sh_v[i] = init_sh[i]; ev_put(EV_SET, 1, i, us.sh_v[i]); }
    ev_put(EV_LEVEL, 1, us.sh_level, 0);
    ev_put(EV_SEND, 1, 0, us.sh_send[0]); ev_put(EV_SEND, 1, 1, us.sh_send[1]);
    for (unsigned a = 0; a < ARP_N; a++) { if (us.sh_arp[a] > arp_max_sh[a]) us.sh_arp[a] = 0; ev_put(EV_ARP, 1, a, us.sh_arp[a]); }
    sh_dist = us.sh_dist * (1.0f / 127.0f);
}
static void bass_defaults(void)
{
    us.sh_level = 100; us.sh_oct = 0; us.sh_send[0] = us.sh_send[1] = 0; us.sh_dist = 0;
    static const uint8_t arp_def[ARP_N] = {0, 0, 2, 0, 80, 0};
    memcpy(us.sh_arp, arp_def, ARP_N);
    us.sh_idx = 3;                              /* ACID */
    for (unsigned i = 0; i < SH_NP; i++) us.sh_v[i] = init_sh[i];
    { const sh_recipe_t *r = &recipes[us.sh_idx - 1u]; for (unsigned k = 0; k < r->n; k++) us.sh_v[r->kv[k][0]] = r->kv[k][1]; }
}
static knob_t bass_knob(unsigned i)
{
    knob_t k = {"", 0, 0, {0}, 0x3f3b};
    const shk_t *s = &shp[bs.page % SHP_N][i];
    k.name = s->name;
    switch (s->kind) {
    case SK_P:
        k.value = us.sh_v[s->idx]; k.max = prm_sh[s->idx].max;
        if (s->idx == P_LFO_RATE && us.sh_v[P_LFO_SYNC]) {   /* SYNC: RATE als Notenwert (die 32 Stufen von sh101.c update_lfo_rate) */
            static const char *const syn[32] = {"16 BARS", "15 BARS", "14 BARS", "13 BARS", "12 BARS", "11 BARS", "10 BARS", "9 BARS",
                "8 BARS", "7 BARS", "6 BARS", "5 BARS", "4 BARS", "3 BARS", "2 BARS", "6/4", "2/1T", "1 BAR", "1/2.", "1/1T", "1/2",
                "1/4.", "1/2T", "1/4", "1/8.", "1/4T", "1/8", "1/16.", "1/8T", "1/16", "1/32.", "1/16T"};
            unsigned i = (k.value * 31u + (unsigned)k.max / 2u) / (unsigned)k.max;
            str_cpy(k.text, syn[i > 31u ? 31u : i], sizeof k.text);
        } else if (prm_sh[s->idx].text) prm_sh[s->idx].text((uint8_t)k.value, k.text);
        break;
    case SK_DLY: k.value = us.sh_send[0]; k.max = 127; break;
    case SK_REV: k.value = us.sh_send[1]; k.max = 127; break;
    case SK_DST: k.value = us.sh_dist; k.max = 127; break;
    case SK_LVL: k.value = us.sh_level; k.max = 127; break;
    default:
        k.value = us.sh_arp[s->idx]; k.max = arp_max_sh[s->idx];
        if (s->idx == ARP_ON) str_cpy(k.text, k.value ? "ON" : "OFF", sizeof k.text);
        else if (s->idx == ARP_MODE) str_cpy(k.text, arp_mode_names[k.value % 5], sizeof k.text);
        else if (s->idx == ARP_DIV) str_cpy(k.text, arp_div_names[k.value % FX_DIVS], sizeof k.text);
        else if (s->idx == ARP_OCT) fmt_int(k.text, k.value + 1);
        break;
    }
    if (!k.text[0]) fmt_int(k.text, k.value);
    return k;
}
static void bass_set(unsigned i, int v)
{
    const shk_t *s = &shp[bs.page % SHP_N][i];
    knob_t k = bass_knob(i);
    v = clampi(v, 0, k.max);
    switch (s->kind) {
    case SK_P: us.sh_v[s->idx] = (uint8_t)v; ev_put(EV_SET, 1, s->idx, (uint32_t)v); break;
    case SK_DLY: us.sh_send[0] = (uint8_t)v; ev_put(EV_SEND, 1, 0, (uint32_t)v); break;
    case SK_REV: us.sh_send[1] = (uint8_t)v; ev_put(EV_SEND, 1, 1, (uint32_t)v); break;
    case SK_DST: us.sh_dist = (uint8_t)v; sh_dist = v * (1.0f / 127.0f); break;
    case SK_LVL: us.sh_level = (uint8_t)v; ev_put(EV_LEVEL, 1, (uint32_t)v, 0); break;
    default: us.sh_arp[s->idx] = (uint8_t)v; ev_put(EV_ARP, 1, s->idx, (uint32_t)v); break;
    }
    ui.touched = (uint8_t)i; ui.touched_at = ui.now;
    keep_later();
}
static void bass_turn(unsigned i, int d)
{
    knob_t k = bass_knob(i);
    if (!d) return;
    int step = d;
    if (k.max > 16) { int a = d < 0 ? -d : d; step = d * (a >= 3 ? 3 : a == 2 ? 2 : 1); }
    bass_set(i, k.value + step);
}
/* Step-Aufnahme wie das SH-101 (gm_ui.c seq_rec) */
static void bass_rec(int on)
{
    if (on) {
        bs.rec = 1; bs.rec_cur = 0; bs.rec_key = bs.rec_note = 0xff;
        ev_put(EV_SEQ, 1, SQ_ON, 0);
        notice("STEP REC: KEYS = STEPS  REC = DONE");
        return;
    }
    bs.rec = 0;
    if (bs.rec_cur) {
        ev_put(EV_SEQ_LEN, 1, bs.rec_cur, 0); ev_put(EV_SEQ, 1, SQ_ON, 1);
        notice("SEQUENCE PLAYING");
    } else notice("NOTHING RECORDED: SEQ KEPT");
    keep_later();
}
static void bass_rec_key(uint32_t k, uint8_t note, uint32_t keys)
{
    unsigned s = bs.rec_cur, glo = (fm1_in.buttons >> BTN_GLO) & 1u;
    if (s >= SEQ_STEPS) { notice("64 STEPS: REC TO FINISH"); return; }
    if (k == 26u) { sq.note[1][s] = 0; sq.flag[1][s] = SQ_REST; bs.rec_key = bs.rec_note = 0xff; bs.rec_cur++; return; }
    if (glo && s > 0 && bs.rec_note != 0xff) { sq.flag[1][s - 1u] |= SQ_TIE; sq.note[1][s] = bs.rec_note; sq.flag[1][s] = 0; bs.rec_cur++; return; }
    if (s > 0 && bs.rec_key < 27u && (keys >> bs.rec_key & 1u)) sq.flag[1][s - 1u] |= SQ_TIE;
    sq.note[1][s] = note; sq.flag[1][s] = 0;
    bs.rec_key = (uint8_t)k; bs.rec_note = note;
    bs.rec_cur++;
    ev_put(EV_ON, 1, note, 100); ev_put(EV_OFF, 1, note, 0);   /* (zu hören) */
}
static void bass_keys(uint32_t keys)
{
    uint32_t down = keys & ~bs.keys_prev, up = bs.keys_prev & ~keys;
    bs.keys_prev = keys;
    for (uint32_t k = 0; k < 27u; k++) {
        if (down >> k & 1u) {
            uint8_t note = (uint8_t)clampi(53 + 12 * us.sh_oct + (int)k, 0, 127);
            if (bs.rec) { bass_rec_key(k, note, keys); continue; }
            bs.held[k] = note;
            ev_put(EV_ON, 1, note, 100);
        }
        if ((up >> k & 1u) && bs.held[k]) { ev_put(EV_OFF, 1, bs.held[k], 0); bs.held[k] = 0; }
    }
}
static void bass_release_all(void)
{
    for (uint32_t k = 0; k < 27u; k++) if (bs.held[k]) { ev_put(EV_OFF, 1, bs.held[k], 0); bs.held[k] = 0; }
    bs.keys_prev = fm1_in.notes;
}
static void bass_buttons(uint32_t pressed, unsigned hold)
{
    if (pressed & (1u << BTN_REC)) {
        if (hold & HOLD_EDIT) { ev_put(EV_SEQ, 1, SQ_ON, 0); ev_put(EV_SEQ_LEN, 1, 0, 0); notice("SEQ CLEARED"); }
        else bass_rec(!bs.rec);
    }
    if (pressed & (1u << BTN_SEQ)) {
        if (!sq.len[1]) notice("NO SEQUENCE: REC TO RECORD");
        else { int on = !sq.cfg[1][SQ_ON]; ev_put(EV_SEQ, 1, SQ_ON, (uint32_t)on); notice(on ? "SEQ ON" : "SEQ OFF"); }
    }
    if (pressed & (1u << BTN_ARP)) { us.sh_arp[ARP_ON] ^= 1u; ev_put(EV_ARP, 1, ARP_ON, us.sh_arp[ARP_ON]); notice(us.sh_arp[ARP_ON] ? "ARP ON" : "ARP OFF"); }
    if (pressed & (1u << BTN_OCT_DOWN)) { if (us.sh_oct > -3) { bass_release_all(); us.sh_oct--; } }
    if (pressed & (1u << BTN_OCT_UP)) { if (us.sh_oct < 3) { bass_release_all(); us.sh_oct++; } }
}
static void bass_encoders(int32_t pre, int32_t *k)
{
    if (pre) {
        int i = clampi((int)us.sh_idx + (pre > 0 ? 1 : -1), 0, (int)NREC);
        bass_sound((unsigned)i);
        notice(i ? recipes[i - 1].name : "INIT");
        keep_later();
    }
    for (unsigned i = 0; i < 4u; i++) bass_turn(i, k[i]);
}
static void bass_lights(void)
{
    int slow = (ui.now / 400u) & 1u;
    for (unsigned i = 0; i < 4u; i++) { static const uint8_t ab[4] = {BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO}; fm1_led_key(ab[i], i == 3u); fm1_led_key_glow(ab[i], i != 3u); }
    if (sq.cfg[1][SQ_ON] && slow) fm1_led_key(BTN_SEQ, 0);
    if (us.sh_arp[ARP_ON] && slow) fm1_led_key(BTN_ARP, 0);
    if (bs.rec) fm1_led_key(BTN_REC, (ui.now / 125u) & 1u);
    fm1_led_key(BTN_OCT_DOWN, us.sh_oct < 0); fm1_led_key(BTN_OCT_UP, us.sh_oct > 0);
    for (uint32_t k = 0; k < 27u; k++) fm1_led_key(KEY_LED(k), (fm1_in.notes >> k & 1u) != 0);
}
static void bass_draw(void)
{
    char t[24], *q;
    P(4, 36, 2, us.sh_idx ? recipes[us.sh_idx - 1u].name : "INIT", 0x3f3b);
    q = put(t, "SH-101  OCT "); if (us.sh_oct > 0) *q++ = '+'; fmt_int(q, us.sh_oct);
    Q(4, 58, 1, t, DIM);
    {   /* die Folge: Balken je Step, der laufende hell */
        unsigned n = bs.rec ? bs.rec_cur : sq.len[1], at = sq_view_at[1];
        int lo = 127, hi = 0;
        q = put(t, bs.rec ? "REC STEP " : "STEPS "); fmt_int(q, (int32_t)(bs.rec ? bs.rec_cur + 1u : n));
        Q(4, 70, 1, t, bs.rec ? RED : DIM);
        for (unsigned i = 0; i < n && i < SEQ_STEPS; i++) if (!(sq.flag[1][i] & SQ_REST)) { if (sq.note[1][i] < lo) lo = sq.note[1][i]; if (sq.note[1][i] > hi) hi = sq.note[1][i]; }
        for (unsigned i = 0; i < n && i < SEQ_STEPS; i++) {
            int32_t x = 4 + (int32_t)(i % 16u) * 14, y = 82 + (int32_t)(i / 16u) * 24;
            uint16_t c = (sq.cfg[1][SQ_ON] && i == at) ? TEXT : (sq.flag[1][i] & SQ_REST) ? FAINT : 0x3f3b;
            if (sq.flag[1][i] & SQ_REST) R(x, y + 16, 11, 2, c);
            else { int32_t h = 4 + (hi > lo ? (sq.note[1][i] - lo) * 16 / (hi - lo) : 8); R(x, y + 20 - h, 11, h, c); if (sq.flag[1][i] & SQ_TIE) R(x + 11, y + 14, 3, 2, c); }
        }
    }
}
static void bass_footer(void)
{
    Q(4, FOOT_Y + 1, 1, shp_names[bs.page % SHP_N], 0x3f3b);
    if (sq.cfg[1][SQ_ON]) Q(70, FOOT_Y + 1, 1, "SEQ", GREEN);
    if (us.sh_arp[ARP_ON]) Q(100, FOOT_Y + 1, 1, "ARP", GREEN);
    for (unsigned i = 0; i < 4u; i++) {
        knob_t k = bass_knob(i);
        int x = (int)i * 60;
        uint16_t c = ui.touched == i && ui.now - ui.touched_at < 1500u ? TEXT : k.color;
        Q(x + 4, FOOT_Y + 10, 1, k.name, DIM);
        P(x + 4, FOOT_Y + 19, str_len(k.text) > 4 ? 1 : 2, k.text, c);
        if (k.max) R(x + 4, FOOT_Y + 36, 52 * k.value / k.max, 3, c);
    }
}
