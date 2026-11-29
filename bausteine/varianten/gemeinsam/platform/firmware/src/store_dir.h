/* SPDX-License-Identifier: GPL-3.0-only */
/* Speicher je Firmware (FM1-Electro-one, ADR 0056), nur FM-1. Mehrere Firmwares liegen nacheinander auf einem Gerät
 * (Web-Installer); jede behält ihre Sounds, Sets, Folgen und ihr Journal, keine überschreibt fremde Daten.
 *
 *   0x97000..0xA6FFF  alt, nur lesen: FM1-Electro (0x97000.., 8 Sektoren) und die alten Journale (16 Sektoren)
 *   0xA7000           Verzeichnis: 128 Einträge zu 32 Byte, nur angehängt; Zustand nur durch Bitlöschen geändert
 *   0xA8000..0xDFFFF  Pool, 56 Sektoren: je Firmware ein Bereich (Journal-Sektoren, dann je Blob ein Sektor)
 *   0xF4000.., 0xFC000 alt, nur lesen: die alten Blobs, die alten Einstellungen
 *
 * Ein Eintrag gehört der Firmware mit diesem STORE_MAGIC (Kennungen werden geteilt, STORE_MAGIC nicht). Zustand:
 * 0xFFFFFFFF beansprucht (Kopie läuft), 0xFFFF0000 bereit, 0 freigegeben. Ein Stromausfall lässt höchstens einen
 * halben Eintrag (CRC falsch: zählt nicht, sein Bereich bleibt frei) oder eine beanspruchte Kopie (wird beim nächsten
 * Start wiederholt) zurück. Fremde Einträge werden nie gelöscht, nur auf Wunsch freigegeben (Bitlöschen).
 *
 * Beim Beanspruchen (erster Start dieser Firmware) kommen ihre alten Stände mit: Blobs, deren Kopf ihr STORE_MAGIC
 * trägt, und der neueste gültige Satz ihres alten Journals (jr_magic, Satzlänge jr_rec).
 *
 * Braucht vom Einbinder: st_read, fl_erase4k, fl_write (Quelle im RAM), fm1_wdt_feed, flash_ok, BLOBS_AT, NBLOB. */
#ifndef STORE_DIR_H
#define STORE_DIR_H
#include <stdint.h>

#define SD_DIR_AT 0x000A7000u
#define SD_POOL_AT 0x000A8000u
#define SD_POOL_N 56u
#define SD_LEG_JR_AT 0x00097000u                /* die alten Journale (SLOTS_AT, 16 Sektoren) */
#define SD_LEG_JR_SECT 16u
enum { SD_JR = 4, SD_ENT = 32, SD_NENT = 4096 / SD_ENT, SD_NAME = 8, SD_LIVE_MAX = 16, SD_BUF = 256, SD_REC_MAX = 512 };
enum { SD_OK = 0, SD_FULL = -1, SD_NOFLASH = -2, SD_IO = -3 };
#define SD_TAG 0x31445344u                      /* "DSD1" */
#define SD_CLAIM 0xFFFFFFFFu
#define SD_READY 0xFFFF0000u
#define SD_FREED 0x00000000u

typedef struct {
    uint32_t tag, magic;
    char name[SD_NAME];
    uint16_t first, count;                      /* Sektoren im Pool */
    uint16_t blobs, jr;                         /* Blob-Maske, Journal-Sektoren */
    uint32_t crc, state;
} sd_ent_t;
_Static_assert(sizeof(sd_ent_t) == SD_ENT, "ein Eintrag 32 Byte");

typedef struct {
    uint32_t magic;                             /* STORE_MAGIC dieser Firmware */
    const char *name;                           /* APP_PKG */
    uint16_t blobs;                             /* Maske der benutzten Blobs */
    uint16_t jr;                                /* Journal-Sektoren (0 oder SD_JR) */
    uint32_t jr_magic, jr_rec;                  /* altes Journal zum Übernehmen (0: keins) */
} sd_cfg_t;

