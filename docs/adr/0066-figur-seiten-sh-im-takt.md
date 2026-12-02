# 0066: Figur nur auf HOME, SEQ und ARP; LFO S&H im Takt

- **Status:** angenommen (Wunsch des Nutzers, über den Koordinator 02.12.2026)
- **Stand:** 2026-12-02 (SH101 0.2.1, JXSH 0.1.9, JP6 0.1.9, MKSULTRA 0.2.3; Emulator geprüft, Gerät offen)

## Kontext

Kurzer Gerätetest von JXSH 0.1.8: „Die kleine Katze in der Ecke hat sich nicht bewegt.“ Dazu zwei Wünsche:
Sample & Hold als LFO-Welle in jedem Synth mit LFO (am Ende der Liste, damit gespeicherte Sounds ihre Welle behalten;
mit SYNC im Notenwert), und die kleinen Figuren nur auf wenigen Seiten, wo sie im Takt laufen und nichts verdecken.

Befunde:

- **Katze:** Im Emulator schlägt sie im Takt, sobald PLAY, eine Folge, ein Arp oder eine Schleife läuft (ADR 0063).
  Werden nur Tasten gespielt, läuft nichts davon: `gm_running()` ist 0, die Figur steht auf Bild 0. Das passt zum
  kurzen Test. Die Bilder des Sheets unterscheiden sich (je 400–700 Pixel), der Takt zählt (`clk_ticks`).
- **S&H gibt es schon in allen vier:** MONO-101 (Baustein sh101) Welle 2 „RAND“ = Sample & Hold (neuer Wert beim Wrap);
  POLY-8P (jx-Kern) Welle 0 „RANDOM“ (der Schalter des Originals ist S&H) und SHAPE „S&H“; JP-6 Welle 5 „S&H“; MKS Ultra
  Welle 4 (S&H, die Seite zeigte nur Zahlen). Eine neue Welle anzuhängen hätte eine zweite gleiche Welle ergeben.
- **S&H mit SYNC sprang am Schlag manchmal doppelt:** `GM_LFO_LOCK` (ADR 0063) setzt die Phase je Block auf den Takt.
  Lief der Kern knapp voraus und hatte schon gewickelt (Phase 0,005), während der Takt noch vor dem Schlag stand
  (0,995), setzte der Lock die Phase zurück vor den Wrap: der Kern wickelte gleich noch einmal, S&H zog zwei Werte.

## Entscheidung

- **S&H:** keine neue Welle (es gibt sie überall); die Namen zeigen es: MONO-101 „S&H“ statt „RAND“ (Wert 2 bleibt,
  gespeicherte Sounds unverändert), MKS Ultra WAVE mit Namen (SINE TRI SAW SQR S&H NOISE) statt Zahlen. JP-6 und
  POLY-8P zeigen schon „S&H“ bzw. RANDOM (= S&H) und SHAPE „S&H“. Kein Klang ändert sich, daher kein Schalter (ADR 0006).
- **S&H im Takt:** Der Lock geht nie zurück über den Wrap. Ist der Kern knapp voraus und schon gewickelt
  (Takt mehr als 0,75 Zyklen vor der Kernphase), bleibt die Phase stehen, bis der Takt selbst wickelt (`gm_lock01` in
  `gm_sync.h`, `jp6_bs_lfo_lock`, `mksultra_lfo_lock`). So springt S&H mit SYNC genau einmal je Notenwert. Ein Kern,
  der hinterherläuft, wird wie bisher über den Wrap gezogen (+1).
- **Figur nur auf HOME, SEQ und ARP**, auf einem festen Platz unten rechts (x 180–239, y 100–152, bis 60 × 53 Pixel).
  HOME: das Oszilloskop endet davor (x < 176); SEQ: nur bis 43 Schritte (ab Schritt 44 reicht die dritte Reihe in den
  Platz); ARP: nur bis 19 Balken (oder ARP aus). Reicht der Inhalt hinein, bleibt die Figur weg: sie verdeckt nie etwas.
  Auf den Seiten mit Bild (Grafik-Kopf, ADR 0055) gibt es keine Figur mehr.
- **Bewegung:** im Takt, sobald etwas spielt (wie ADR 0063), und zusätzlich, solange Tasten gehalten werden
  (bis 1,5 s danach): bei laufendem Takt aus `clk_ticks`, gestoppt aus der Zeit im Tempo.

## Folgen

- Die Figur steht nicht mehr über den Bildern; HOME verliert rechts 64 Pixel Oszilloskop.
- MONO-101-Anleitungen nennen S&H statt RAND; MKS Ultra zeigt Wellennamen.
- Der Lock-Schutz gilt für alle Wellen; bei Dreieck und Co. ist er nicht hörbar (die Phase steht höchstens bis zum
  nächsten Wrap um weniger als einen Block voraus).

## Verlauf

- 2026-12-02: angenommen; SH101 0.2.1, JXSH 0.1.9, JP6 0.1.9, MKSULTRA 0.2.3.
- 2026-12-02: ausgeliefert ohne Update-Nachweis und ohne check.sh nach dem letzten Build (Wunsch des Nutzers, schneller); make test und die Emulator-Sicht der Seiten liefen vorher.
