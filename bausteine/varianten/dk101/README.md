# 808 + 101

Drums und Bass in einer Firmware, bedient wie FM1-Electro: BEAT (Taste FX) ist der Drum-Computer von 808 solo mit
zehn Instrumenten, BASS (Taste LFO) der SH-101 mit Step-Aufnahme und Arpeggiator. Entscheidung:
[ADR 0049](../../../docs/adr/0049-kombis-808.md), Feature P15. Paket `firmware/DK101-<Version>.fwsc`, Kennung FM-1_91
(geteilt mit 808 solo), `STORE_MAGIC` „D101“. Bedienung: [ANLEITUNG.md](ANLEITUNG.md).

## Stand (02.12.2026, 0.1.5-alpha)

| | |
|---|---|
| Code | `app/dk101_app.c` = `../dk808/app/dk_app.c` mit `DK_WITH_SH`; BASS in `dk_bass.c`, SH-Tabellen in `dk_sh.c` |
| Klang | dk808 float, 10 Instrumente (`DB_COMBO`: BD SD RS CP CB CY OH CH LT HT); SH-101 mit Ladder 2× (`SH101_LADDER_2X`) |
| Kerne | Kern 0: SH-101, BD, SD, CP, Sequencer, Punch-ins; Kern 1: RS, übrige Drums, Delay, Hall, Distortion |
| Punch-ins (0.1.3) | STUTTER, REPEAT, DELAY, BITCRUSH, PHASER (`DK_PUNCH_SET`); ein Klang-Punch-in zur Zeit, REPEAT dazu (`DK_PUNCH_ONE`) |
| Last (Emulator, schwerster Fall) | alle 10 Instrumente zugleich mit PHASER: Kern 0 70,1 %, Kern 1 70,9 %; volles Pattern höchstens 69,5 % / 66,6 % (ADR 0049) |
| Speicher | RAM 64,5 KB von 96, Pool 333,1 KB von 336 (Drum-Machine und Punch-in-Puffer im RAM) |
| 0.1.5 | Gerätetest-Punkte (02.12.): eigene Figur Radfahrer statt Boxer (unter dem Raster, BASS, HOME; Start groß), ein Schlag je Viertel, gestoppt Bild 0; LFO SYNC des SH-101: Seite MOD 2 (SYNC, INVERT, KEY TRIG, SNAP), RATE als Notenwert, Tempo und Phase aus der Songposition (wie ADR 0064); NEW über die ganze Länge; Bereiche BEAT orange / BASS türkis (schon so); Batterieanzeige in der Kopfzeile |
| 0.1.4 | Pixel-Figur (ADR 0062, U17): Startbild „DRUM-808 + MONO-101“, Boxer unter dem Raster, in BASS oben rechts und in HOME; EDIT + OCT+ (BEAT/HOME) an/aus, gespeichert; Last unverändert |
| 0.1.3 | Punch-ins (Entscheidung des Nutzers 30.11.), Update von 0.1.2 im Emulator: Tempo, Kit, Steps, Bass-Sound bleiben |
| 0.1.2 | neu gepackt aus dem Gerüst von FM1-Electro 0.5.7; gespeicherte Stände laden jetzt (Fehler wie DRUM-808 0.2.4); 0.1.1 speichert, 0.1.2 lädt Tempo, Kit, Steps, Bass-Sound (Emulator) |
| Am Gerät | nicht geprüft |

## Bauen

```
JIELI_TOOLCHAIN=~/.jieli/toolchain AC79_SDK=~/fw-AC79_AIoT_SDK python3 tools/build.py
```

`DK_LAST=1` baut die Messfassung (Last je Kern über die Phasen LEER, Instrumente, ALLE, PATTERN).
