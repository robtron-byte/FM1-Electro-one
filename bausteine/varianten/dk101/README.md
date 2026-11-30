# 808 + 101

Drums und Bass in einer Firmware, bedient wie FM1-Electro: BEAT (Taste FX) ist der Drum-Computer von 808 solo mit
zehn Instrumenten, BASS (Taste LFO) der SH-101 mit Step-Aufnahme und Arpeggiator. Entscheidung:
[ADR 0049](../../../docs/adr/0049-kombis-808.md), Feature P15. Paket `firmware/DK101-<Version>.fwsc`, Kennung FM-1_91
(geteilt mit 808 solo), `STORE_MAGIC` „D101“. Bedienung: [ANLEITUNG.md](ANLEITUNG.md).

## Stand (30.11.2026, 0.1.2-alpha)

| | |
|---|---|
| Code | `app/dk101_app.c` = `../dk808/app/dk_app.c` mit `DK_WITH_SH`; BASS in `dk_bass.c`, SH-Tabellen in `dk_sh.c` |
| Klang | dk808 float, 10 Instrumente (`DB_COMBO`: BD SD RS CP CB CY OH CH LT HT); SH-101 mit Ladder 2× (`SH101_LADDER_2X`) |
| Kerne | Kern 0: SH-101, BD, SD, RS, CP, Sequencer; Kern 1: übrige Drums, Delay, Hall, Distortion; ohne Punch-ins |
| Last (Emulator, schwerster Fall) | alle 10 Instrumente zugleich: Kern 0 69 %, Kern 1 68 %; volles Pattern 66 % / 65 % (ADR 0049) |
| Speicher | RAM 48,5 KB von 96, Pool 333,0 KB von 336 (Drum-Machine im RAM: `DB_RAM`) |
| 0.1.2 | neu gepackt aus dem Gerüst von FM1-Electro 0.5.7; gespeicherte Stände laden jetzt (Fehler wie DRUM-808 0.2.4); 0.1.1 speichert, 0.1.2 lädt Tempo, Kit, Steps, Bass-Sound (Emulator) |
| Am Gerät | nicht geprüft |

## Bauen

```
JIELI_TOOLCHAIN=~/.jieli/toolchain AC79_SDK=~/fw-AC79_AIoT_SDK python3 tools/build.py
```

`DK_LAST=1` baut die Messfassung (Last je Kern über die Phasen LEER, Instrumente, ALLE, PATTERN).
