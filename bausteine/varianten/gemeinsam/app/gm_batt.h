/* SPDX-License-Identifier: GPL-3.0-only */
/* Batterieanzeige (FM1-Electro-one ADR 0065, U19): klein im Kopf jeder Seite, nur auf dem Bedienkern, nie im Audio.
 *
 * Messen: fm1_adc_read(FM1_ADC_BATT) = PB1 über einen Spannungsteiler (fm1_adc.h), 10 Bit. Alle GM_BATT_MS ein Wert aus
 * 8 Lesungen, geglättet (gleitender Mittelwert, 1/4). Das Teilerverhältnis ist nicht dokumentiert (weder im Repository
 * noch in der Plattform von FM1 Open): die Grenzen sind Konstanten zum Nachstellen am Gerät. Annahme: Teiler 1:2,
 * Referenz 3,3 V → 4,15 V voll ≈ 644, 3,40 V leer ≈ 527. Die Seite SYSTEM zeigt den Rohwert (BAT), damit man die
 * Grenzen am Gerät abliest (voll geladen, kurz vor dem Abschalten) und hier einträgt.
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
 * gm_batt.level (0…4), gm_batt.charging, gm_batt.low, gm_batt.valid lesen; gm_batt_draw braucht R/FRAME des Gerüsts. */
#ifndef GM_BATT_H
#define GM_BATT_H
#include <stdint.h>
#ifndef GM_BATT_RAW_FULL
#define GM_BATT_RAW_FULL 644                    /* ≈ 4,15 V (Annahme Teiler 1:2, 3,3 V), am Gerät nachstellen */
#endif
#ifndef GM_BATT_RAW_EMPTY
#define GM_BATT_RAW_EMPTY 527                   /* ≈ 3,40 V */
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
#ifndef GM_BATT_LOW
#define GM_BATT_LOW 10u                         /* unter 10 %: rot und blinkend */
#endif
_Static_assert(GM_BATT_RAW_FULL > GM_BATT_RAW_EMPTY, "Batterie: voll über leer");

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
    gm_batt.valid = 1; gm_batt.pct = (uint8_t)(GM_BATT_TEST); gm_batt.raw = 0;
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
        int32_t r = gm_batt.raw, p = (r - GM_BATT_RAW_EMPTY) * 100 / (GM_BATT_RAW_FULL - GM_BATT_RAW_EMPTY);
        gm_batt.pct = (uint8_t)(p < 0 ? 0 : p > 100 ? 100 : p);
    }
    {   /* lädt: USB-Host da oder Anstieg über die letzte Minute */
        unsigned i = gm_batt_hn % 20u;          /* der Platz, der vor 60 s beschrieben wurde */
        uint16_t old = gm_batt_hn >= 20u ? gm_batt_hist[i] : gm_batt_hn ? gm_batt_hist[0] : gm_batt.raw;
        gm_batt_hist[i] = gm_batt.raw;
        gm_batt_hn = (uint8_t)(gm_batt_hn < 39u ? gm_batt_hn + 1u : 20u);
        gm_batt.charging = (uint8_t)(usb_live || (int32_t)gm_batt.raw - (int32_t)old >= GM_BATT_RISE);
    }
#endif
    gm_batt.level = (uint8_t)((gm_batt.pct + 12u) / 25u);   /* 0…4 Striche */
    gm_batt.low = (uint8_t)(gm_batt.pct < GM_BATT_LOW && !gm_batt.charging);
}

#ifdef GM_BATT_DRAW
/* 13 × 7 Pixel: Körper 11 × 7, Pol 2 × 3. Füllung in 4 Stufen; lädt: grün und durchlaufend; fast leer: rot, 1 Hz */
static void gm_batt_draw(int32_t x, int32_t y, uint32_t now)
{
    uint16_t c;
    int32_t f;
    if (!gm_batt.valid) return;
    c = gm_batt.charging ? T_GREEN : gm_batt.low ? GM_BATT_RED : T_DIM;
    if (gm_batt.low && (now / 500u & 1u)) return;           /* blinkt */
    FRAME(x, y, 11, 7, c);
    R(x + 11, y + 2, 2, 3, c);
    f = gm_batt.charging && gm_batt.level < 4u ? (int32_t)((now / 400u) % (5u - gm_batt.level)) + gm_batt.level : gm_batt.level;
    if (f > 4) f = 4;
    if (gm_batt.low && f < 1) f = 1;
    if (f) R(x + 2, y + 2, f * 7 / 4, 3, c);
}
#endif
#endif
