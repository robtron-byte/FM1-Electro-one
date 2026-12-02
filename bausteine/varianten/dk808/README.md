# 808 solo

Ein Drum-Computer wie der Bereich BEAT von FM1-Electro. Klang: Baustein [`../../dk808`](../../dk808/) (DrumKern,
15 Instrumente, float) auf zwei Kernen. Entscheidung: [ADR 0050](../../../docs/adr/0050-dk808-float-adapter.md),
Feature B20. Paket `firmware/DK808-<Version>.fwsc`, Kennung FM-1_91 (geteilt mit 808 + 101), `STORE_MAGIC` „DK01“.
Bedienung: [ANLEITUNG.md](ANLEITUNG.md).

## Stand (02.12.2026, 0.2.6-alpha)

| | |
|---|---|
| Bedienung | wie BEAT (`ui/el_ui.c`): Pattern im Mittelpunkt, Steps, Instrumente, Plätze A–D, Fills, Generator, Punch-ins; Abweichungen in der ANLEITUNG |
| Klang | dk808 float, 15 Instrumente (ohne Mid Tom, Mid Conga), Kits TR-808/ELECTRO/MIAMI/KRAFT und INIT KIT (neutral), `DK_GAIN` 1,6 |
| Kerne | Kern 0: alle Instrumente außer OH/CY, Sequencer, Punch-ins; Kern 1: OH, CY, Delay, Hall, Distortion |
| Last (Emulator, alle Effekte an) | volles Pattern: Kern 0 51,9 %, Kern 1 52,6 %; alle 15 zugleich 63,7 % / 52,9 % (gemeinsame Metallbank, bitgleich) |
| Speicher | RAM 84,8 KB von 96 (Reserve 11,2 KB), Pool 326,6 KB von 336 |
| 0.2.6 | Gerätetest-Punkte (02.12.): eigene Figur Taiko-Trommler statt Boxer (Ecke in HOME, Start groß), 16 Bilder über zwei Viertel = ein Schlag je Viertel, gestoppt Bild 0; NEW wiederholt den neuen Takt über ein Pattern mit 2 Takten; PLAY kurz und grün war schon so; Batterieanzeige in der Kopfzeile |
| 0.2.5 | Pixel-Figur (ADR 0062, U17): Startbild „DRUM-808“, Boxer in HOME rechts neben den Plätzen (das Raster mit 15 Instrumenten füllt den übrigen Bildschirm); EDIT + OCT+ an/aus, gespeichert im Kopf von Blob 1; Last unverändert |
| 0.2.4 | neu gepackt aus dem Gerüst von FM1-Electro 0.5.7; **Fehler behoben:** gespeicherte Stände wurden beim Start nie geladen (Blob mit Länge 4000 statt der gespeicherten gelesen). Stände aus 0.2.0–0.2.3 laden jetzt (Emulator mit `FM1_FLASH_STATE`: 0.2.3 speichert, 0.2.4 lädt Tempo, Kit, Steps) |
| Am Gerät | nicht geprüft |

## Aufbau

- `app/dk_app.c`: Anbindung an das Gerüst. Haken:
  - `GM_PRE_C1`: der Sequencer vor dem Start von Kern 1
  - `kern_render`: Zustand A auf Kern 0
  - `GM_FX_PRE`/`GM_FX_EXTRA`: Zustand B und Distortion auf Kern 1
  - `GM_POST_MIX`: die Punch-ins
- `app/dk_beat.c`/`.h`: die Drum-Machine (aus FM1-Electro `engine/drums.c`, `drum_factory.c`), Klangdatei im SRAM;
  Host-Test `test/beat.c` (`make -C bausteine test`).
- `app/dk_ui.c`: die Bedienung (aus FM1-Electro `ui/el_ui.c`, Bereich BEAT), statt `gm_ui.c` (`GM_UI_FILE`).
- `app/dk_punch.c`: die Punch-in-Effekte (aus FM1-Electro `engine/electro.c`).

## Bauen

```sh
JIELI_TOOLCHAIN=~/.jieli/toolchain AC79_SDK=~/fw-AC79_AIoT_SDK python3 bausteine/varianten/dk808/tools/build.py
tools/fm1-emu/check.sh ~/fm1-emu $PWD/bausteine/varianten/dk808/build/dk808.fwsc $PWD/bausteine/varianten/dk808/build/dinghy.elf
web/installer/bildschirme/make_bildschirme.sh ~/fm1-emu firmware/DK808-<Version>.fwsc
```

`DK_LAST=1` in der Umgebung baut die Messfassung: je 1 s nichts, jedes Instrument einzeln, alle zugleich, ein volles
Pattern; Delay, Hall, Distortion-Send und Punch-ins (ohne REPEAT und THROW) an. Die Takte je Block stehen in
`dk_last_peak[]`/`dk_last_sum[]` (Kern 0: Sequencer, Zustand A, Punch-ins) und `dk_last_peak1[]`/`dk_last_sum1[]`
(Kern 1), 34829 Takte = ein Block.

## Offen

- Am Gerät: Last, Pegel (`DK_GAIN`), Bedienung.
- OPTIONS (MIDI-Kanal, Clock-Quelle), Tonhöhe je Step (bräuchte einen Eingang im DrumKern).
