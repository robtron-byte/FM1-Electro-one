# 0062: Pixel-Animationen (eigene Figuren) im Gerüst

- **Status:** angenommen (Boxer vom Nutzer freigegeben, 01.12.2026)
- **Stand:** 2026-12-01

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
