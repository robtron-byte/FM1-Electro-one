# ASCII-Stücke (ascii-magic-art), Auswahl und Verwendung vom Animationen-Chat (02.12.2026)

Quelle: github.com/kailashsr38/ascii-magic-art (animierte Stücke als Code). Der Nutzer hat die Auswahl dem
Animationen-Chat überlassen.

| Stück | Verwendung |
|---|---|
| oscilloscope-morph | LFO-Seite: Wellenform, alle Firmwares |
| drum-machine-sequencer | Pattern-Seite DRUM-808 und 808+101 |
| graphic-eq-peak-hold | HOME: Pegel und Mixer |
| radial-sound-bars | Effekt-Seite (Delay, Hall) |
| tap-tempo-counter | Tempo einstellen (TAP) |
| cassette-tape-reels | Preset wird geladen |
| empty-cloud-saved | Gespeichert |
| empty-offline-plug | Fehler, kein MIDI |
| fireworks | Startanimation: Hintergrund |
| pixel-fire | DRIVE-Seite: Hintergrund |
| boombox-speaker-pump | Leerlauf MONO-101 |
| marching-snare-drum | Leerlauf DRUM-808 |
| walking-dog | Leerlauf 808+101 |
| piano-keys-melody | Leerlauf JX-8P |
| sleeping-cat | Leerlauf JX+SH |
| planet-astronaut-wave | Leerlauf MKS-50 |
| robot-wave-blink | Leerlauf MKS-ULTRA |
| synthwave-grid | Leerlauf JP-6 |
| modular-synth-patch | Leerlauf FM1-ELECTRO |

**Format** (`<stück>.json`): `cols`, `rows` (Zeichenraster), `fps` (12), `palette` (Farbcode → #rrggbb) und `frames`
(24 Bilder = 2 s), je Bild `text` (Zeichen, Zeilen mit `\n`) und `color` (gleich großes Raster aus Farbcodes,
Leerzeichen = Standardfarbe #e4e4e7). `zuordnung.json` listet alle Stücke mit Verwendung und Speicherbedarf.

**Auf dem Display:** jedes Zeichen wird eine Pixelzelle: Breite = 240 / Spalten (2–4 px), Höhe = doppelte Breite.
Braille-Zeichen sind 2 × 4 Punkte, ░ ▒ ▓ ein Bayer-Raster mit 25/50/75 %, alle übrigen Zeichen eine kleine Glyphe
aus einer Monospace-Schrift (im Effekt-Labor, Seite ASCII, so umgesetzt). So braucht ein Bild nur 1 Byte Zeichen +
1 Byte Farbe je Zelle (`bytes_roh`, 50–175 KB für 24 Bilder) statt fertiger Pixel; noch kleiner wird es, wenn das
Gerät einfache Stücke (Oszilloskop, Pegel, Feuer) direkt im Code zeichnet.
