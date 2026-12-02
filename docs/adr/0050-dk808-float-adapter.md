# 0050: dk808 im Gerät: float-Fassung, Gerüst-Adapter, Last, 808 solo

- **Status:** angenommen (vom Nutzer bestätigt am 30.11.2026)
- **Stand:** 2026-11-28

## Kontext

Der Baustein `bausteine/dk808` (DrumKern, 17 Instrumente, ADR 0040, B19) rechnet in `double`, Sample für Sample wie
der Swift-Kern. Das FM-1 rechnet `double` nur in Software. Die 808 soll als Part im Gerüst der Solo- und
Kombi-Firmwares laufen: 808 solo, 808 + 101 und 808 + 101 + JX (ADR 0044, 0052). Die Distortion kommt als Send dazu,
TUBE zuerst. Der Ersatz der 808 in FM1-Electro (`engine/`, ADR 0041) bleibt beim Bau-Chat.

## Entscheidung

1. **Schalter `DK808_FLOAT`** (Standard 0 = `double` wie bisher). Mit 1 rechnet der Zustand in `float` (`dk_real`),
   die Mathematik über `sinf`/`expf` usw. Die Metallbank (sechs Pulsoszillatoren für Hats und Becken) zählt ihre Phasen
   dann in 32-Bit-Ganzzahlen. `vca()` nimmt nahe 0 eine Reihe statt `expm1`. Init und `set_knob` behalten `double`
   als Schnittstelle.
   Gemessen mit `make -C bausteine/dk808 float`: zwei Programme rendern alle 17 Instrumente bei Velocity 64 und 127, je
   2 s; `test/float_cmp.py` vergleicht sie. Die float-Seite ist wie im Gerät gebaut (einfach genaue Konstanten).
   Fehlerenergie unter dem Signal: schlechtestes Instrument das Becken mit −62 dB, Hi-Hats −73/−95 dB, BD −78 dB, die
   übrigen −96 bis −128 dB. Grenze im Test: −60 dB.
2. **Pegel je Instrument im Kern** (`dk808_set_level`, Standard 1). Bei 1 bleibt der Klang bitgleich, der
   Referenztest ist unverändert.
3. **Gerüst-Adapter `bausteine/dk808/dk808_bs.c/.h`:** Ein Drum-Part ist ein `dk808_bs_t`. Sein Sound ist ein Kit aus
   72 Rohwerten:
   - 17 Pegel 0..100
   - 51 Regler 0..100
   - 3 Choke-Schalter
   - DIST SEND 0..100

   Noten wählen das Instrument über die Drum-Map des DrumKern. Note aus entfällt. `dk808_bs_render` addiert mono auf
   l/r und schreibt den Send in einen eigenen Puffer. Getestet in `test/bs.c` (double und float): das INIT-Kit klingt
   Sample für Sample wie `dk808_init`; Pegel, Send, Namen und all_off werden geprüft.
4. **Messvariante `bausteine/varianten/dk808`** (808 solo, 0.0.1, nur Emulator, kein Paket):
   - Gerüst mit einem Part, Kennung vorerst FM-1_91 (geteilt mit 808 + 101).
   - Distortion als Send wie beim SH-101 (`gemeinsam/fx/gm_dist.c`, Kurven im Flash): Kern 0 schreibt den Send,
     Kern 1 rechnet TUBE/OD/DIST/RAT neben Delay und Hall.
   - Mit `DK_LAST=1` spielt sie ein eingebautes Messmuster.
5. **Last im Emulator** (Kern 0, Anteil eines Blocks von 1,45 ms, je Phase 1 s, alle 1/16 neu angeschlagen):

   | Phase | Spitze | Mittel |
   |---|---|---|
   | nichts (Rauschen und Metallbank laufen immer) | 11,9 % | 11,6 % |
   | BD, LG, SD, RS, CP | 15–16,5 % | 14–15,6 % |
   | Congas, Toms, Claves, Maracas | 12,8–13,7 % | 12,5–13,3 % |
   | CH / OH | 20,3 / 20,4 % | 19,8 % |
   | CY | 32,5 % | 31,1 % |
   | CB | 17,2 % | 16,6 % |
   | alle 17 zugleich | 85,3 % | 80,2 % |
   | volles Pattern (BD, SD, CP, CH/OH, CY, Toms, Congas, Perkussion über 16 Schritte) | 69,9 % | 44,9 % |

   Das Becken kostet allein etwa 20 % (zwei Bandpässe, zweifach überabgetastet). Jede Hi-Hat kostet etwa 8 %.
   Kern 1 (Delay, Hall und Distortion-Send TUBE mit Send 40) braucht 7,5 %. Der ganze Block kostet höchstens 87 % (bei
   allen 17 zugleich), und es gab keinen verspäteten Block.

