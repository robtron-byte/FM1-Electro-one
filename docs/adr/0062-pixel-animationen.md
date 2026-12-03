# 0062: Pixel-Animationen (eigene Figuren) im Gerüst

- **Status:** angenommen (Boxer vom Nutzer freigegeben, 01.12.2026)
- **Stand:** 2026-12-01 (Einbau Gerüst-Firmwares)

## Kontext

Wunsch des Nutzers (01.12.): kleine Kämpfer in Pixel-Art im Stil der Neo-Geo-Kampfspiele, die im Takt schlagen, auf
eine Trommel hauen oder einen Boxsack boxen, für die Punch-in-Effekte, die Einstellungsseiten und eine Startanimation.
Die Bedienung darf nicht leiden. Die Figuren entstehen mit SpriteCook (eigener Chat). Figuren, Sprites oder Grafiken
aus fremden Spielen (genannt wurden Garou und The Last Blade, auch ein ROM) werden nicht verwendet: nur eigene Figuren
in einem ähnlichen Stil, weil die Firmwares öffentlich verteilt werden.

## Entscheidung

- **Format:** PNG-Sheets (Bilder waagerecht, transparent) in `bausteine/varianten/gemeinsam/app/sprites/src/`.
  `tools/spr2c.py` macht daraus einen C-Kopf: höchstens 15 Farben + transparent (wie die 16er-Paletten des Neo Geo),
  4 Bit je Pixel, Palette RGB565, Konstanten im Flash.
- **Zeichnen:** `app/gm_sprite.h` (`SPR`) zeichnet ein Bild in die Streifen der Plattform wie alles andere, nur auf dem
  Bedien-Kern, nie im Audio. Geänderte Streifen schickt das Gerüst ohnehin nur bei Änderung ans Display.
- **Einstellungsseiten:** die Figur oben rechts über dem Bild der Seite (48 × 48 bei x 188, y 28), vor dem Bild
  gezeichnet (Kurven bleiben sichtbar). Bei laufender Folge ein Schlag je Viertel (Bild aus `clk_ticks % 24`, wie das
  Licht von PLAY), gestoppt in Deckung. Wird gedreht und der Kopf zeigt Regler und Wert groß, macht sie Platz.
- **Schalter `GM_ANIM`** (Standard 0: alle Firmwares bitgleich, geprüft an SH101 0.1.8); eine Variante setzt ihn in
  ihrem `build.py`, sobald die echten Figuren da sind.
- **Platzhalter:** `tools/sprite_placeholder.py` zeichnet einen einfachen eigenen Boxer aus Grundformen
  (`placeholder_boxer.png`, 48 × 48, 8 Bilder), nur zum Prüfen von Zeichnen, Takt und Platz; er wird ersetzt.

## Alternativen

- Eigener Bildpuffer für Sprites: kostet RAM, das in den Firmwares knapp ist; die Streifen reichen.
- 8 Bit je Pixel oder RGB565 direkt: doppelt bzw. vierfach so viel Flash, ohne sichtbaren Gewinn bei 15 Farben.

## Folgen

- Flash: 48 × 48 × 8 Bilder = 9 KB je Figur; die Gerüst-Firmwares haben mehrere hundert KB frei (SH101: App 163 KB).
- Noch offen: Startanimation (Haken beim Start, jede Taste überspringt), Punch-in-Figuren (Firmwares mit Punch-ins),
  Eintrag „ANIMATIONEN AN/AUS“ in den Einstellungen (Speicher je Firmware), FM1-Electro (eigene Oberfläche `ui/`).

## Verlauf

- 2026-12-01: angelegt; Gerüst-Seite mit Platzhalter, im Emulator mit MONO-101 geprüft (check.sh ok, Figur schlägt im
  Takt); Stil-Vorgabe an den Animationen-Chat: Neo-Geo-Machart (größer, 3–4 Schattierungen je Fläche, farbige Umrisse)
