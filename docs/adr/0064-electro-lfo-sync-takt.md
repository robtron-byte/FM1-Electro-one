# 0064: FM1-Electro: LFO SYNC auf dem Takt, Boxer ein Schlag je Viertel

- **Status:** vorgeschlagen (Gerätetest des Nutzers an POLY-8P + MONO-101, 02.12.2026: „gleich in allen Firmwares“; bis
  zur Bestätigung des Nutzers)
- **Stand:** 2026-12-02 (`firmware/FM1_ELECTRO-0.5.9-alpha.fwsc`, `check.sh` ok; am Gerät ungeprüft)

## Kontext

Nach dem Gerätetest sollen dieselben Punkte in allen Firmwares gelten. Für FM1-Electro geprüft:

| Punkt | Befund in 0.5.8 | 0.5.9 |
| --- | --- | --- |
| Boxer schlägt im Takt (RHYTHM, STRINGS, BASS), gestoppt in Deckung | Takt aus der Transportzählung, in allen drei Bereichen. Aber 8 Bilder je Viertel = **zwei** Schläge je Viertel (das Blatt hat zwei Schläge: Bild 0 links, Bild 4 rechts), und gestoppt Bild 0 = ein Schlag, keine Deckung | behoben |
| PLAY kurz startet und stoppt, Laufen grün | schon so: kurzer Druck = Start/Stop, grüne LED im Viertel, „PLAY“ grün im Kopf | unverändert |
| Eingestellte Länge bleibt bei Variation und Zufallsfolge | schon so: Variation (`dr_vary`, `st_vary`) und neuer Part/Beat (`generate`) behalten die Länge. Nur „NEW GROOVE“ (alle Bereiche neu) nimmt die Länge des Stils, wie gewohnt | unverändert |
| LFO SYNC: RATE in Notenwerten, synchron zum Tempo | RATE zeigt mit SYNC die Teilung (LFO DIV), die Geschwindigkeit folgt dem Tempo. Die **Phase lief aber frei**: Ein synchroner LFO lag beliebig neben dem Taktschlag (im Host-Test bis 0,47 Zyklen) | behoben |
| Bereiche farblich klar verschieden | schon so: BEAT Orange, RHYTHM Gelb, STRINGS Violett, BASS Cyan | unverändert |

## Entscheidung

- **LFO SYNC auf dem Takt** (`engine/electro.c`, `lfo_lock`, Schalter `EL_LFO_LOCK`, Standard 0, das Paket baut mit 1):
  - Bei laufendem Transport setzt der Block vor dem Rechnen der Synths die Phase jedes synchronen LFOs aus der
    Songposition: Schritt und Anteil des Schritts in Vierteln, geteilt durch die Teilung (dieselbe Tabelle in MKS-50,
    JUPI-6 und POLY-8P).
  - Alle Teilungen treffen sich nach 192 Sechzehnteln (12 Takte); die Position wird modulo 192 genommen, damit lange
    Sessions keine Genauigkeit verlieren.
  - Läuft die Position über das Ende eines Zyklus, bekommt die Engine die Phase knapp über 1. Sie bricht sie dann selbst
    um, und S&H bzw. Zufall holen ihren neuen Wert wie sonst.
  - Gestoppt läuft der LFO frei wie bisher. Key-Sync setzt die Phase beim Anschlag weiter auf 0; bei laufendem
    Transport gilt ab dem nächsten Block wieder die Position.
  - Die Engine-Dateien (`mks.c`, `jp6.c`, `jx8p.c`, `synth.c`) bleiben unverändert. Die Bausteine, die sie einbinden,
    sind deshalb bitgleich.
- **Boxer ein Schlag je Viertel** (`ui/el_ui.c`, `anim_frame`): Die 8 Bilder laufen über zwei Viertel, eins je
  Sechzehntel. So landet jeder Schlag auf einem Viertel, abwechselnd links und rechts. Gestoppt steht Bild 6 (beide
  Fäuste oben, die Deckung).
- **Host-Test** `host/lfo_sync_test.c` (in `make test`): Der LFO läuft vor dem Start eine krumme Zeit frei, dann Start.
  Gemessen wird der Abstand der Phase vom Zyklusbeginn an jedem Zyklus (Teilung 1 und 2 Viertel), auch nach einem
  Tempowechsel, für POLY-8P (RHYTHM, STRINGS) und JUPI-6 (BASS).
  - Mit Schalter: höchstens 0,006, das ist die Bewegung des LFOs in einem Block. Der Test schlägt über 0,01 fehl.
  - Ohne Schalter (nur gemeldet): bis 0,47.

## Nachweis

- **Bilder** (Emulator): Gestoppt zeigt der Boxer Bild 6. Beim Laufen folgen die Bilder 0 → 4 im Abstand eines
  Sechzehntels (126 BPM), auf RHYTHM, STRINGS und BASS.
- **Update 0.5.8 → 0.5.9** (`FM1_FLASH_STATE`): Die Nutzdaten des neu gespeicherten Satzes 31 sind byte-gleich mit
  denen von 0.5.8 (6332 Byte), die Sound-Bank ist unverändert. Am Speicher ändert sich nichts.
- **Last** (Emulator, Messbau `EL_DEBUG_PANEL`, gespeicherter Groove in allen vier Bereichen, Distortion DIST, PLAY auf
  RHYTHM mit Animation): Spitze 25 %, Maximum 34 %, Kern 1 15 %, keine späten Blöcke. Das ist wie bei 0.5.8 und 0.5.7.
- `check.sh` ok, `make test` ok.

## Alternativen

- Die Phase in jeder Engine aus einer übergebenen Position rechnen: ändert die gemeinsamen Engine-Dateien und die
  Schnittstelle der Bausteine, die der jx8p-Chat pflegt.
- „NEW GROOVE“ die eingestellten Längen behalten lassen: Das ändert eine gewohnte Bedienung (ein neuer Groove kommt aus
  dem Stil). Nicht gemacht, Frage an den Koordinator bzw. den Nutzer.

## Folgen

- Ein synchroner LFO beginnt bei laufendem Groove auf dem Takt. Bei einer Teilung von 4 Takten (16 Viertel) beginnt sein
  Zyklus auf Takt 1, 5, 9 … ab dem Start.
- Das Gerüst (`gm_ui.c`) zeigt den Boxer mit 8 Bildern je Viertel und gestoppt mit Bild 0. Ob es dort dieselbe Korrektur
  braucht, liegt beim sh101-Chat (gemeldet).

## Verlauf

- 2026-12-02: angelegt (Bau-Chat-Vertretung), umgesetzt in 0.5.9-alpha.
