# DRUM-808 + MONO-101

Im Display heißen die Bereiche `BEAT` und `BASS`.

Diese Firmware macht aus dem M-VAVE FM-1 eine kleine Groovebox mit zwei Bereichen im selben Tempo, bedient wie in FM1-Electro:

- **BEAT** (Taste FX): der Drum-Computer von DRUM-808 mit **10 Instrumenten**: Bass Drum, Snare, Rim Shot, Hand Clap, Cowbell, Cymbal, Open und Closed Hat, tiefes und hohes Tom.
- **BASS** (Taste LFO): der Mono-Synth MONO-101 mit Step-Sequencer wie beim Original und Arpeggiator.

Dazu eine Distortion als Send (TUBE, OD, DIST, RAT), Delay und Hall. Kern 0 rechnet den Mono-Synth mit Bass Drum, Snare und Clap und die Punch-ins, Kern 1 die übrigen Drums und die Effekte. Fassung 0.1.7-alpha.

Dazu fünf Punch-in-Effekte wie in DRUM-808: STUTTER, REPEAT, DELAY, BITCRUSH und PHASER. Es klingt **immer nur ein Punch-in zur Zeit**, REPEAT kann zusätzlich laufen.

## Überblick der Bedienung

| Bedienelement | BEAT | BASS |
|---|---|---|
| FX / LFO | BEAT / BASS; noch einmal: nächste Regler-Seite | |
| PLAY | Start / Stop (beide Bereiche) | |
| KNOB 1–4 | LEVEL und Regler des Instruments; FX blättert: SENDS, DIST, DELAY, REVERB | die Regler der Seite (LFO blättert) |
| PRESETS | Kit (TR-808, ELECTRO, MIAMI, KRAFT, INIT KIT) | Sound (INIT, dann 14 Werkssounds) |
| SELECT | Pattern-Platz A–D | Pattern-Platz der Drums A–D |
| ALGORITHM | Tempo; GLO + ALGORITHM Länge; EDIT + ALGORITHM Swing | Tempo |
| Tasten | schwarz 1–10 Instrument, weiß 1–16 Steps | spielen den Synth |
| REC | Live-Aufnahme ins Pattern | Step-Aufnahme |
| SEQ | Fill (halten: jeden Takt) | Sequencer an/aus |
| ARP | gehalten: Generator | Arpeggiator an/aus |
| OCT − / OCT + | Step-Seite / Vorschau | Oktave |
| HOME | Plätze A–D, Pegel und Sends der Drums; schwarze Tasten 5, 8–11: Punch-ins | |
| SAVE | alles speichern | |

Links drehen ist weniger, rechts mehr; ein Regler startet am aktuellen Wert. Was passiert, steht kurz unten im Display.

## BEAT

Wie DRUM-808 (dort ausführlich), mit diesen Unterschieden:

- Die **schwarzen Tasten 1–10** sind die zehn Instrumente: BD, SD, RS, CP, CB, CY, OH, CH, LT, HT. Die 11. schwarze Taste ist die Akzent-Zeile.
- Ohne Congas, Laser Gun, Claves und Maracas, weil Kern 1 sonst zu voll wäre.

Kurz:
- **Weiße Tasten 1–16:** Steps des gewählten Instruments setzen oder löschen.
- **EDIT + weiß:** Akzent. **GLO + weiß:** 32tel-Roll.
- **EDIT + schwarz:** Instrument löschen. **GLO + schwarz:** stumm.
- **GLO tippen:** Mute-Modus.
- **Step halten:** PRESETS Durchläufe (1:1 … 4:4), ALGORITHM Wahrscheinlichkeit, KNOB 2 Velocity.
- **SELECT:** Platz A–D, am Ende des Patterns. **HOME:** die Plätze groß; einen halten und weitere drücken: Kette.
- **SEQ:** Fill im nächsten Takt. GLO + SEQ automatisch alle 8/16/32 Takte, EDIT + SEQ Fill bearbeiten.
- **ARP halten:** Generator. KNOB 1 Stil, KNOB 2 Stärke, KNOB 3 Kick behalten. Weiße Taste 1 zweimal: Variation, 2 zweimal: neu (ein langes Pattern behält seine Länge, der neue Takt wiederholt sich), 16 zweimal: leeres Pattern (in HOME: leerer Start mit INIT KIT).
- **REC:** Live-Aufnahme, gespielte Instrumente landen auf dem nächsten Sechzehntel. EDIT + REC: Pattern löschen.

## Punch-in-Effekte

Wie in DRUM-808: In **HOME** die schwarze Taste halten. Solange sie gehalten wird, klingt der Effekt; loslassen beendet ihn. Solange einer gehalten wird, stellen die **weißen Tasten 1–6** seinen Wert ein.

**Ein Punch-in zur Zeit:** Wer einen zweiten drückt, ersetzt den ersten (damit beide Rechenkerne Luft behalten). REPEAT läuft im Sequencer und kann zu einem anderen dazukommen.

| Taste | Effekt | weiße Tasten |
|---|---|---|
| 5 | STUTTER: die Summe im Notenwert zerhackt | 1–6: 1/4 1/8 1/8T 1/16 1/16T 1/32 |
| 8 | REPEAT: ein Step des Takts wiederholt sich jedes Sechzehntel | 1–16: der Step (erst damit beginnt es) |
| 9 | DELAY: Dub-Echo, losgelassen klingt es aus | 1–6: 1/4 1/8 1/8T 1/16 1/16T 1/32 |
| 10 | BITCRUSH: weniger Bits und Rate | 1–6: 12 10 8 6 5 4 Bit |
| 11 | PHASER: Sweep je Länge | 1–6: 1/4 1/2 1 2 4 8 Takte |