- 2026-12-01: erstes SpriteCook-Muster (`boxer_loop.png`, 8 Bilder à 104 × 106, eigene Figur) in der Seitenecke: `spr2c.py`
  verkleinert mit Option `52x53` und ordnet die Pixel wieder der Palette des Originals zu (eine neue Quantisierung hatte
  das Blau der Jacke verloren); Ecke bei x 184, y 24. Im Emulator mit MONO-101 und `GM_ANIM=1`: check.sh ok, Schlag im
  Takt. Ein vom Nutzer geschicktes Grafikpaket (über 5000 Bilder) enthielt Sprites aus kommerziellen Kampfspielen und
  wurde nicht übernommen (nur eigene Figuren, siehe Kontext)
- 2026-12-01: Der Nutzer gibt den Boxer frei, er soll in alle Firmwares; Übergabe an einen anderen Chat über die Arbeitstafel (Abschnitt Animationen, nächste Schritte)
- 2026-12-01: eigene Oberflächen (jx8p-Chat): DRUM-808 0.2.5, DRUM-808 + MONO-101 0.1.4, POLY-8P 0.3.1 mit `GM_ANIM=1`.
  - Ecke: DRUM-808 nur in HOME (das Raster mit 15 Instrumenten füllt den Bildschirm, die Plätze rücken zusammen);
    808 + 101 unter dem Raster, in BASS oben rechts, in HOME.
  - POLY-8P: oben rechts wie im Gerüst, nicht auf HOME, MIDI, Browser, SYSTEM, TEMPO, SETS und VOICE; 1,5 s nach dem
    Drehen ausgeblendet.
  - Startbild aus `sprites/spr_boxer_start.h` (neu, 16 Bilder 104 × 106 aus `boxer_start.png`, 88 kB Flash), 94 ms je
    Bild, das letzte 0,4 s, Name darunter; jede Taste und jeder Regler überspringt es (das Loslassen wird abgewartet).
  - Schalter: DRUM-808 EDIT + OCT+ (gespeichert im Feld `pad` des Blob-Kopfs), POLY-8P SYSTEM KNOB 4 (Bit 7 von
    `set.clk_send`); alte Stände laden mit AN.
  - Last unverändert (Bedien-Kern, außerhalb des Audios); Update-Nachweis im Emulator mit `FM1_FLASH_STATE`.
- 2026-12-01: FM1-Electro 0.5.8 (Bau-Chat-Vertretung), Schritte 2–4 für die eigene Oberfläche `ui/el_ui.c`:
  - **Schalter** `EL_ANIM` (Standard 0, Host-Tests unverändert; `tools/build_platform.py` baut mit 1).
  - **Zeichnen:** `ui/el_sprite.h` zeichnet das Format von `gm_sprite.h` in die Streifen von `ui/gfx.h`. Die Figuren
    kommen aus `gemeinsam/app/sprites/spr_boxer.h` (52 × 53) und `ui/spr_boxer_big.h` (104 × 106, `spr2c.py` ohne
    Größenangabe).
  - **Ecke:** Das BEAT-Raster, die Übersicht und der Editor haben keine freie Ecke. Der Boxer steht deshalb oben rechts
    in der Notenrolle der Synth-Seiten (x 164, y 54), über dem Laufbalken, aber unter den Noten (keine Note wird
    verdeckt). Ein Schlag je Viertel aus der Transportzählung (Schritt und Anteil des Schritts, 8 Bilder je Viertel),
    gestoppt Bild 0 (Deckung). Eine eigene Signatur zeichnet nur die Streifen der Figur neu.
  - **Start:** großer Boxer über „FM1-ELECTRO“ und der Version, höchstens 2 s; jede Taste, jeder Drehgeber und der
    Lautstärkeregler (> 24 Schritte) beenden ihn, der beendende Druck tut sonst nichts.
  - **Einstellung:** OPTIONS → ANIMATION ON/OFF (rechts = ON). Gespeichert als Option 14 (`EL_OPT_ANIM_OFF`, 0 = an),
    die seit Satz 25 ohnehin im Satz steht: Stände von 0.5.7 und älter haben dort 0 und laden mit ON. Kein neues
    Satzformat. OFF schaltet Ecke und Start ab.
  - **Last** (Emulator, gespeicherter Groove in allen vier Bereichen, Distortion DIST, PLAY, Seite RHYTHM, Messbau
    `EL_DEBUG_PANEL`): ohne und mit Animation gleich, Spitze 25 %, Maximum 34 %, Kern 1 15 %, keine späten Blöcke.
    Die Figur zeichnet die Bedienschleife, nicht der Audio-Takt.
  - **Update 0.5.7 → 0.5.8** (`FM1_FLASH_STATE`): Nutzdaten des neuen Satzes 31 gleich denen von 0.5.7 (6332 Byte),
    Sound-Bank unverändert, ANIMATION ON; OFF gespeichert und nach dem Neustart ohne Start und Ecke.
  - **Bilder:** `docs/bilder/0062-electro-ecke.png`, `docs/bilder/0062-electro-start.png`.