typedef struct { sd_ent_t e; uint8_t idx; } sd_live_t;
#ifndef SD_ATTR
#define SD_ATTR __attribute__((section(".pool"), aligned(4)))   /* (nur beim Start gebraucht; das RAM ist knapp) */
#endif
static uint8_t sd_on;                           /* der eigene Bereich ist offen */
static uint32_t sd_base;                        /* Adresse des eigenen Bereichs */
static uint16_t sd_mask, sd_jrn;
static sd_live_t sd_tab[SD_LIVE_MAX] SD_ATTR;   /* die lebenden (nicht freigegebenen) Einträge */
static unsigned sd_ntab;
static int sd_next;                             /* nächster freier Platz im Verzeichnis, -1: voll */
static uint8_t sd_buf[SD_REC_MAX] SD_ATTR;      /* (Kopien) */

static uint32_t sd_crc(const sd_ent_t *e)       /* FNV über alles vor crc */
{
    const uint8_t *p = (const uint8_t *)e;
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < 24u; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}
static int sd_valid(const sd_ent_t *e) { return e->tag == SD_TAG && e->crc == sd_crc(e) && e->count && e->first + e->count <= SD_POOL_N; }
static int sd_erased(const void *p, uint32_t n) { const uint8_t *b = p; while (n--) if (*b++ != 0xFFu) return 0; return 1; }
static unsigned sd_pop(uint32_t m) { unsigned n = 0; while (m) { n += m & 1u; m >>= 1; } return n; }
static uint32_t sd_sect_at(uint32_t first, uint32_t k) { return SD_POOL_AT + (first + k) * 0x1000u; }
static uint32_t sd_blob_sect(uint32_t mask, uint32_t jr, uint32_t i) { return jr + sd_pop(mask & ((1u << i) - 1u)); }

