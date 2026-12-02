# Effekt-Sheets (Auswahl des Nutzers, 02.12.2026)

Die Effekte hat der Nutzer im Effekt-Labor (Artefakt „FM-1 Effekt-Labor“, Ansicht ZUORDNUNG) je Funktion angehakt.
Herkunft: pixelfx (git.patch.gg/patch/pixel-effects), mit Code gezeichnet und hier als Bildstreifen gerendert.

- Format wie die Figuren: Bilder waagerecht nebeneinander, gleich groß, transparent (Alpha 0/255), höchstens 15 Farben.
- Gerendert mit 12 Bildern/s, höchstens 32 Bilder; längere Schleifen gleichmäßig über ihre ganze Dauer verteilt
  (Feld `ms_je_bild`), damit sie nahtlos schleifen.
- Größte Fläche je Funktion: Punch-ins 72 × 72, TREFFER 64 × 64, HINTERGRUND 240 × 150, DRIVE TUBE/OD/DIST/RAT 120 × 150,
  START 200 × 150, GESPEICHERT 120 × 120. Größere Effekte sind mit Nächster-Nachbar verkleinert (`verkleinert: true`).
- Alles in `zuordnung.json`: die Auswahl je Funktion und je Sheet Datei, Funktion, Effekt, Größe, Bildzahl, Zeit je Bild,
  Schleife ja/nein, Farbzahl, Speicher bei 4 Bit je Pixel, sha12.

**Speicher:** alle 35 Sheets zusammen etwa 4,1 MB bei 4 Bit. Die vier Hintergründe (je ~0,5 MB) und die Start-Effekte
(0,1–0,4 MB) sind die großen Posten; fürs Gerät eher je Firmware einen Hintergrund und einen Start-Effekt wählen, oder
Hintergründe wie Glühwürmchen und Regen dort im Code zeichnen.

**Hinweis:** Einige Effekte zeigen die Ersatzfigur von pixelfx, an der sie wirken (glitch, disintegrate, haste, slowed,
claw-swipe, chain-lightning, charge-up, thunderclap). Am Gerät soll der Effekt stattdessen auf der Firmware-Figur wirken.