6. **Firmware 808 solo 0.2.0** (`bausteine/varianten/dk808`, Paket `firmware/DK808-<Version>.fwsc`, B20): ein
   Drum-Computer wie der Bereich BEAT von FM1-Electro. Der Nutzer fand 0.1.0 am Gerät „völlig falsch“, weil sie wie ein
   Synth bedient wurde.
   - **Eigene Bedienung** `app/dk_ui.c` statt `gm_ui.c` (Gerüst-Schalter `GM_UI_FILE`). Ablauf und Tasten sind aus
     `ui/el_ui.c` übernommen (keys_beat, Step halten, Generator, Fills, Plätze, Ketten, Mute-Modus, Vorschau, LEDs,
     Raster). Vom Gerüst bleiben Audio, Takt, MIDI, Kern 1, Effekte und Plattform.
   - **Drum-Machine** `app/dk_beat.c`: kopiert aus `engine/drums.c` und `engine/drum_factory.c` (dort unverändert).
     Sie hat Plätze A–D mit Wechsel am Pattern-Ende, bis 32 Steps, Akzent, Rolls, Swing, Fills, Bedingungen,
     Wahrscheinlichkeit, Velocity je Step, Ketten, Generator mit den 16 Stilen und vier Kits. Sie läuft im Audio-Takt vor
     dem Start von Kern 1 (Haken `GM_PRE_C1`) und schlägt so beide Zustände im selben Block an, ohne dass Kern 0 in den
     Zustand greift, den Kern 1 gerade rechnet. Host-Test: `test/beat.c`.
   - **Punch-in-Effekte** (Wunsch des Nutzers) `app/dk_punch.c`, 1:1 aus `engine/electro.c`: STUTTER, REVERB THROW,
     TAPE STOP, REPEAT, DELAY, BITCRUSH und PHASER, mit derselben Bedienung (HOME + schwarze 5–11 halten, weiße Tasten
     setzen den Wert). Sie rechnen auf Kern 0 auf der fertigen Summe (Haken `GM_POST_MIX`). TAPE und DELAY haben eigene
     Puffer im RAM (28 KB), statt den Hall-Speicher zu leihen. THROW öffnet den Hall des Gerüsts.
   - **Instrumente:** 15. Mid Tom und Mid Conga sind gestrichen (Freigabe des Nutzers; der Kern wird ohne sie gebaut).
     Laser Gun und Claves liegen auf den Plätzen von ZAP und PULSE, die übrigen fünf erreicht GLO + SELECT.
   - **Eine Metallbank für beide Zustände** (0.2.1, bitgleich, `dk808_metal_fill`/`dk808_metal_use`): Zustand A
     rechnet die sechs Oszillatoren einmal je Block vor dem Start von Kern 1, A und B lesen sie. Der Test vergleicht
     Byte für Byte mit der eigenen Metallbank. Spart auf Kern 1 etwa 4 Punkte.
   - **Kerne:** Kern 0 rechnet alles außer OH und CY (CH kam vom Kern 1 herüber, damit die Last gleicher ist), dazu
     Sequencer und Punch-ins. Kern 1 rechnet OH und CY, Delay, Hall und Distortion. Den Choke CH → OH über die beiden
     Zustände gleicht der Sequencer aus.
   - **Last** (Emulator, Messbau `DK_LAST=1`: Delay und Hall an, Distortion-Send an, alle Punch-ins außer REPEAT und
     THROW dauernd an):
     - volles Pattern: Kern 0 Spitze 51,3 %, Kern 1 56,6 % (0.2.1 mit gemeinsamer Metallbank: 51,9 % / 52,6 %)
     - alle 15 zugleich: 64,0 % / 56,9 %
     - Ziel ≤ 60 % je Kern im vollen Pattern erreicht
     - Ein dauernd gehaltenes THROW blendet die Summe aus. Delay und Hall ruhen dann; es misst also zu wenig. Darum
       ist THROW im Messbau aus.
     - Kurz nach dem Start bis 36 % auf Kern 0: Die Puffer von TAPE und DELAY werden einmal geleert.
     - RAM 86,5 KB von 96 (Reserve 11,8 KB; die Punch-in-Puffer nehmen 28 KB), Pool 333,7 KB
   - **Abweichungen von BEAT** (begründet in der ANLEITUNG):
     - FX blättert durch Instrument, SENDS, DIST, DELAY, REVERB, denn es gibt nur einen Bereich.
     - HOME zeigt die Plätze.
     - keine Tonhöhe je Step (der DrumKern hat keinen Eingang dafür)
     - kein OPTIONS-Menü
     - Kits als Abwandlungen des DrumKern, dazu ein INIT KIT als neutraler Startpunkt (0.2.2)
   - **Gespeichert** in Blob 1 (Einstellungen, Pattern, Kits, Fills) und Blob 2 (Step-Werte), mit eigener Kennung
     „DKB1“. 0.1.0-Stände gelten nicht.
   - **Pegel:** `DK_GAIN` 1,6 (BD etwa −13 dBFS bei Velocity 100). Der Nutzer entscheidet nach Gehör.
   - **Kennung:** FM-1_91, geteilt mit 808 + 101 (keine 9x mehr frei). Getrennt durch `STORE_MAGIC` „DK01“. Der
     Web-Installer erkennt das Paket am Namen in der Info-Antwort (cmd 0x12, `APP_PKG`). Geprüft:
     - `fm1pkg_make.py` schreibt nur den Namen.
     - Der Lader und der Web-Installer vergleichen nur das Modell FM-1.
     - Die Liste des Installers geht nach dem Dateinamen.
     - Eine fremde `STORE_MAGIC` lädt nicht (`area_load`), die Firmware beginnt mit Werkseinstellungen.