- 2026-12-02: FM1-Electro 0.5.9 (Gerätetest): Das Boxer-Blatt hat zwei Schläge (Bild 0 und 4). Die 8 Bilder laufen jetzt über
  zwei Viertel, so kommt ein Schlag je Viertel; gestoppt steht Bild 6 (Deckung) statt Bild 0 (ein Schlag). Siehe ADR 0064.
- 2026-12-01: Einbau in die Gerüst-Firmwares (Schritte 1, 3, 4 der Arbeitstafel): MONO-101 0.1.9, POLY-8P + MONO-101 0.1.7,
  JUPI-6 0.1.7, ALPHA ULTRA 0.2.1 bauen mit `GM_ANIM=1`. Ecke nach x 124 verschoben (bei x 184 verdeckte die Figur das
  „EDITED“ rechts oben). Startanimation: `boxer_start.png` (16 Bilder, 104 × 106, `sprites/spr_boxer_start.h`, 88 kB
  Flash, gemeinsam mit dk808/dk101), 94 ms je Bild, das letzte steht bis 2 s, darunter Name und Version; jede Taste, Note
  oder jeder Regler beendet sie und wirkt zugleich. Schalter GLO, SYSTEM, ANIM (Feldart `K_ANIM`), gespeichert im Journal
  als angehängtes Feld `set.anim_off` (nur Gerüst-Oberfläche; ein älterer Eintrag lädt mit AN), AUS schaltet Ecke und
  Start ab. Last: Die Figur zeichnet nur der Bedien-Kern; MONO-101 im Messbau mit/ohne Figur 47,2/47,0/25,1 % gegen
  47,1/47,0/25,1 % (Gesamt/Kern 0/Kern 1), Spitzen gleich. Damit hat der Boxer jede Firmware (eigene Oberflächen
  siehe die Einträge davor)
- 2026-12-02: Eigene Figur je Firmware (Wunsch des Nutzers) in den eigenen Oberflächen (jx8p-Chat): DRUM-808 0.2.6
  Taiko-Trommler (Ecke 58 × 53, Start 122 × 112), DRUM-808 + MONO-101 0.1.5 Radfahrer (52 × 53, 80 × 81), POLY-8P 0.3.2
  Tänzerin (46 × 53, 105 × 122; Ecke x 124 wie im Gerüst). 16 Bilder über zwei Viertel (Schlagbilder 4 und 12), gestoppt
  Bild 0; die Startanimation zeigt die Schleife einmal groß, den Namen darunter. Header in `gemeinsam/app/sprites/`.
- 2026-12-02: FM1-Electro 0.6.2-alpha: Der Ramen-Koch steht nur noch dort, wo nichts anderes gezeichnet wird: auf der
  BEAT-Seite unten rechts unter der Akzentzeile, 23 × 25 Pixel. In der Notenrolle lag er über Oktavlinien und der Spielspalte
  (Wunsch des Nutzers: nie etwas verdecken). Takt unverändert; siehe ADR 0064, Nachtrag 0.6.2
- 2026-12-03: DRUM-808 0.2.7, DRUM-808 + MONO-101 0.1.6, POLY-8P 0.3.3: Figur nur auf HOME/PLAY, Pattern bzw. SEQ und ARP, in einem freien Feld (verdeckt nichts, wie ADR 0066); bewegt sich, wenn etwas spielt, auch gestoppt (Ausgang nicht still); LFO-Welle S&H sichtbar benannt (war RANDOM/RAND); SH-101 der Kombi mit SYNC: kein S&H-Schritt fällt mehr aus. Knacken beim Einschalten verringert (Plattform e38ade8, am Gerät noch ungeprüft). Update-Nachweis, make test und Emulator-Prüfung (check.sh) nicht gelaufen (Wunsch des Nutzers: schneller ausliefern).
