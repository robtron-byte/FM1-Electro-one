# 0061: ALPHA ULTRA (MKS Ultra solo) mit 3 Stimmen: VCF 2×, DCO 1×, Kategorie USER

- **Status:** angenommen (Entscheidung des Nutzers 30.11.2026: 3 Stimmen, Filter darf gröber werden)
- **Stand:** 2026-12-01 (`firmware/MKSULTRA-0.2.0-alpha.fwsc`, `check.sh` ok; am Gerät ungeprüft)

## Kontext

ADR 0045 lieferte 1 Stimme mit vollem Filter (0.1.5). 4 oder 6 Stimmen passten nicht unter 70 % je Kern. Der Nutzer
entschied (30.11.):
- 3 Stimmen; das Filter darf etwas gröber werden (VCF-Überabtastung 2× statt 4×).
- Weitere Einsparungen nur wenn nötig, in dieser Reihenfolge: erst gleich klingende billigere Wege, dann DCO 1×, den
  Original-Chorus erst zuletzt. Jede Einsparung als Schalter (ADR 0006).
- Ziel: dichtester Fall (3 Stimmen, eigenes Akkord-Preset, Delay und Hall an) unter 70 % je Kern.
- Die Kategorie „RON“ heißt sichtbar „USER“.
- „041 Lead 6 short“ bleibt, wie es ist (sein Arp-Hold blockiert das automatische Sichern; Hinweis in der Anleitung).

## Messung (fm1-emu, Messbau `-DMKU_LAST=<Preset>`, nie im Paket)

Ablauf: `GM_LAST` (Folge des Gerüsts läuft), dazu das Preset mit Delay- und Hall-Mix mindestens 40 %, drei Tasten
gehalten. Gemessen ab dem Laden des Presets (`mku_meas`: Kern 1 Stimmen, Kern 0 Master) und die Gesamtlast von Kern 0 aus dem
Gerüst (wartet auf Kern 1).

Stringer (6-stimmiges Preset mit Chorus und Hall, der dichteste Fall), Kern 1:

| Stufe | Kern 1 | Kern 0 gesamt |
| --- | --- | --- |
| 3 Stimmen, VCF 2× | 85,9 % | 87,5 % (wartet auf Kern 1; eigene Arbeit ~65 %) |
| + `MKSULTRA_FASTDIV` (weniger Divisionen) | 85,8 % | |
| + Arp-Takt in Festkomma, LFO-Phase ohne 64-Bit-Division (unter `MKSULTRA_FM1`, bitgleich in allen Tests) | 84,5 % | |
| + `MKSULTRA_SATTAB` (Sättigung aus Tabelle) | 80,1 % | |
| + `MKSULTRA_DCO1X` (DCO 1×) | **66,5 %** (Spitze 71,4 %) | **68,1 %** |

Alle sechs USER-Presets mit dem Endstand (Kern 1 / Kern 0 gesamt): Stringer 66,5 / 68,1, Micro Ticks (Unisono) 46,6 / 58,2,
Bass Hit 01 42,3 / 59,8, R2 Random 20,5 / 59,5, 041 Lead 6 short 26,2 / 65,8, Short Hit 26,7 / 59,4. Verspätete Blöcke nur
beim Start und beim Laden eines Presets (der Baustein löscht Delay und Hall im Audio-Takt, schon in 0.1.x so).

Die gleich klingenden Wege reichten nicht (80 %), deshalb DCO 1×. Der Original-Chorus bleibt.

## Entscheidung

- **3 Stimmen** (`MKSULTRA_VOICES=3`), Stimmen auf Kern 1, Master auf Kern 0 im Fließband wie in ADR 0045.
- **Schalter im Baustein** (`bausteine/mksultra/mksultra.h`, Standard aus, im Paket an; `tools/build.py`):
  - `MKSULTRA_VCF2X` (schon aus ADR 0045): Filter bei 2×.
  - `MKSULTRA_DCO1X`: DCO bei 1×, BLEP bei 1×, die Summe der Oszillatoren mit dem Halbband-Hochtaster der Stimme (bei
    VCF 2× sonst frei) auf 2×. Nur zusammen mit VCF 2×. Hörbar: Höhen über etwa 15 kHz leiser; im Host-Test Micro Ticks
    RMS −0,8 dB, die übrigen USER-Presets ±0,2 %.
  - `MKSULTRA_FASTDIV` (gleich klingend): Sättigung mit 2 statt 3 Divisionen, `/post` als Kehrwert; −79 … −130 dB.
  - `MKSULTRA_SATTAB` (gleich klingend): Sättigung aus einer Tabelle (2 × 2049 Werte im Zustand, Schritt 1/256, linear),
    außerhalb |s| < 8 die Formel; −74 … −94 dB, bei stark resonanten Klängen −52 dB (`MKSULTRA_FM1` allein: −8 dB).
  - Unter `MKSULTRA_FM1` (bitgleich in allen Golden- und USER-Tests): Arp-Takt in Festkomma 2^-40 statt double; LFO-Phase
    mit zwei `if` statt der Schleife, aus der der Compiler eine 64-Bit-Division in Software machte.
