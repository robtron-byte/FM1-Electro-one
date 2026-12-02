/* SPDX-License-Identifier: GPL-3.0-only */
/* Batterieanzeige (FM1-Electro-one ADR 0065, U19): klein im Kopf jeder Seite, nur auf dem Bedienkern, nie im Audio.
 *
 * Messen: fm1_adc_read(FM1_ADC_BATT) = PB1 über einen Spannungsteiler (fm1_adc.h), 10 Bit. Alle GM_BATT_MS ein Wert aus
 * 8 Lesungen, geglättet (gleitender Mittelwert, 1/4). Schwellen wie in der Original-Firmware des FM-1, übernommen aus
 * fm1-x0x (github.com/charlesvestal/fm1-x0x, GPL-3.0, firmware/src/app/plat_fm1.c; dieselben Werte nutzen melodee und
 * dxsloop): roh ≥ 591 drei Striche (voll), ≥ 561 zwei, ≥ 531 einer, darunter leer. fm1-x0x glättet langsamer
 * (raw += (b − raw) / 32 je Lesung); hier je 3 s mit 1/4, damit der Anstieg beim Laden nach etwa einer Minute sichtbar wird.
 * Prozent (nur für SYSTEM und andere Bedienungen): linear von 531 (0 %) bis 620 (100 %), begrenzt.
 *
 * Laden: Den Ladezustand des AC79 (P33-Register CHARGE_FULL_FLAG, LDO5V) liest nur das SDK über den PMU-Bus, den die
 * eigene Plattform nicht spricht. Deshalb: lädt = ein USB-Host ist da (Plattform: usb_host_live(), Aufzählung ohne
 * Ruhezustand) oder die Spannung steigt (≥ GM_BATT_RISE Rohwerte über 60 s). Ein reines Ladegerät erkennt nur der
 * Anstieg (also mit Verzögerung); am vollen Akku steigt nichts mehr, dann gilt „voll“ ohne Blitz.
 *
 * Emulator (kein Akku): ohne gültigen Wert (Rohwert außerhalb 200…1000) zeigt die Anzeige nichts. Testwerte zum Bauen:
 * -DGM_BATT_TEST=<Prozent> (fest) und -DGM_BATT_TEST_CHG=1 (lädt).
 *
 * Für Firmwares mit eigenem Zeichnen (FM1-Electro): gm_batt_poll(now, usb) aufrufen und gm_batt.pct (0…100),
 * gm_batt.level (0…3 Striche), gm_batt.charging, gm_batt.low, gm_batt.valid lesen; gm_batt_draw braucht R/FRAME des Gerüsts. */
#ifndef GM_BATT_H
#define GM_BATT_H
#include <stdint.h>
#ifndef GM_BATT_RAW_3
#define GM_BATT_RAW_3 591                       /* drei Striche, voll (Original-Firmware, über fm1-x0x) */
#endif
#ifndef GM_BATT_RAW_2
#define GM_BATT_RAW_2 561                       /* zwei Striche */
#endif
#ifndef GM_BATT_RAW_1
#define GM_BATT_RAW_1 531                       /* ein Strich; darunter leer: rot, blinkt */
#endif
#ifndef GM_BATT_RAW_100
#define GM_BATT_RAW_100 620                     /* 100 % (nur die Prozentangabe) */
#endif
#ifndef GM_BATT_MS
#define GM_BATT_MS 3000u                        /* höchstens alle 3 s messen */
#endif
#ifndef GM_BATT_RISE
#define GM_BATT_RISE 3                          /* Anstieg in 60 s (Rohwerte), ab dem „lädt“ gilt */
#endif
#ifndef GM_BATT_RED
#define GM_BATT_RED RGB(255, 40, 40)            /* fast leer */
#endif
_Static_assert(GM_BATT_RAW_100 > GM_BATT_RAW_3 && GM_BATT_RAW_3 > GM_BATT_RAW_2 && GM_BATT_RAW_2 > GM_BATT_RAW_1, "Batterie: Schwellen");

