# 0064: FM1-Electro: LFO SYNC auf dem Takt, Boxer ein Schlag je Viertel

- **Status:** vorgeschlagen (Gerätetest des Nutzers an POLY-8P + MONO-101, 02.12.2026: „gleich in allen Firmwares“; bis
  zur Bestätigung des Nutzers)
- **Stand:** 2026-12-02 (`firmware/FM1_ELECTRO-0.6.2-alpha.fwsc`, `check.sh` ok; am Gerät ungeprüft)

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

## Nachtrag 0.6.0: eigene Figur und Batterieanzeige

Die Punkte kamen nach dem Paket 0.5.9 dazu. Nach ADR 0035 erhöht jeder neue Testbuild Z: 0.5.9 → **0.6.0**.

- **Figur:** FM1-ELECTRO bekommt eine eigene Figur, den **Ramen-Koch** (`gemeinsam/app/sprites/src/ramen_loop.png`:
  16 Bilder, zwei Viertel je Durchlauf, Schlagbilder 4 und 12). Er ersetzt den Boxer.
  - Ecke: `ui/spr_ramen.h`, 50 × 55, mit `spr2c.py … 50x55` verkleinert, 22 000 Byte. Dasselbe Bildfeld oben rechts in
    der Notenrolle, hinter den Noten.
  - Takt: Bild = Position in zwei Vierteln × 16. So liegt ein Schlagbild (Spritzer) auf jedem Viertel. Gestoppt bleibt
    Bild 0.
  - Start: `ui/spr_ramen_big.h`, 108 × 119, 102 816 Byte. Die Schleife läuft einmal durch (16 × 120 ms), das letzte
    Bild bleibt bis 2 s stehen, darunter „FM1-ELECTRO“ und die Version.
  - Flash: Der Boxer (11 024 + 44 096 Byte) fällt weg. Das Image wächst von 318 auf 388 KB (von 581 KB).
- **Batterieanzeige** (ADR 0065, gemeinsamer Baustein `gm_batt.h` des sh101-Chats). FM1-Electro hatte keine eigene
  Abfrage, `fm1/el_app.c` setzte `battery` fest auf 0; der Baustein ist also die bessere (einzige) Lösung.
  - `fm1/el_app.c` ruft `gm_batt_poll(ms, usb_host_live())` in der Hauptschleife auf. `usb_host_live()` ist aus der
    Gerüst-Plattform nach `platform/firmware/src/usb.c` übernommen, mit gleicher Bedeutung.
  - `el_glue_battery` gibt Stand, Laden, fast leer und den Rohwert an die Oberfläche.
  - `ui/el_ui.c` (`draw_battery`) zeichnet 13 × 7 px im Kopf jeder Seite bei x 128, y 19, zwischen dem Namen des Beats
    (höchstens 10 Zeichen, bis x 64) und dem Tempo (x 150). Seit 0.6.1 wie `gm_batt_draw`: drei Striche nach den
    Schwellen der Original-Firmware (roh ≥ 591 / 561 / 531, `gm_batt.level`). Beim Laden ist sie grün und die Striche
    laufen; leer und ohne Laden ist sie rot und blinkt einmal je Sekunde. Ohne gültigen Wert ist nichts zu sehen.
  - OPTIONS zeigt oben den Rohwert (`BAT nnn`), zum Einstellen der Grenzen am Gerät.
  - Im Emulator geprüft (0.6.1) mit `EL_APP_CFLAGS="-DGM_BATT_TEST=0"` (leer: rot, blinkt),
    `"-DGM_BATT_TEST=40 -DGM_BATT_TEST_CHG=1"` (grün, die Striche laufen) und `"-DGM_BATT_TEST=50"` (zwei Striche, grau);
    das Paket baut ohne Testwerte.
- **Nachweis 0.6.0:**
  - Update 0.5.9 → 0.6.0 (`FM1_FLASH_STATE`): Nutzdaten byte-gleich (6332 Byte), Sound-Bank unverändert.
  - `check.sh` ok, `make test` ok. Image 388 708 von 581 564 Byte, RAM 74 852 Byte.
  - Last: Die Figur und die Batterie zeichnet die Bedienschleife, nicht der Audio-Takt (wie in 0.5.8 gemessen).

## Nachtrag 0.6.2: S&H im LFO, Figur nur auf freier Fläche

