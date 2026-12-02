# Sprite-Quellen (Animationen, ADR 0062, FEATURES U17)

Alle Figuren sind **eigene Figuren**, mit SpriteCook erzeugt (keine Figuren, Sprites oder Grafiken aus fremden Spielen).
Sheets: Bilder waagerecht nebeneinander, gleich groß, Hintergrund transparent (Alpha nur 0 oder 255).

| Datei | Bildgröße | Bilder | Farben | Inhalt | SpriteCook asset_id |
|---|---|---|---|---|---|
| `boxer_still.png` | 96 × 80 | 1 | 15 + transparent | Boxer am Sandsack, Standbild (Grundfigur) | `3ffc2053-6075-49e1-bdbc-887996db93b5` |
| `boxer_loop.png` | 104 × 106 | 8 | 15 + transparent | Schlagschleife: Ausholen, Gerade, Sack pendelt, zurück; ein Schlag je Viertel | `2c651a76-a6a9-4119-b855-cf4539ad8536` (aus dem Standbild animiert) |
| `boxer_start.png` | 104 × 106 | 16 | 15 + transparent | Startanimation (~1,5 s bei 94 ms je Bild): Boxer kommt von links mit kleinen Sprüngen herein, steht, dann ein Schlag (Bilder 9–16 = Schleife) | abgeleitet aus `2c651a76-a6a9-4119-b855-cf4539ad8536` (ohne neue Generierung zusammengesetzt) |
| `boxer_loop_pinata.png` | 104 × 106 | 8 | 15 + transparent | Wie `boxer_loop.png`, aber der Sack pendelt nach der pinata-Physik (Stoß bei jedem Treffer) | abgeleitet aus `2c651a76-a6a9-4119-b855-cf4539ad8536` (ohne neue Generierung) |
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