## Alternativen

- **double im Gerät:** in Software viel zu langsam.
- **Eigener float-Port ohne Schalter:** dann gäbe es keinen Vergleich mit dem geprüften double-Kern mehr.
- **Pegel nur im Adapter:** Der Kern gibt eine Summe aus, ein Pegel je Instrument geht nur im Kern.
- **Messen in einem Prozess:** Erst rendert `test/float.c` double und float in einem Programm (Kopie mit umbenannten
  Symbolen). Dabei wich das Becken um −40 dB ab, auch zwischen zwei gleichen double-Kopien. Das war also eine Störung
  der Messung. Darum rendern jetzt zwei getrennte Programme.

## Folgen

- Die bitgleiche Beschleunigung von `vca()` (kein `expm1f`, wo das float-Ergebnis feststeht) gilt für alle Firmwares
  mit dk808.
- Für die Kombis (808 + 101, 808 + 101 + JX) gilt dieselbe Reihenfolge: erst Instrumente bzw. Stimmen auf die Kerne
  verteilen, dann bitgleich beschleunigen, zuletzt am Klang sparen. Die ganze 808 auf Kern 1 kam mit Delay und Hall auf
  93 %, das geht nicht; sie wird geteilt werden müssen.
- Die Bedienung von 808 solo ist die Vorlage für den 808-Part der Kombis.

## Verlauf

- 2026-11-28: angelegt (float-Schalter, Adapter, Messvariante, Last im Emulator)
- 2026-11-28: Firmware 808 solo 0.1.0 (zwei Kerne, Seite STEPS auf dem Gerüst, Kennung FM-1_91 geteilt). Ihre Lastzahl
  für Kern 1 (50 %) war ohne Delay und Hall gemessen, die ab Werk zu sind; mit ihnen waren es 68,5 %.
- 2026-11-28: 808 solo 0.2.0: Bedienung wie BEAT (eigene App), Drum-Machine aus FM1-Electro, Punch-ins, 15 Instrumente,
  CH auf Kern 0, `vca` bitgleich schneller
- 2026-11-29: 808 solo 0.2.1: eine Metallbank für beide Zustände (bitgleich)
- 2026-11-29: 808 solo 0.2.2: INIT KIT (alle gleich laut, Regler in der Mitte; Wunsch des Nutzers), leeres Pattern
  (ARP + weiße 16 zweimal; in HOME leerer Start wie S11 in FM1-Electro); Speicherformat unverändert
- 2026-11-30: 808 solo 0.2.4: neu gepackt (Gerüst von FM1-Electro 0.5.7); gespeicherte Stände wurden nie geladen
  (Blob-Länge 4000 statt der gespeicherten), behoben; alte Stände derselben Form laden
- 2026-12-02: 808 solo 0.2.6: NEW behält die Länge und wiederholt den neuen Takt; Figur Taiko-Trommler (ADR 0062)