Wunsch des Nutzers (02.12.2026): S&H als LFO-Welle, die mit SYNC auf dem Notenwert springt; die kleine Figur nur auf
Seiten, wo sie im Takt läuft und nichts verdeckt.

- **S&H war schon da**, in allen drei Synths von FM1-Electro, jeweils hinten in der Liste:
  - POLY-8P: LFO SHP `JX, TRI, SINE, SAW UP, SAW DN, SQUARE, S&H, RANDOM`. Die JX-Stellung `RANDOM` von LFO WAVE ist
    ebenfalls Sample & Hold.
  - JUPI-6 und MKS-50: LFO WAVE `TRI, SINE, SAW UP, SAW DN, SQUARE, S&H, RANDOM`.
  - Es kommt also keine neue Welle dazu, und die Liste bleibt, wie sie ist. Gespeicherte Sounds und Presets sind
    unberührt, und die Engine-Dateien ändern sich nicht.
- **Nachweis S&H mit SYNC** (`host/lfo_sync_test.c`, in `make test`): Teilung 1 und 2 Viertel, mit Tempowechsel, für
  POLY-8P (RHYTHM, STRINGS) und JUPI-6 (BASS).
  - Mit `EL_LFO_LOCK`: genau 12 neue Werte in 12 Zyklen, jeweils höchstens 0,0054 Zyklen nach dem Zyklusbeginn. Es gibt
    keinen Doppelsprung an der Grenze. Der Test schlägt bei falscher Anzahl oder über 0,01 fehl.
  - Ohne Schalter (nur gemeldet): Die Sprünge liegen bis 0,49 Zyklen neben dem Takt.
- **Figur:** Die Ecke der Notenrolle war nicht frei. Dort liegen Oktavlinien, Noten, die Spielspalte und der
  Schrittcursor. Der Koch steht jetzt nur noch auf der **BEAT-Seite**, unten rechts im Streifen unter der Akzentzeile
  (x 213, y 165, bis über die Fußzeile bei y 190). In diesen Streifen zeichnet sonst nichts.
  - Größe: `ui/spr_ramen.h` mit 23 × 25 Pixeln, 4 608 Byte statt 22 000 Byte.
  - Takt wie bisher: zwei Viertel je Durchlauf, ein Spritzer auf jedem Viertel, gestoppt Bild 0.
  - Von RHYTHM, STRINGS und BASS ist er entfernt. Die Übersicht, der Editor und OPTIONS hatten nie eine Figur.
  - Die Startanimation bleibt.
- **Nachweis 0.6.2** (Emulator, Paket ohne Messbau):
  - Bewegung: BEAT-Seite mit PLAY, vier Bilder im Abstand von 120 ms (ein Sechzehntel bei 126 BPM) zeigen vier
    verschiedene Posen. Auf RHYTHM ist keine Figur zu sehen. Bild: `docs/bilder/0062-electro-ecke.png`.
  - Update 0.6.1 → 0.6.2 (`FM1_FLASH_STATE`, 6 s): einmal gespeichert, die Nutzdaten des Satzes 31 sind byte-gleich mit 0.6.1,
    die Sound-Bank ist unverändert. Danach einmal neu geladen.
  - `check.sh` ok, `make test` ok. Image 371 364 Byte statt 388 708 Byte, der kleinere Koch spart gut 17 KB.
- **Verstärker spät ein** (Plattform, Commit e38ade8 des Koordinators): PC6 geht erst nach etwa 0,3 s Stille an.
  Das verringert das Knacken beim Einschalten (am Gerät noch ungeprüft). Im Emulator (`FM1_GPIO_TRACE`) endet
  0x50080 mit gesetztem Bit 6, und der Klang spielt.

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
- 2026-12-02: 0.6.0-alpha: Ramen-Koch statt Boxer (Ecke und Start), Batterieanzeige (Nachtrag oben).
- 2026-12-02: 0.6.1-alpha: Batterie mit den Schwellen der Original-Firmware (`gm_batt.h` 4c3b60d: drei Striche, `low` = leer); Update 0.6.0 → 0.6.1 im Emulator (Nutzdaten gleich), check.sh, make test ok.
- 2026-12-02: 0.6.2-alpha: S&H im LFO geprüft (war schon da, Host-Test für SYNC), Ramen-Koch nur noch auf der BEAT-Seite im freien Streifen, Knacken beim Einschalten verringert (Plattform e38ade8, am Gerät noch ungeprüft) (Nachtrag oben).
