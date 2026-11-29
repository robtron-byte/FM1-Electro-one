/* SPDX-License-Identifier: GPL-3.0-only */
/* Host-Test für store_dir.h (Speicher je Firmware, ADR 0056): NOR-Flash (Programmieren löscht nur Bits), Übernahme
 * der alten Stände, A/B/A, MEMORY FULL mit Freigeben, Wachsen, Reste im Verzeichnis, Stromausfall an jeder Stelle.
 * Geschrieben wird nur ins Verzeichnis und in den Pool: jede andere Adresse ist ein Fehler. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define NBLOB 8u
#define BLOBS_AT 0x000F4000u
static uint8_t flash[1u << 20];
static uint8_t flash_ok = 1;
static long ops, cut_at = -1;                   /* Stromausfall: ab Schritt cut_at erreicht nichts mehr den Chip */
static int fails, bad_writes;
#define CHECK(c, ...) do { if (!(c)) { printf("FEHLER: " __VA_ARGS__); printf("\n"); fails++; } } while (0)
static void fm1_wdt_feed(void) {}
static int allowed(uint32_t off, uint32_t n) { return off >= 0xA7000u && off + n <= 0xA8000u + 56u * 0x1000u; }
static int st_read(uint32_t off, void *d, uint32_t n) { if (off + n > sizeof flash) return -1; memcpy(d, flash + off, n); return 0; }
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    (void)took;
    if (off & 0xFFFu || !allowed(off, 0x1000u)) { bad_writes++; return -1; }
    if (cut_at >= 0 && ops >= cut_at) return -1;
    ops++;
    memset(flash + off, 0xFF, 0x1000u);
    return 0;
}
static int fl_write(uint32_t off, const uint8_t *s, uint32_t n)
{
    if (!allowed(off, n)) { bad_writes++; return -1; }
    for (uint32_t i = 0; i < n; i++) {   /* je Byte ein Schritt: ein Ausfall mitten im Schreiben */
        if (cut_at >= 0 && ops >= cut_at) return -1;
        ops++;
        flash[off + i] &= s[i];
    }
    return 0;
}
#define SD_ATTR
#include "store_dir.h"

/* ---- alte Stände legen (wie die Firmwares vor ADR 0056) */
typedef struct { uint32_t magic, seq; uint16_t len, crc; uint32_t sum; } head_t;
static void leg_blob(uint32_t magic, unsigned i, uint8_t fill, uint32_t n)
{
    uint8_t *p = flash + BLOBS_AT + i * 0x1000u;
    uint32_t h[3] = {magic, n, 0x12345678u};
    memset(p, 0xFF, 0x1000u);
    memcpy(p, h, sizeof h);
    memset(p + sizeof h, fill, n);
}
static void leg_jr(uint32_t jmagic, uint32_t rec, uint32_t slot, uint32_t seq, uint8_t fill)
{
    uint32_t per = 4096u / rec;
    uint8_t *p = flash + 0x97000u + (slot / per) * 0x1000u + (slot % per) * rec;
    head_t h = {jmagic, seq, (uint16_t)(rec - 40u), 0, ~seq};
    memset(p + sizeof h, fill, h.len);
    h.crc = sd_crc16(p + sizeof h, h.len);
    memcpy(p, &h, sizeof h);
}
static uint32_t hash(uint32_t lo, uint32_t hi) { uint32_t h = 2166136261u; for (uint32_t i = lo; i < hi; i++) h = (h ^ flash[i]) * 16777619u; return h; }
static uint32_t legacy_hash(void) { return hash(0x97000u, 0xA7000u) ^ hash(0xE0000u, 1u << 20) * 3u; }