/* das Verzeichnis lesen: lebende Einträge in die Tabelle, der nächste freie Platz; any: ein gültiger Eintrag */
static int sd_scan(int *any)
{
    sd_ntab = 0; sd_next = 0; *any = 0;
    for (unsigned i = 0; i < SD_NENT; i++) {
        sd_ent_t e;
        if (st_read(SD_DIR_AT + i * SD_ENT, &e, sizeof e)) return SD_IO;
        if (!sd_erased(&e, sizeof e)) sd_next = i + 1u < SD_NENT ? (int)i + 1 : -1;
        if (!sd_valid(&e)) continue;
        *any = 1;
        if (e.state == SD_FREED || sd_ntab >= SD_LIVE_MAX) continue;
        sd_tab[sd_ntab].e = e; sd_tab[sd_ntab].idx = (uint8_t)i; sd_ntab++;
    }
    return SD_OK;
}
static int sd_taken(uint32_t s)
{
    for (unsigned i = 0; i < sd_ntab; i++)
        if (s >= sd_tab[i].e.first && s < (uint32_t)sd_tab[i].e.first + sd_tab[i].e.count) return 1;
    return 0;
}
static int sd_find_run(uint32_t n)              /* erster freier Lauf von n Sektoren, -1: keiner */
{
    for (uint32_t s = 0; s + n <= SD_POOL_N; s++) {
        uint32_t k = 0;
        while (k < n && !sd_taken(s + k)) k++;
        if (k == n) return (int)s;
        s += k;
    }
    return -1;
}
static int sd_set_state(unsigned t, uint32_t st)   /* t: Tabelle; nur Bits löschen */
{
    static uint32_t w;
    w = st;
    if (fl_write(SD_DIR_AT + sd_tab[t].idx * SD_ENT + 28u, (const uint8_t *)&w, 4u)) return SD_IO;
    sd_tab[t].e.state &= st;
    return SD_OK;
}
static int sd_copy(uint32_t from, uint32_t to, uint32_t n)
{
    while (n) {
        uint32_t k = n > SD_BUF ? SD_BUF : n;
        if (st_read(from, sd_buf, k) || fl_write(to, sd_buf, k)) return SD_IO;
        from += k; to += k; n -= k;
    }
    return SD_OK;
}
/* der neueste gültige Satz eines alten Journals (Kopf wie in gm_ui.c: magic, seq, len, crc16, ~seq) */
typedef struct { uint32_t magic, seq; uint16_t len, crc; uint32_t sum; } sd_jr_head_t;
static uint16_t sd_crc16(const uint8_t *p, uint32_t n)   /* CRC-16/CCITT wie jr_crc */
{
    uint16_t c = 0xFFFFu;
    while (n--) { c ^= (uint16_t)(*p++ << 8); for (int k = 0; k < 8; k++) c = c & 0x8000u ? (uint16_t)(c << 1 ^ 0x1021u) : (uint16_t)(c << 1); }
    return c;
}
static int sd_take_journal(const sd_cfg_t *c, uint32_t dst)
{
    uint32_t per = c->jr_rec ? 4096u / c->jr_rec : 0u, best_at = 0, best_seq = 0, have = 0;
    const uint32_t hl = sizeof(sd_jr_head_t);
    if (!c->jr_magic || !per || c->jr_rec > SD_REC_MAX || c->jr_rec <= hl) return 0;
    for (uint32_t s = 0; s < SD_LEG_JR_SECT; s++)
        for (uint32_t r = 0; r < per; r++) {
            uint32_t at = SD_LEG_JR_AT + s * 0x1000u + r * c->jr_rec;
            sd_jr_head_t h;
            if (st_read(at, &h, sizeof h) || h.magic != c->jr_magic || h.sum != ~h.seq || h.len > c->jr_rec - hl) continue;
            if (have && (int32_t)(h.seq - best_seq) <= 0) continue;
            if (st_read(at + hl, sd_buf, h.len) || sd_crc16(sd_buf, h.len) != h.crc) continue;
            best_at = at; best_seq = h.seq; have = 1;
        }
    if (!have) return 0;
    /* Nutzdaten zuerst, der Kopf zuletzt: eine abgebrochene Kopie bleibt ungültig */
    if (sd_copy(best_at + hl, dst + hl, c->jr_rec - hl) || sd_copy(best_at, dst, hl)) return SD_IO;
    return 1;
}
/* Bereich füllen: löschen, dann aus dem alten Bereich (old ≥ 0, Tabelle) oder aus den alten Orten übernehmen */
static int sd_fill(const sd_cfg_t *c, uint32_t first, uint32_t count, int old)
{
    uint32_t took;
    for (uint32_t k = 0; k < count; k++) { fm1_wdt_feed(); if (fl_erase4k(sd_sect_at(first, k), &took)) return SD_IO; }
    if (old >= 0) {   /* wachsen: Journal und vorhandene Blobs aus dem alten Bereich */
        const sd_ent_t *o = &sd_tab[old].e;
        uint32_t jn = o->jr < c->jr ? o->jr : c->jr;
        for (uint32_t k = 0; k < jn; k++) { fm1_wdt_feed(); if (sd_copy(sd_sect_at(o->first, k), sd_sect_at(first, k), 0x1000u)) return SD_IO; }
        for (uint32_t i = 0; i < 16u; i++) {
            if (!(o->blobs >> i & 1u) || !(c->blobs >> i & 1u)) continue;
            fm1_wdt_feed();
            if (sd_copy(sd_sect_at(o->first, sd_blob_sect(o->blobs, o->jr, i)), sd_sect_at(first, sd_blob_sect(c->blobs, c->jr, i)), 0x1000u)) return SD_IO;
        }
        return SD_OK;
    }
    for (uint32_t i = 0; i < NBLOB && i < 16u; i++) {   /* die eigenen alten Blobs: Daten zuerst, der Kopf zuletzt */
        uint32_t h[3], to;
        if (!(c->blobs >> i & 1u)) continue;
        if (st_read(BLOBS_AT + i * 0x1000u, h, sizeof h) || h[0] != c->magic || h[1] > 4096u - sizeof h) continue;
        to = sd_sect_at(first, sd_blob_sect(c->blobs, c->jr, i));
        fm1_wdt_feed();
        if (sd_copy(BLOBS_AT + i * 0x1000u + sizeof h, to + sizeof h, h[1]) || sd_copy(BLOBS_AT + i * 0x1000u, to, sizeof h)) return SD_IO;
    }
    if (c->jr && sd_take_journal(c, sd_sect_at(first, 0)) < 0) return SD_IO;
    return SD_OK;
}
static void sd_use(const sd_ent_t *e) { sd_on = 1; sd_base = sd_sect_at(e->first, 0); sd_mask = e->blobs; sd_jrn = e->jr; }

/* beim Start: den eigenen Bereich öffnen, sonst anlegen (mit Übernahme der alten Stände). SD_FULL: kein Platz,
 * sd_on bleibt 0 (die Firmware speichert dann nicht) */
