# 0058: FM1-Electro: Live-Aufnahme nach RK-008 als Schleife je Synth-Bereich

- **Status:** angenommen (Wunsch des Nutzers: Live-Aufnahme nach RK-008, ersetzt N6)
- **Stand:** 2026-11-29

## Kontext

Die Solo-Firmwares nehmen schon nach RK-008 auf (ADR 0053, Modul `bausteine/varianten/gemeinsam/shared/seq/syn_live.h`).
FM1-Electro schrieb Live-Aufnahmen bisher in die Steps des Patterns (N6 STRINGS, N16 BASS): Achtel bzw. Sechzehntel,
höchstens 32 Steps, je Step eine Note bzw. ein Akkord. Der Nutzer will dasselbe Verhalten wie in den Solo-Firmwares:
- REC einmal: sofort. REC zweimal: 1 Takt Einzählen.
- Die erste Aufnahme legt die Länge in ganzen Takten fest. Danach Overdub, fest auf 1/16.
- REC übernimmt, PLAY verwirft.
- Die Länge lässt sich verlängern und kürzen.

Das soll in allen Synth-Bereichen gelten und darf den bestehenden Gesten (N28 REC halten usw.) nicht widersprechen.
32 Steps auf 1/16 sind nur 2 Takte. Ganze Takte bis 16 und mehrere Noten übereinander passen nicht ins Pattern.

## Entscheidung

- **Eine Schleife je Synth-Bereich** (RHYTHM, STRINGS, BASS) neben dem Pattern, aus `syn_live.h` mit drei Parts
  (`engine/el_live.c`, `engine/el_live.h`). Sie gehört zum Bereich, nicht zum Platz A–D: Beim Wechsel des Platzes läuft
  sie weiter (eigene Wahl, wie in den Solo-Firmwares). Ihre Noten spielen in den Klang des Bereichs, mit dessen Akkord und
  Arpeggiator (`st_play_key`). Ist der Bereich stumm, schweigt auch die Schleife.
- **Im Takt der Drums.** Der Transport gibt 6 Ticks je 1/16, verteilt über den 1/16 (`el_live_ticks` in
  `el_render_float`). Die erste Aufnahme zählt ab dem Takt, in dem REC kam. Nach REC läuft die Schleife an der Stelle
  weiter, die zum Takt des Transports passt. Einzählen dauert bis zum nächsten Taktstrich, mindestens ein Viertel; von
  STOP aus genau einen Takt. Dafür bekam `syn_live.h` zwei Haken mit den alten Vorgaben: `LV_COUNT_TICKS()` und
  `LV_COMMIT_POS(p, n)`. `test_live` ist unverändert grün.
- **Bedienung** (Bereich im Modus LIVE; im Modus SH-101 STEP und in BEAT bleibt alles, wie es war):
  - REC: Aufnahme sofort, der Groove startet, wenn er stand. REC innerhalb von 0,4 s noch einmal: 1 Takt Einzählen.
    Läuft eine Aufnahme, übernimmt REC sie (`LOOP KEPT`).
  - PLAY während Aufnahme oder Einzählen: Der Durchgang wird verworfen, der Groove läuft weiter.
  - REC 1 s halten (N28): Die Schleife wird geleert, eine neue erste Aufnahme beginnt.
  - EDIT + REC: Hat der Bereich eine Schleife, wird sie geleert, sonst wie bisher das Pattern.
  - GLO + ALGORITHM: Hat der Bereich eine Schleife, ändert es deren Länge (1–16 Takte, groß angezeigt als `LOOP LENGTH`).
    Länger wiederholt den Inhalt, kürzer behält den Anfang. Mit EDIT dazu bleibt das Längere leer bzw. das Ende bleibt.
    Ohne Schleife: Pattern-Länge wie bisher.
  - Anzeige während der Aufnahme: groß `COUNT-IN`, `LOOP REC` mit dem Takt bzw. `LOOP OVERDUB` mit Takt/Länge. REC blinkt.
- **Speichern:** Satz Version 30 (MKS-50-Build) bzw. 31 (JX-8P-Build). Die Schleifen (`EL_LIVE_BYTES` = 4000 Byte, bis
  330 Noten je Bereich) hängen hinter dem bisherigen Inhalt und stehen in derselben CRC. Der Satz ist mit 10,3 KB noch in
  seinen 3 Sektoren, es braucht keinen Sektor mehr. Sätze 28/29 laden ohne Schleifen.
- **Schalter `EL_LIVE_LOOP`** (`engine/el_live.h`), Standard 1. Mit 0 läuft die alte Aufnahme in Steps (N6/N16). Ihre
  Prüfungen in `ui_sim` laufen deshalb mit 0. Die neue Schleife prüft `host/live_test.c` (in `make test`): REC sofort,
  2 Takte, taktgleich und hörbar, Overdub, PLAY verwirft, Länge, Speichern/Laden, EDIT + REC, Einzählen, REC halten.

## Alternativen

- Die Aufnahme weiter in die Steps schreiben: 1/16 hält nur 2 Takte, und mehrere Noten übereinander gehen nicht.
- Eine Schleife je Platz A–D: dreimal so viel Speicher (12 KB), passt nicht in den Satz.
- `syn_live.h` unverändert lassen und die Schleife ab der Übernahme laufen lassen: Sie läge dann neben dem Takt der Drums.

## Folgen

- Gerät (0.5.7-alpha): RAM .data+.bss 74 768 von 98 304 Byte (+4,3 KB), Pool 340 936 von 344 064 Byte. Im Emulator sind
  die Hardware-Prüfungen in Ordnung, auch mit einer Aufnahme. ISR-Anteil auf Kern 0: 17,8 % mit Schleifen-Aufnahme,
  14,7 % im Standardlauf von `check.sh`.
- Alte Takes (N6/N16) bleiben Patterns und spielen weiter. Neue Live-Aufnahmen landen in der Schleife.
- Ein Pattern und eine Schleife können im selben Bereich gleichzeitig spielen.

## Verlauf

- 2026-11-29: angelegt und umgesetzt (Bau-Chat-Vertretung), FEATURES N31, für 0.5.7-alpha.