typedef struct {
    uint8_t valid, pct, level, charging, low;
    uint16_t raw;                               /* geglättet, für SYSTEM */
} gm_batt_t;
static gm_batt_t gm_batt;
static uint32_t gm_batt_t0, gm_batt_avg4;      /* (avg4: Mittelwert × 4) */
static uint16_t gm_batt_hist[20];               /* je 3 s ein Wert: die letzte Minute */
static uint8_t gm_batt_hn;

static void gm_batt_poll(uint32_t now, int usb_live)
{
    if (gm_batt_t0 && now - gm_batt_t0 < GM_BATT_MS) return;
    gm_batt_t0 = now ? now : 1u;
#if defined(GM_BATT_TEST)
    (void)usb_live;
    gm_batt.valid = 1; gm_batt.raw = (uint16_t)(GM_BATT_RAW_1 - 1 + (GM_BATT_TEST) * (GM_BATT_RAW_100 - GM_BATT_RAW_1 + 1) / 100);   /* Prozent → Rohwert */
#ifdef GM_BATT_TEST_CHG
    gm_batt.charging = (uint8_t)(GM_BATT_TEST_CHG);
#endif
#else
    {
        uint32_t sum = 0, n = 0;
        for (uint32_t i = 0; i < 8u; i++) { int32_t a = fm1_adc_read(FM1_ADC_BATT); if (a >= 0) { sum += (uint32_t)a; n++; } }
        if (!n) { gm_batt.valid = 0; return; }
        sum /= n;
        if (sum < 200u || sum > 1000u) { gm_batt.valid = 0; return; }   /* (kein Akku, Emulator) */
        gm_batt_avg4 = gm_batt.valid ? gm_batt_avg4 - gm_batt_avg4 / 4u + sum : sum * 4u;
        gm_batt.valid = 1;
        gm_batt.raw = (uint16_t)(gm_batt_avg4 / 4u);
    }
    {
    }
    {   /* lädt: USB-Host da oder Anstieg über die letzte Minute */
        unsigned i = gm_batt_hn % 20u;          /* der Platz, der vor 60 s beschrieben wurde */
        uint16_t old = gm_batt_hn >= 20u ? gm_batt_hist[i] : gm_batt_hn ? gm_batt_hist[0] : gm_batt.raw;
        gm_batt_hist[i] = gm_batt.raw;
        gm_batt_hn = (uint8_t)(gm_batt_hn < 39u ? gm_batt_hn + 1u : 20u);
        gm_batt.charging = (uint8_t)(usb_live || (int32_t)gm_batt.raw - (int32_t)old >= GM_BATT_RISE);
    }
#endif
    {
        int32_t r = gm_batt.raw, p = (r - GM_BATT_RAW_1) * 100 / (GM_BATT_RAW_100 - GM_BATT_RAW_1);
        gm_batt.pct = (uint8_t)(p < 0 ? 0 : p > 100 ? 100 : p);
        gm_batt.level = (uint8_t)(r >= GM_BATT_RAW_3 ? 3 : r >= GM_BATT_RAW_2 ? 2 : r >= GM_BATT_RAW_1 ? 1 : 0);
    }
    gm_batt.low = (uint8_t)(gm_batt.level == 0u && !gm_batt.charging);   /* leer: rot, blinkt */
}

#ifdef GM_BATT_DRAW
/* 13 × 7 Pixel: Körper 11 × 7, Pol 2 × 3. Füllung in 3 Strichen; lädt: grün und durchlaufend; leer: rot, 1 Hz */
static void gm_batt_draw(int32_t x, int32_t y, uint32_t now)
{
    uint16_t c;
    int32_t f;
    if (!gm_batt.valid) return;
    c = gm_batt.charging ? T_GREEN : gm_batt.low ? GM_BATT_RED : T_DIM;
    if (gm_batt.low && (now / 500u & 1u)) return;           /* blinkt */
    FRAME(x, y, 11, 7, c);
    R(x + 11, y + 2, 2, 3, c);
    f = gm_batt.charging && gm_batt.level < 3u ? (int32_t)((now / 400u) % (4u - gm_batt.level)) + gm_batt.level : gm_batt.level;
    if (f > 3) f = 3;
    for (int32_t k = 0; k < f; k++) R(x + 2 + k * 3, y + 2, 2, 3, c);   /* Striche 2 px breit, 1 px Abstand */
}
#endif
#endif