static sd_cfg_t cfg(uint32_t magic, const char *name, uint16_t blobs, uint32_t jm, uint32_t rec)
{
    sd_cfg_t c = {magic, name, blobs, SD_JR, jm, rec};
    return c;
}
static void fresh(void)
{
    uint32_t x = 7;
    memset(flash, 0xFF, sizeof flash);
    for (uint32_t i = 0x97000u; i < 0x9F000u; i++) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; flash[i] = (uint8_t)x; }   /* FM1-Electro */
    leg_blob(0x41414141u, 0, 0xA0, 4000u); leg_blob(0x41414141u, 3, 0xA3, 500u); leg_blob(0x42424242u, 4, 0xB4, 3000u);
    for (uint32_t k = 0; k < 40u; k++) leg_jr(0x4A414141u, 512u, 16u + k, 100u + k, (uint8_t)k);   /* A: neuester Satz seq 139 */
    leg_jr(0x4A424242u, 320u, 60u, 7u, 0x77);
    ops = 0; cut_at = -1;
}
/* A: Blobs 0, 3, 4 und Journal; die Übernahme prüfen */
static void check_a(const char *wo)
{
    uint32_t b0 = sd_blob_at(0), b3 = sd_blob_at(3), b4 = sd_blob_at(4), j = sd_jr_at(), h[3];
    head_t jh;
    CHECK(sd_on && b0 && b3 && b4 && j, "%s: A nicht offen", wo);
    if (!sd_on) return;
    memcpy(h, flash + b0, sizeof h);
    CHECK(h[0] == 0x41414141u && h[1] == 4000u && flash[b0 + 12u] == 0xA0 && flash[b0 + 12u + 3999u] == 0xA0, "%s: Blob 0 von A", wo);
    memcpy(h, flash + b3, sizeof h);
    CHECK(h[0] == 0x41414141u && h[1] == 500u && flash[b3 + 12u + 499u] == 0xA3, "%s: Blob 3 von A", wo);
    memcpy(h, flash + b4, sizeof h);
    CHECK(h[0] == 0xFFFFFFFFu, "%s: Blob 4 von B darf nicht zu A", wo);
    memcpy(&jh, flash + j, sizeof jh);
    CHECK(jh.magic == 0x4A414141u && jh.seq == 139u && flash[j + 16u] == 39u, "%s: Journal von A (seq %u)", wo, jh.seq);
}
int main(void)
{
    sd_cfg_t A = cfg(0x41414141u, "SH101", 0x19u, 0x4A414141u, 512u), B = cfg(0x42424242u, "MKS50", 0x1Bu, 0x4A424242u, 320u);
    uint32_t lh, ba, bb;
    /* 1. A zum ersten Mal: Übernahme; die alten Orte und FM1-Electro bleiben, wie sie sind */
    fresh(); lh = legacy_hash();
    CHECK(sd_open(&A) == SD_OK, "A öffnen"); check_a("A neu");
    ba = sd_base;
    /* A schreibt in seinen Bereich */
    { static uint8_t d[16] = "A-NEU"; uint32_t at = sd_blob_at(3) + 12u; CHECK(!fl_write(at + 600u, d, 5), "A schreibt"); }
    /* 2. B: eigener Bereich, eigene Übernahme (Journal 320, Blob 4) */
    CHECK(sd_open(&B) == SD_OK && sd_base != ba, "B eigener Bereich");
    bb = sd_base;
    { head_t jh; memcpy(&jh, flash + sd_jr_at(), sizeof jh); CHECK(jh.magic == 0x4A424242u && jh.seq == 7u, "B Journal"); }
    CHECK(((uint32_t *)(flash + sd_blob_at(4)))[0] == 0x42424242u, "B Blob 4");
    /* 3. A wieder: derselbe Bereich, die neuen Daten da, nichts neu übernommen */
    CHECK(sd_open(&A) == SD_OK && sd_base == ba && !memcmp(flash + sd_blob_at(3) + 612u, "A-NEU", 5), "A wieder: Daten da");
    CHECK(sd_open(&B) == SD_OK && sd_base == bb, "B wieder");
    CHECK(legacy_hash() == lh && !bad_writes, "alte Orte unverändert, keine Schreibzugriffe außerhalb");

    /* 4. voll: Firmwares mit je 8 Sektoren, bis nichts mehr passt; dann eine freigeben */
    {
        unsigned n = 0;
        int rc = SD_OK;
        char nm[8][9];
        while (rc == SD_OK && n < 8u) {
            sd_cfg_t c = cfg(0x50000000u + n, "X", 0x0Fu, 0, 0);
            snprintf(nm[n], sizeof nm[n], "X%u", n); c.name = nm[n];
            rc = sd_open(&c);
            if (rc == SD_OK) n++;
        }
        CHECK(rc == SD_FULL, "Pool voll erwartet (%d nach %u)", rc, n);
        {
            sd_cfg_t c = cfg(0x60000000u, "NEU", 0x0Fu, 0, 0);
            uint8_t t[SD_LIVE_MAX];
            unsigned k;
            CHECK(sd_open(&c) == SD_FULL && !sd_on, "neue Firmware: MEMORY FULL, kein Speichern");
            CHECK(sd_blob_at(0) == 0u && sd_jr_at() == 0u, "ohne Bereich keine Adressen");
            k = sd_others(c.magic, t, SD_LIVE_MAX);
            CHECK(k == n + 2u, "andere Firmwares sichtbar (%u)", k);
            CHECK(sd_release(t[2]) == SD_OK && sd_open(&c) == SD_OK, "nach dem Freigeben passt sie");
        }
        CHECK(sd_open(&A) == SD_OK && sd_base == ba && !memcmp(flash + sd_blob_at(3) + 612u, "A-NEU", 5), "A nach vielen anderen");
    }
    /* 5. wachsen: A braucht Blob 5 dazu: neuer Bereich, Daten mit, der alte frei */
    {
        sd_cfg_t A2 = A;
        A2.blobs = 0x39u;
        fresh();
        CHECK(sd_open(&A) == SD_OK, "A vor dem Wachsen");
        { static uint8_t d[4] = "GRW"; CHECK(!fl_write(sd_blob_at(0) + 4050u, d, 3), "A schreibt"); }
        ba = sd_base;
        CHECK(sd_open(&A2) == SD_OK && sd_base != ba && sd_blob_at(5) != 0u, "A gewachsen");
        CHECK(!memcmp(flash + sd_blob_at(0) + 4050u, "GRW", 3), "Daten beim Wachsen mitgenommen");
        CHECK(sd_open(&A2) == SD_OK, "A2 wieder");
        { int live = 0; for (unsigned i = 0; i < sd_ntab; i++) live += sd_tab[i].e.magic == A.magic && sd_tab[i].e.state != SD_FREED; CHECK(live == 1, "nur ein Bereich für A (%d)", live); }
    }
    /* 6. Reste im Verzeichnis (Werkszustand): einmal gelöscht, dann wie neu */
    {
        uint32_t x = 99;
        fresh();
        for (uint32_t i = 0xA7000u; i < 0xA8000u; i++) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; flash[i] = (uint8_t)x; }
        CHECK(sd_open(&A) == SD_OK, "A über Resten"); check_a("Reste");
    }
    /* 7. Stromausfall an jeder Stelle: (a) A zum ersten Mal, (b) B neben A, (c) Wachsen; danach Neustart ohne Ausfall */
    {
        long total, k;
        unsigned bad = 0;
        fresh(); CHECK(sd_open(&A) == SD_OK, "A (Zählung)"); total = ops;
        for (k = 0; k <= total; k++) {
            fresh(); lh = legacy_hash();
            cut_at = k; (void)sd_open(&A); cut_at = -1;
            if (sd_open(&A) != SD_OK) { bad++; continue; }
            check_a("nach Ausfall");
            if (legacy_hash() != lh || bad_writes) bad++;
        }
        CHECK(!bad, "A: %u von %ld Ausfällen", bad, total);
        printf("store_dir: A, Ausfall an %ld Stellen ok\n", total + 1);

        bad = 0;
        fresh(); sd_open(&A); ba = sd_base; ops = 0; sd_open(&B); total = ops;
        for (k = 0; k <= total; k++) {
            uint32_t ha;
            fresh(); sd_open(&A); ha = hash(ba, ba + 7u * 0x1000u);
            ops = 0; cut_at = k; (void)sd_open(&B); cut_at = -1;
            if (sd_open(&B) != SD_OK || sd_base == ba) { bad++; continue; }
            if (hash(ba, ba + 7u * 0x1000u) != ha || sd_open(&A) != SD_OK || sd_base != ba) bad++;
        }
        CHECK(!bad, "B neben A: %u von %ld Ausfällen", bad, total);
        printf("store_dir: B neben A, Ausfall an %ld Stellen ok (A unberührt)\n", total + 1);

        bad = 0;
        {
            sd_cfg_t A2 = A;
            A2.blobs = 0x39u;
            fresh(); sd_open(&A); ops = 0; sd_open(&A2); total = ops;
            for (k = 0; k <= total; k++) {
                static uint8_t d[4] = "GRW";
                fresh(); sd_open(&A); fl_write(sd_blob_at(0) + 4050u, d, 3);
                ops = 0; cut_at = k; (void)sd_open(&A2); cut_at = -1;
                if (sd_open(&A2) != SD_OK || memcmp(flash + sd_blob_at(0) + 4050u, "GRW", 3)) { bad++; continue; }
                { int live = 0; for (unsigned i = 0; i < sd_ntab; i++) live += sd_tab[i].e.magic == A.magic && sd_tab[i].e.state != SD_FREED; if (live != 1) bad++; }
            }
        }
        CHECK(!bad, "Wachsen: %u von %ld Ausfällen", bad, total);
        printf("store_dir: Wachsen, Ausfall an %ld Stellen ok\n", total + 1);
    }
    CHECK(!bad_writes, "Schreibzugriffe außerhalb von Verzeichnis und Pool: %d", bad_writes);
    if (fails) { printf("store_dir: %d Fehler\n", fails); return 1; }
    printf("store_dir: alles gut (Belegung, Übernahme, A/B/A, voll und freigeben, Wachsen, Ausfälle)\n");
    return 0;
}
