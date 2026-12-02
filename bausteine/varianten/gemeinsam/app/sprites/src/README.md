# Sprite-Quellen (Animationen, ADR 0062, FEATURES U17)

Alle Figuren sind **eigene Figuren**, mit SpriteCook oder Weave (GPT Image 2.6) erzeugt (keine Figuren, Sprites oder Grafiken aus fremden Spielen).
Sheets: Bilder waagerecht nebeneinander, gleich groß, Hintergrund transparent (Alpha nur 0 oder 255).

| Datei | Bildgröße | Bilder | Farben | Inhalt | SpriteCook asset_id |
|---|---|---|---|---|---|
| `boxer_still.png` | 96 × 80 | 1 | 15 + transparent | Boxer am Sandsack, Standbild (Grundfigur) | `3ffc2053-6075-49e1-bdbc-887996db93b5` |
| `boxer_loop.png` | 104 × 106 | 8 | 15 + transparent | Schlagschleife: Ausholen, Gerade, Sack pendelt, zurück; ein Schlag je Viertel | `2c651a76-a6a9-4119-b855-cf4539ad8536` (aus dem Standbild animiert) |
| `boxer_start.png` | 104 × 106 | 16 | 15 + transparent | Startanimation (~1,5 s bei 94 ms je Bild): Boxer kommt von links mit kleinen Sprüngen herein, steht, dann ein Schlag (Bilder 9–16 = Schleife) | abgeleitet aus `2c651a76-a6a9-4119-b855-cf4539ad8536` (ohne neue Generierung zusammengesetzt) |
| `boxer_loop_pinata.png` | 104 × 106 | 8 | 15 + transparent | Wie `boxer_loop.png`, aber der Sack pendelt nach der pinata-Physik (Stoß bei jedem Treffer) | abgeleitet aus `2c651a76-a6a9-4119-b855-cf4539ad8536` (ohne neue Generierung) |
| `taiko_still.png` | 123 × 108 | 1 | 15 + transparent | Taiko-Trommler „runder Kraftprotz“ mit Trommel, Standbild (Grundfigur, DRUM-808) | Weave GPT Image 2.6, Ausgabe `4de30797-57f4-4557-8fe8-4e4226b26fc4` |
| `taiko_loop.png` | 122 × 112 | 16 | 15 + transparent | Taiko-Schleife mit fester Trommel: rechter Schlag (Bild 5, Funke), linker Schlag (Bild 13, Funke); zwei Viertel je Durchlauf | Weave GPT Image 2.6, Ausgabe `8f2b9541-7f62-4b90-b68e-435d45ab2fc3` (Sheet), Trommel festgesetzt |
| `taiko_loop_roh.png` | 122 × 112 | 16 | 15 + transparent | wie `taiko_loop.png`, Trommel so wie GPT sie zeichnet (wackelt leicht) | wie oben |
| `rad_still.png` | 87 × 90 | 1 | 15 + transparent | Radfahrer (808+101), Standbild | Weave GPT Image 2.6, Ausgabe `400ec878-e467-48a1-802c-07b1a6bc97d9` |
| `rad_loop.png` | 80 × 81 | 16 | 15 + transparent | Radfahrer (808+101): tritt auf der Stelle, zwei Kurbelumdrehungen, Schal flattert, Speedlines in Bild 5/13; zwei Viertel je Durchlauf, Schlagbild Index 4 | Weave GPT Image 2.6, Ausgabe `7eeb5579-7ef8-4438-a2ad-ea3d8e30ab03` (Sheet) |
| `kleid_still.png` | 72 × 108 | 1 | 15 + transparent | Tänzerin im Kleid (JX-8P), Standbild | Weave GPT Image 2.6, Ausgabe `ee7f51c6-0016-451c-975f-fd2bdd4febd2` |
| `kleid_loop.png` | 105 × 122 | 16 | 15 + transparent | Tänzerin im Kleid (JX-8P): Retro-Tanz, Pose links (Bild 5) und rechts (Bild 13), Rock schwingt; zwei Viertel je Durchlauf, Schlagbild Index 4 | Weave GPT Image 2.6, Ausgabe `ca90277a-4127-4c97-b277-4ffc97245d36` (Sheet) |
| `katze_still.png` | 78 × 66 | 1 | 15 + transparent | Katze mit Kopfhörern am Synth (JX+SH), Standbild | Weave GPT Image 2.6, Ausgabe `6cd003dc-db71-435e-b456-050306128bbb` |
| `katze_loop.png` | 90 × 81 | 16 | 15 + transparent | Katze mit Kopfhörern am Synth (JX+SH): tippt Tasten in Bild 5/13, Noten steigen auf; zwei Viertel je Durchlauf, Schlagbild Index 4 | Weave GPT Image 2.6, Ausgabe `0e337a43-3100-4380-890b-5c6f941e782c` (Sheet) |
| `astronaut_still.png` | 52 × 62 | 1 | 15 + transparent | Astronaut (MKS-50), Standbild | Weave GPT Image 2.6, Ausgabe `b7b85c03-6c6b-4c8f-a4dc-ac9c9352d2ba` |
| `astronaut_loop.png` | 65 × 83 | 16 | 15 + transparent | Astronaut (MKS-50): schwebt und winkt, Antennenlicht blinkt in Bild 5/13; zwei Viertel je Durchlauf, Schlagbild Index 4 | Weave GPT Image 2.6, Ausgabe `7063a88b-f32a-4701-8467-b926734230f8` (Sheet) |
| `roboter_still.png` | 71 × 92 | 1 | 15 + transparent | Spielzeug-Roboter (MKS-ULTRA), Standbild | Weave GPT Image 2.6, Ausgabe `5fe45c9c-555e-4fa9-8c58-7d3232daa16b` |
| `roboter_loop.png` | 78 × 88 | 16 | 15 + transparent | Spielzeug-Roboter (MKS-ULTRA): Robotertanz, Arm hoch und Augenblitz in Bild 5/13, Antennenfeder wippt nach; zwei Viertel je Durchlauf, Schlagbild Index 4 | Weave GPT Image 2.6, Ausgabe `e8ef05a9-cc8d-4ad2-be07-c6576cffb3b5` (Sheet) |
| `sushi_still.png` | 101 × 79 | 1 | 15 + transparent | Sushi-Koch (JP-6, neu, Standbild | Weave GPT Image 2.6, Ausgabe `645032c8-a22b-42d0-ad15-0bc33d90b29a` |
| `sushi_loop.png` | 144 × 131 | 16 | 15 + transparent | Sushi-Koch (JP-6, neu: älter, grauer Bart, blaue Mütze): schneidet Lachs, Scheibe fällt in Bild 5/13; zwei Viertel je Durchlauf, Schlagbild Index 4 | Weave GPT Image 2.6, Ausgabe `f7502df7-85c0-4984-9559-3065e33a9e32` (Sheet) |
| `ramen_still.png` | 103 × 128 | 1 | 15 + transparent | Ramen-Koch (FM1-ELECTRO), Standbild | Weave GPT Image 2.6, Ausgabe `0110ab23-3fa1-4588-a1c6-0927a7421d2a` |
| `ramen_loop.png` | 108 × 119 | 16 | 15 + transparent | Ramen-Koch (FM1-ELECTRO): schüttelt das Nudelsieb, Wasserspritzer in Bild 5/13, Dampf; zwei Viertel je Durchlauf, Schlagbild Index 4 | Weave GPT Image 2.6, Ausgabe `baa6d302-7e4a-425f-88af-8696a4d22d05` (Sheet) |
| `placeholder_boxer.png` | – | – | – | Platzhalter des Haupt-Chats | – |

Hinweise:
- `boxer_still.png` ist die auf 15 Farben reduzierte Fassung (Median-Cut, ohne Dithering); das Original von SpriteCook hat 28 Farben.
- `boxer_loop.png`: von SpriteCook mit 15 Farben geliefert (108 × 108 je Bild), auf den gemeinsamen Umriss aller Bilder
  zugeschnitten (104 × 106). Der Sack wurde nachbearbeitet (01.12.2026: ruhiges Pendeln): SpriteCooks Sack springt von Bild zu
  Bild; ersetzt durch den Sack aus Bild 8 mit fester Aufhängung, unten um 0/1/3/2/0/2/3/1 px ausgelenkt (geschert).
  Die Boxerfigur blieb unverändert.
- `boxer_start.png`: aus Bild 8 der Schleife (Boxer und Sack getrennt bei x < 64 / x ≥ 74) zusammengesetzt; der Sack hängt
  fest, der Boxer gleitet herein (Versatz −62 … 0, Sprung bis 3 px). Der Firmware-Name steht unter dem Bild (nicht im Sheet).
  Letztes Bild darf länger stehen bleiben (Vorschlag ~0,9 s).
- Stil und Größe vom Nutzer freigegeben (01.12.2026): „passt so … es muss nicht so klein sein“.

## Effekte (`fx/`)

Effekt-Sheets nach der Auswahl des Nutzers im Effekt-Labor (02.12.2026), je Funktion (Punch-ins, Treffer, Hintergrund, DRIVE, Start, Gespeichert): siehe `fx/README.md` und `fx/zuordnung.json`.

## ASCII-Stücke (`ascii/`)

19 animierte ASCII-Stücke (ascii-magic-art) mit fester Verwendung (LFO, Pattern, Pegel, Effekte, Tempo, Laden, Gespeichert, Fehler, Start, Drive, Leerlauf je Firmware): siehe `ascii/README.md` und `ascii/zuordnung.json`.
- `boxer_loop_pinata.png` (02.12.2026, vom Nutzer gewünscht): Boxer und Stirnband unverändert aus `boxer_loop.png`; der Sack
  (Bild 5 von `boxer_loop.png`, x ≥ 74) pendelt nach dem XPBD-Löser von pinata (github.com/dsablic/pinata, `src/sim/solver.ts`):
  Kette aus 3 Gliedern am festen Haken, schwerer, steifer Sack, Stoß nach rechts in Bild 1 und 5 (Treffer), 120 BPM,
  4 Bilder je Viertel, eingeschwungener Zustand nach 30 Schleifen. Ruhelage = Treffbild 1. Auslenkung unten
  0/+1/+1/−5/0/+1/+1/−5 px; je Zeile geschert (harte Pixel, keine neuen Farben). Neu bauen:
  `node pinata/sack_sim.ts <pinata>/src pinata/sack_120.json 120 4 120` (Node ≥ 24), dann
  `python3 pinata/boxer_sack.py boxer_loop.png pinata/sack_120.json boxer_loop_pinata` (braucht numpy, Pillow, scipy).
  Die Geräte-Header (`spr_boxer.h`, `spr_boxer_start.h`) sind noch aus `boxer_loop.png` erzeugt; Übernahme in die Firmwares
  macht der Animationen-Chat bzw. der Gerätechat.
- Taiko-Trommler (02.12.2026, vom Nutzer freigegeben): Standbild mit GPT Image 2.6 in Weave (Boxer als Stilvorlage, 8 Credits),
  dann 4 × 4-Sheet nach kiki-pixel-gif (github.com/Mayzmei/kiki-pixel-gif) mit dem Standbild als Vorlage (2048², 8 Credits).
  `werkzeuge/sheet2sprite.py`: Schnitt an der leersten Linie (kiki), Pixelraster wie dotomata (github.com/zeikar/dotomata,
  hier 4,0 px), je Zelle Median, gemeinsame Palette 15 Farben (k-means), ausgerichtet an rechter Kante und Fußlinie.
  `werkzeuge/taiko_fixdrum.py`: Trommel = häufigste Farbe je Pixel über alle 16 Bilder (`werkzeuge/taiko_trommel_mode.png`),
  Stockrest auf dem Fell entfernt, Trommler/Stöcke/Funken je Bild darüber; in Bild 5 und 13 rückt die Trommel 1 px nach rechts.
  Schlagbild 5 (Index 4) liegt auf dem Viertel, Bild 13 ein Viertel später (Effekt-Labor: `beats: 2`). Trefferpunkt im Bild
  etwa x 0,72 / y 0,55. Für die Geräte-Ecke verkleinern (`spr2c.py … BREITExHÖHE`).
  `werkzeuge/pixelize.py`: Einzelbild (grüner Hintergrund) auf Pixelraster und 15 Farben.
- Weitere Figuren (02.12.2026, Nutzer: „mach einfach“): gleicher Weg wie der Taiko-Trommler (Standbild im Boxer-Stil, dann
  4 × 4-Sheet mit dem Standbild als Vorlage, je 8 Weave-Credits). `werkzeuge/sheet2sprite.py` mit Ausrichtung `right`
  (feste Requisite rechts: Katze/Synth, Ramen-Topf, Sushi-Theke), `feet` (Rad, Kleid, Roboter) oder `none` (Astronaut
  schwebt). Höhepunkt jeweils Bild 5 und 13. Der erste Sushi-Koch (Stilprobe vom 01.12.) ließ sich in Weave nicht als
  Vorlage laden; der neue Sushi-Koch hat bewusst kein Stirnband (Abstand zum Boxer, Wunsch des Nutzers).
  Größen unterschiedlich (65–144 px breit); für die Geräte-Ecke mit `spr2c.py … BREITExHÖHE` verkleinern.
- Feste Requisite (02.12.2026, Rückmeldung des Nutzers: „Die Animation vom Ramen-Koch ist noch nicht sauber“):
  `werkzeuge/requisite_fest.py` sucht je Bild den ganzzahligen Versatz (±8 px), bei dem die Requisite im Rechteck am
  besten auf Bild 0 passt, und schiebt das ganze Bild zurück. Mit `--fest` wird die Requisite danach festgesetzt:
  häufigste Farbe je Pixel (in mindestens 3/4 der Bilder), Figur, Dampf und Hände bleiben darüber. Größe, Bilderzahl
  und Schlagbilder (Index 4/12) bleiben gleich. Angewandt:
  - `ramen_loop.png`: Topf (`58 76 108 119 --fest`). Bild 4/5 waren 6 px, Bild 12 7 px, Bild 13 2 px versetzt
    (sheet2sprite richtete an der rechten Kante aus, der Spritzer schob sie). 72 Spritzer-Pixel am rechten Rand fallen weg.
  - `katze_loop.png`: Synth (`40 55 90 81 --fest`), Bild 3/7/11/15 waren 1–2 px versetzt.
  - `rad_loop.png`: Rad (`0 50 80 81`, nur ausgerichtet; die Speichen drehen sich), 1 px Zittern in 8 Bildern.
  - `roboter_loop.png`: Füße (`0 74 78 88`, nur ausgerichtet), 1–3 px Zittern.
  Geprüft und unverändert: Sushi-Koch (Theke steht fest), Taiko (schon fest, Trommel wackelt in den Treffbildern
  gewollt 1 px), Tänzerin (tanzt mit Schritten, keine feste Requisite), Astronaut (schwebt gewollt), Boxer.
  Die Geräte-Header aus diesen vier Sheets müssen neu erzeugt werden.
