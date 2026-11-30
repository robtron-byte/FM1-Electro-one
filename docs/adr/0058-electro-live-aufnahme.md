# 0058: FM1-Electro: Live-Aufnahme nach RK-008 als Schleife je Synth-Bereich

- **Status:** vorgeschlagen (bis zur Bestätigung des Nutzers; Wunsch des Nutzers: Live-Aufnahme nach RK-008, ersetzt N6)
- **Stand:** 2026-11-30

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

## Nachweis: Update 0.5.6 → 0.5.7 (30.11.2026)

Im Emulator mit `FM1_FLASH_STATE` (der Datenbereich ab 0x97000 bleibt von Lauf zu Lauf, wie in ADR 0056). Auf 0.5.6
(`firmware/FM1_ELECTRO-0.5.6-alpha.fwsc` aus 1f19fee) wurde ab leerem Flash gespeichert:
- Steps in BEAT, RHYTHM, STRINGS und BASS.
- Tempo 126.
- Transpose BASS −22.
- Eigene Sounds: U01 JUPI BASS (Editor, SAVE, SAVE) und U02 SEQ EBM (GLO + SAVE, SAVE).
- RHYTHM spielt U02. SEQ EBM ist ein JUPI-6-Preset mit eigener Verzerrung (Modus DIST, Drive 30).
- HOME + EDIT: DRV 60, TONE 70, alle vier Sends 127.

Der Distortion-Typ gilt für den ganzen Stand, nicht je Sound. Deshalb gibt es fünf Stände, je einen mit OFF, OD, DIST,
RAT und TUBE (0.5.6: PRESETS auf der Seite HOME + EDIT, dann SAVE). Auf jeden wurde 0.5.7
(`FM1_ELECTRO-0.5.7-alpha.fwsc`) gestartet, mit diesem Ablauf:
- HOME, HOME + EDIT, RHYTHM.
- PLAY, Stop.
- SAVE.
- GLO + PRESETS zweimal (eigene Sounds).

Geprüft wurde auf zwei Ebenen. Auf Datenebene: Die Nutzdaten des neuen Satzes 31 sind gleich denen des alten Satzes
29, und die Sound-Bank (0x97000–0x98FFF) ist unverändert. Am Display: Übersicht, DIST-Seite, Sound-Namen, `SAVED`.

| DIST-Modus 0.5.6 | Satz | Typ nach 0.5.7 (Daten / Anzeige) | Nutzdaten gleich | Grooves, Tempo 126, Transpose −22 | U01, U02 in der Bank | JUPI-6 mit eigener Verzerrung (U02) |
| --- | --- | --- | --- | --- | --- | --- |
| OFF | 29 → 31 | OFF / `PRESETS OFF`, Sends grau `OFF` (Werte 127 bleiben) | ✓ (6332 Byte) | ✓ | ✓ | lädt, spielt |
| OD | 29 → 31 | OD / `PRESETS OD` | ✓ | ✓ | ✓ | lädt, spielt |
| DIST | 29 → 31 | DIST / `PRESETS DIST` | ✓ | ✓ | ✓ | lädt, spielt hörbar (RMS ≈ 3160 mit gehaltener Taste) |
| RAT | 29 → 31 | RAT / `PRESETS RAT` | ✓ | ✓ | ✓ | lädt, spielt |
| TUBE | 29 → 31 | TUBE / `PRESETS TUBE` | ✓ | ✓ | ✓ | lädt, spielt |

Jeder Modus bleibt derselbe; nur die Reihenfolge am Regler ist neu (ADR 0057). Die fünf DIST-Werte von SEQ EBM stehen
unverändert im Sound und in der Bank. 0.5.7 rechnet sie nicht mehr (`EL_JP6_DIST` = 0), der Sound spielt ohne sie.
Es fehlte nichts, deshalb gibt es kein 0.5.8.

Ein Vorlauf, aus dem ein Probestand gespeichert wurde, zeigte 277 abweichende Bytes. Alle liegen im Kit-Speicher
(`kit_mem`). Dessen Belegt-Maske `kit_mem_used` ist vorher und nachher 0; beim Laden werden diese Bytes nie gelesen. In
den fünf Ständen oben war die Abweichung 0 Byte.

Werkzeuge im Scratchpad der Sitzung, nicht im Repo:
- Ein Leser für die Sätze im Flash-Abbild (Feldlagen über `offsetof` aus `fm1/el_store.c`; das Layout von `payload_t`
  ist in 0.5.6 und 0.5.7 gleich).
- Tastenfolgen, für Einzelschritte mit `PRESETS:+1` je 70 ms (größere Sprünge beschleunigt der Drehgeber).

## Verlauf

- 2026-11-29: angelegt und umgesetzt (Bau-Chat-Vertretung), FEATURES N31, für 0.5.7-alpha.
- 2026-11-30: Update 0.5.6 → 0.5.7 im Emulator nachgewiesen (Tabelle oben): alles da, jeder DIST-Modus bleibt.
- 2026-11-30: Status auf „vorgeschlagen“ zurückgesetzt (Wunsch des Nutzers: neue Entscheidungen bleiben vorgeschlagen, bis er sie am Ende bestätigt).