Die Tasten 6 und 7 (REVERB THROW, TAPE STOP in DRUM-808) sind hier frei.

## BASS

**LFO** wählt BASS; LFO noch einmal blättert die Seiten:

| Seite | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| FILTER | CUTOFF | RESO | ENV | KYBD |
| ENVELOPE | ATTACK | DECAY | SUSTAIN | RELEASE |
| OSC | PULSE | SAW | SUB | NOISE |
| MOD | RATE | MOD | VCF MOD | WAVE |
| MOD 2 | SYNC | INVERT | KEY TRIG | SNAP |
| PERFORM | DRIVE | GLIDE | VCA (GATE/ENV) | VOLUME |
| FX | DLY SEND | REV SEND | DST SEND | LEVEL |
| ARP | ARP | MODE | RATE | OCT |

**LFO SYNC** (Seite MOD 2): Mit SYNC an zeigt RATE Notenwerte von 1/16T bis 16 Takte, und der LFO läuft im Tempo und phasengleich zum Takt. WAVE: TRI, SQR, S&H (Sample & Hold), NOISE; mit SYNC springt S&H genau einmal je Notenwert.

- **Tasten** spielen den Synth (einstimmig), **OCT − / OCT +** die Oktave (−3 bis +3).
- **PRESETS:** INIT, dann die Werkssounds SAW BASS, SUB BASS, ACID, PULSE BASS, SQUELCH, LEAD, PWM LEAD, WHISTLE, PLUCK, BLIP, AUTO TRIG, NOISE HAT, SIREN, RANDOM.
- **Step-Aufnahme wie beim Original:** REC, dann ist jede Taste ein Step. Eine Taste, die gedrückt wird, während die vorige noch gehalten ist, wird gebunden. Die letzte Taste der Klaviatur ist eine Pause. GLO + Taste macht die Note davor einen Step länger. REC beendet die Aufnahme, die Folge spielt dann. Wer REC und noch einmal REC drückt, ohne eine Taste zu spielen, behält die alte Folge; **EDIT + REC** löscht sie.
- **SEQ:** Sequencer an/aus. Läuft er, transponieren die Tasten die Folge.
- **ARP:** Arpeggiator an/aus; Einstellungen auf der Seite ARP.

## Effekte

- **Distortion als Send:** DST SEND je Bereich (BEAT: Seite SENDS, BASS: Seite FX). MODE, DRIVE, TONE und LEVEL auf der Seite DIST von BEAT.
- **Delay und Hall:** die Sends je Bereich; TIME, FEEDBACK usw. auf den Seiten DELAY und REVERB von BEAT. Ab Werk ist beides zu. Delay höchstens 0,6 s.

## Speichern

- **Speicher je Firmware:** Diese Firmware hat ihren eigenen Speicherbereich. Wer mit dem Web-Installer zwischen den Firmwares wechselt, findet beim Zurückkommen alles wieder. Beim ersten Start dieser Fassung werden die Stände der vorigen Fassung übernommen.
- **MEMORY FULL** beim Einschalten: Alle Speicherbereiche sind belegt. **OCT −/+** wählt eine andere Firmware, deren Daten frei werden dürfen, **SAVE** zweimal gibt sie frei (sie startet danach leer). **HOME** startet ohne Speichern.
- **SAVE:** alles speichern: die Pattern-Plätze mit allen Step-Werten, Fills, Kit, Synth-Sound, Folge des Synths, Tempo und Effekte.
- Von selbst wird 2 s nach einer Änderung gespeichert, wenn gestoppt ist.

## MIDI

Kanal 1 spielt die Drums (Noten 36 BD, 37 RS, 38 SD, 39 CP, 41 LT, 42 CH, 43 HT, 46 OH, 49 CY, 56 CB), Kanal 2 den Synth. Eine ankommende MIDI-Clock bestimmt Tempo und Start/Stop.

## Tipps

- **Batterie:** Die kleine Batterie in der Kopfzeile zwischen Tempo und PLAY zeigt den Ladestand in 3 Strichen; beim Laden ist sie grün und läuft durch, leer blinkt sie rot. HOME zeigt unten rechts den Rohwert („BAT …“) zum Einstellen der Grenzen am Gerät.
- **Animation:** Beim Einschalten fährt der Radfahrer einmal groß (jede Taste überspringt ihn); danach klein nur unter dem Raster (BEAT), in HOME und in BASS auf der Seite ARP, jeweils in einem freien Feld (er verdeckt nichts). Er tritt im Takt, solange etwas spielt (Transport, Arp, Folge oder gehaltene Tasten); still steht er. **EDIT + OCT+** (in BEAT oder HOME) schaltet die Animation ein/aus (gespeichert).
- Diese Firmware teilt sich die Kennung FM-1_91 mit DRUM-808. Jede erkennt ihre gespeicherten Daten an einer eigenen Speicherkennung.
- Der Synth rechnet sein Filter hier 2× statt 4× überabgetastet, damit beide Bereiche Platz haben. Der Klang weicht dabei leicht von MONO-101 solo ab, am meisten bei hoher Resonanz.
- Rettung: **OCT −** beim Einschalten halten startet nur den Update-Modus (kein Klang), um eine Firmware neu aufzuspielen.