- A/B: `MKU_DCO1X=0 MKU_AB=1 python3 tools/build.py` baut DCO 2× zum Anhören (`build/`, Kern 1 dann ~80 %).
- **USER:** Die erste Gruppe heißt im Display USER (`gm_cat_name`), die Namensendung „ron“ der Vorlage wird ausgeblendet.
  Ordner und Quellen behalten ihren Namen. Eigene Sounds, die unter dieser Gruppe gespeichert waren, stehen nun unter USER.
- **Speicher:** Soundformat, Journal und Bereich unverändert; `MKU_STATE_BYTES` 212 000 (Tabelle). RAM 82 080 von
  98 304 Byte, Pool 331 312 von 344 064 Byte.
- Host-Tests: `test_fastdiv` und `test_alpha3` (Rechenwege des Pakets) in `make -C bausteine mksultra`. Sie melden die
  Abweichung. Die Pegelprüfung von `test_alpha3` schlägt bei Micro Ticks (−8,8 % RMS) und bei der Spitze von Stringer an.
  Das ist die Klangänderung durch DCO 1× und wird nur gemeldet.

## Nachweis: Update 0.1.5 → 0.2.0 (01.12.2026)

Emulator mit `FM1_FLASH_STATE`, Vorgehen wie ADR 0056. Auf 0.1.5 (`firmware/MKSULTRA-0.1.5-alpha.fwsc`) ab leerem
Flash:
- MICRO TICKS gewählt, CUTOFF geändert, SAVE lang, SAVE: eigener Sound „MICRO TICK“ auf Platz 01.
- Step-Sequencer mit 3 Steps aufgenommen, SEQ aus.
- Schleife mit 1 Takt aufgenommen (`LOOP KEPT`), LOOP aus.
- Takt angehalten, OCT+ (letzter Stand OCT+1), gewartet, bis gesichert ist.

Der Startsound „041 Lead 6 short“ wurde dafür bewusst nicht benutzt (sein Arp-Hold verhindert das Sichern, siehe oben).
Dann 0.2.0 auf denselben Speicher. Zum Vergleich lief 0.1.5 noch einmal mit denselben Tasten.

| | 0.1.5 erneut | 0.2.0 |
| --- | --- | --- |
| Datenbereich ab 0x97000 nach dem Start | byte-gleich | byte-gleich (nur der Programmbereich 0x4000–0x6FFFF ist neu) |
| letzter Stand: Sound MICRO TICK mit Änderung (CUTOFF 52, `EDITED`), Seite LOOP, OCT+1 | ✓ | ✓ |
| eigener Sound in der Liste (Platz 07 der Gruppe) | ✓ unter RON | ✓ unter USER |
| Pattern: `STEPS 3`, SEQ OFF | ✓ | ✓ |
| Schleife: BARS 1, spielt nach LOOP ON | ✓ | ✓ |

Es fehlte nichts.

## Alternativen

- Stimmen auf beide Kerne verteilen: Kern 0 trägt die Master-Kette (~64 %); schon eine Stimme dazu wären ~88 %.
- Original-Chorus weglassen: entlastet nur Kern 0, Kern 1 war der Engpass.
- VCF 1×: nicht freigegeben (der Nutzer erlaubte 2×).

## Folgen

- Unisono-Presets mit drei gehaltenen Tasten liegen bei ~47 % (Micro Ticks).
- Am Gerät liegt die Last nach FM1-Electro etwa 10 % höher als im Emulator; Stringer mit drei Tasten ist dann knapp.
- Presets mit 4 oder 6 Stimmen spielen die drei zuletzt angeschlagenen Töne.

## Verlauf

- 2026-11-30: angelegt (Bau-Chat-Vertretung), Messungen, Schalter.
- 2026-12-01: Last vom Koordinator abgenommen (68,1 / 66,5 %); 0.2.0-alpha mit Update-Nachweis.