static int sd_open(const sd_cfg_t *c)
{
    int mine = -1, claim = -1, any;
    uint32_t count = c->jr + sd_pop(c->blobs);
    sd_on = 0;
    if (!flash_ok) return SD_NOFLASH;
    if (sd_scan(&any)) return SD_IO;
    if (!any && sd_next != 0) {   /* nicht leer, aber kein gültiger Eintrag: Reste (Werkszustand), einmal löschen */
        uint32_t took;
        fm1_wdt_feed();
        if (fl_erase4k(SD_DIR_AT, &took) || sd_scan(&any)) return SD_IO;
    }
    for (unsigned t = 0; t < sd_ntab; t++) {
        if (sd_tab[t].e.magic != c->magic) continue;
        if (sd_tab[t].e.state != SD_READY) { claim = (int)t; continue; }
        /* zwei fertige: ein Wachsen wurde nach der Kopie unterbrochen; der neuere gilt, der ältere wird frei */
        if (mine >= 0 && sd_set_state((unsigned)mine, SD_FREED)) return SD_IO;
        mine = (int)t;
    }
    if (claim >= 0) {   /* abgebrochen: gibt es schon einen fertigen Bereich, den behalten; sonst die Kopie wiederholen */
        const sd_ent_t *e = &sd_tab[claim].e;
        if (mine < 0 && e->blobs == c->blobs && e->jr == c->jr) {
            if (sd_fill(c, e->first, e->count, -1) || sd_set_state((unsigned)claim, SD_READY)) return SD_IO;
            sd_use(e);
            return SD_OK;
        }
        if (sd_set_state((unsigned)claim, SD_FREED)) return SD_IO;
    }
    if (mine >= 0 && (sd_tab[mine].e.blobs & c->blobs) == c->blobs && sd_tab[mine].e.jr == c->jr) { sd_use(&sd_tab[mine].e); return SD_OK; }
    {   /* neu (oder wachsen: neuer Bereich, Kopie, dann der alte frei) */
        static sd_ent_t w;
        int first = sd_find_run(count);
        unsigned t;
        if (first < 0 || sd_next < 0 || sd_ntab >= SD_LIVE_MAX) return SD_FULL;
        memset(&w, 0xFF, sizeof w);
        w.tag = SD_TAG; w.magic = c->magic;
        memset(w.name, 0, sizeof w.name);
        for (unsigned k = 0; k < SD_NAME && c->name && c->name[k]; k++) w.name[k] = c->name[k];
        w.first = (uint16_t)first; w.count = (uint16_t)count; w.blobs = c->blobs; w.jr = c->jr;
        w.crc = sd_crc(&w);
        if (fl_write(SD_DIR_AT + (uint32_t)sd_next * SD_ENT, (const uint8_t *)&w, 28u)) return SD_IO;   /* Zustand bleibt FF */
        t = sd_ntab++;
        sd_tab[t].e = w; sd_tab[t].idx = (uint8_t)sd_next;
        sd_next = sd_next + 1 < SD_NENT ? sd_next + 1 : -1;
        if (sd_fill(c, (uint32_t)first, count, mine) || sd_set_state(t, SD_READY)) return SD_IO;
        if (mine >= 0 && sd_set_state((unsigned)mine, SD_FREED)) return SD_IO;
        sd_use(&sd_tab[t].e);
        return SD_OK;
    }
}
/* für MEMORY FULL: die Bereiche der anderen Firmwares (Tabelle), höchstens max */
static unsigned sd_others(uint32_t magic, uint8_t *t, unsigned max)
{
    unsigned n = 0;
    for (unsigned i = 0; i < sd_ntab && n < max; i++) if (sd_tab[i].e.magic != magic && sd_tab[i].e.state != SD_FREED) t[n++] = (uint8_t)i;
    return n;
}
static int sd_release(unsigned t) { return t < sd_ntab ? sd_set_state(t, SD_FREED) : SD_IO; }

/* Adressen im eigenen Bereich; 0: nicht vorhanden (der Treiber verweigert Adresse 0) */
static uint32_t sd_blob_at(uint32_t i) { return sd_on && i < 16u && (sd_mask >> i & 1u) ? sd_base + sd_blob_sect(sd_mask, sd_jrn, i) * 0x1000u : 0u; }
static uint32_t sd_jr_at(void) { return sd_on && sd_jrn ? sd_base : 0u; }
#endif
