# FM1-Electro: fertige Firmware zum Ausprobieren

**Aufspielen ohne Terminal, ohne dass Presets gelöscht werden:** [Web-Installer](https://robtron-byte.github.io/FM1-Electro-one/) in Chrome oder Edge öffnen, FM-1 per USB anschließen, „Verbinden“, Firmware wählen, „Installieren“. Dort stehen die Pakete dieses Ordners mit Version im Namen (`NAME-X.Y.Z-alpha.fwsc`); `FM1_ELECTRO.fwsc` aus dem alten SDK-Build fehlt (kein Update-Lader darin).

## Neu: `FM1_ELECTRO-0.5.7-alpha.fwsc` (eigene Plattform, Version 0.5.7-alpha, 29.11.2026)

Version im Dateinamen und unten rechts auf der Seite OPTIONS (HOME halten + SAVE), Kennung `FM-1_965`. Neu in 0.5.7-alpha:
- **Live-Aufnahme nach RK-008 (N31, ADR 0058):** Jeder Synth-Bereich hat eine Schleife, taktgleich mit den Drums. REC nimmt sofort auf (der Groove startet, wenn er stand), REC zweimal = ein Takt Einzählen. Die erste Aufnahme legt die Länge in ganzen Takten fest (bis 16). Danach Overdub auf 1/16, Noten so lang wie gehalten. REC übernimmt, PLAY verwirft den Durchgang. REC 1 s halten = neue Aufnahme, EDIT + REC leert, GLO + ALGORITHM ändert die Länge. Ersetzt die Aufnahme in Steps (N6/N16); der Modus SH-101-Step heißt jetzt `MONO STEP` und bleibt, wie er war.
- **JP-6 ohne eigene Verzerrung (N32, ADR 0057):** Verzerrung nur noch über den Distortion-Send. Dort steht TUBE zuerst (OFF, TUBE, OD, DIST, RAT), Startwert TUBE; gespeicherte Sets behalten ihren Typ.
- **Version für den Web-Installer (P19, ADR 0060):** Der Installer zeigt nach „Verbinden“ die installierte Version.
- **Speicher (ADR 0059):** FM1-Electro schreibt nur in seinen eigenen Bereich (0x97000–0x9EFFF) und das Update-Fenster, nie in den Bereich der anderen Firmwares. Im Emulator belegt, im Flash-Treiber gesperrt. Gespeichert wird als Version 31 (mit den Schleifen); Grooves aus 0.5.6 laden, ältere Firmware liest den neuen Stand nicht.
- **Neutrale Namen im Display:** Engines POLY-8P und JUPI-6, Kits 808 und POCKET.
- Geprüft: `make test` (mit `host/live_test.c`), `make -C bausteine test`, Hardware-Prüfung im Emulator (`check.sh`, auch mit einer Schleifen-Aufnahme). Last im Emulator (Messbau mit Lastanzeige, Groove ROTHER aus dem Generator): 41 %; mit Hall, Delay und allen vier Distortion-Sends fast voll (OD) und einer Schleifen-Aufnahme in STRINGS: 47 %. Gerät: RAM 74 768 von 98 304 Byte.

Aus 0.5.6-alpha (21.11.2026): Build auf der eigenen Plattform ohne SDK von FM1 Open (ADR 0021): zwei Kerne, Audio-Code im SRAM, STRINGS mit 3 Stimmen.
- **JX-8P statt MKS-50 (Y9, ADR 0039):** Die Synth-Engine von RHYTHM, STRINGS und BASS ist jetzt der JX-8P aus fm1-synths (zwei DCOs, X-MOD und Sync, zwei ADSR, Chorus). In PRESETS die 64 Werkstöne des JX-8P nach Bereichen und INIT RHY / INIT STR / INIT BASS; die JP-6-Sounds bleiben. Seiten und Editor folgen dem JX-8P-Panel (DC1 DC2 MIX VCF VCA EN1 EN2 LFO KEY FX). Startsounds: SYNC PLUK, HI STRINGS, SYNTH BASS.
- **Entfallen:** die MKS-50-Werkstöne und die eigenen MKS-Zusatzsounds (PLAIN …, INIT+ aus 0.5.4).
- **Speicher:** Grooves aus älteren Versionen laden; ein MKS-50-Sound darin wird zum Startsound des Bereichs. Eigene MKS-Sounds (GLO + SAVE) gelten als leer. Gespeichert wird als Version 29; ältere Firmware (0.5.5 und davor) liest diesen Stand nicht.
- Geprüft: `make test` (beide Engines), Hardware-Prüfung im Emulator, Last im Emulator mit vollem Groove etwas niedriger als mit dem MKS-50 (PEAK 66 % statt 71 %), ein mit 0.5.5-alpha gespeicherter Groove lädt.

Aus 0.5.5-alpha:
- **Fehler behoben: gegriffene Akkorde in STRINGS live aufnehmen (S19).** Bisher blieb von mehreren gleichzeitig gedrückten Tasten nur der zuletzt gedrückte Ton im Pattern. Jetzt werden Tasten, die zusammen im selben Step liegen, als Akkord gespeichert: MAJ, MIN, 7TH, m7, m7b5, SUS2, SUS4 oder 5+8, mit der Umkehrung nach dem gespielten Basston (C-E-G = MAJ, E-G-C = MAJ in der 1. Umkehrung). Zwei Töne werden zum nächstliegenden Akkord ergänzt (C + E = MAJ). Passt nichts, bleibt der tiefste Ton. Das gilt, solange kein Akkord gewählt ist (GLO + weiße Taste 1 = SINGLE NOTES); mit gewähltem Akkord (GLO + Taste 2–9) bleibt es wie bisher. BASS bleibt einstimmig.
- **Mitbehoben:** Unter Transpose live aufgenommene Noten behielten ihre Länge nicht.

Aus 0.5.4-alpha:
- **Neue Aufnahme per REC halten (N28):** REC eine Sekunde halten löscht das Pattern des Bereichs und nimmt neu auf; kurz REC bleibt Overdub, EDIT + REC löscht nur.
- **TRANSPOSE für alle (N27):** GLO + SEQ, dann Taste verschiebt den Bereich (C4 = 0), EDIT + Taste RHYTHM, STRINGS und BASS zusammen (Drums nie). Der Wert steht oben rechts (z. B. T+3), bleibt beim Ausschalten und wird gespeichert (Speicherversion 28; ältere Stände laden mit 0).
- **BASS nur Einzeltöne (N26):** kein Akkord aus dem Sound oder GLO + Taste; alte Akkord-Steps klingen als Grundton.
- **INIT+-Sounds (N29):** INIT RHY+ (Pluck mit Chorus, etwas Delay), INIT STR+ (Fläche, weicher Einsatz, Chorus, Hall), INIT BASS+ (mono, 4', Filterhüllkurve); in PRESETS gleich nach den eigenen Sounds.
- **Stand bleibt beim Firmware-Update (N30):** fragt der Installer ein Update an, speichert FM1-Electro vorher alles wie SAVE („SAVING BEFORE UPDATE“).
- Intern: Start- und Generator-Code liegt jetzt im Flash, damit der Audio-Code wieder in den schnellen Speicher passt (P11).
- Geprüft: `make test`, Hardware-Prüfung im Emulator, ein mit 0.5.3-alpha gespeicherter Groove lädt im Emulator richtig. N30 (Update aus dem Installer) lässt sich im Emulator nicht nachstellen.

Aus 0.5.3-alpha:
- **Fehler behoben: externe MIDI-Clock lief unruhig, Tempo schwankte um 2–3 BPM (S18).** Die Steps feuerten nur am Anfang eines Audioblocks (alle 5,8 ms), und das Tempo kam aus einem einzigen Step-Abstand. Jetzt folgt ein Schwungrad der Clock (ADR 0036): Die Steps kommen framegenau und gleichmäßig, das Tempo bleibt stehen und ändert sich erst bei mehr als 0,2 BPM Abweichung. Einen Tempowechsel am Sender übernimmt es in 1–2 Takten. In der Simulation mit bis zu 20 ms Verzögerung pro Tick: vorher Tempo 108–136 BPM und Steps bis 15 ms daneben, jetzt ein fester Wert und Steps innerhalb von 1,3 ms. Mit interner Clock ist alles unverändert.

Aus dem 52. Build:
- **BEAT: ein Kit für alle Patterns (B18):** Drum-Regler und Kitwechsel gelten für A–D zugleich und werden so gespeichert. Ein neuer Groove (Generator) für den spielenden Platz in einem anderen Kit stellt alle Plätze um. Ältere Grooves mit verschiedenen Kits übernehmen beim Laden das Kit des spielenden Platzes. RHYTHM, STRINGS, BASS behalten einen Sound pro Platz.

Aus dem 51. Build:
- **BEAT: Zählzeiten sichtbar (U13):** leere Steps 1, 5, 9, 13 leuchten gedimmt.
- **OCT − / OCT + (U14):** dunkel in der Grundoktave des Bereichs; eine Oktave tiefer (höher) leuchtet OCT − (OCT +) gedimmt, zwei und mehr voll, am Ende blinkt sie.

Aus dem 50. Build:
- **Live-Aufnahme STRINGS (und BASS) beginnt mit der ersten Taste (S17):** REC drücken, dann wartet die Aufnahme; der Takt der ersten Taste wird Takt 1 (leere Takte davor kommen nicht ins Pattern). Ein Takt bleibt ein Takt, auch wenn die letzte Note etwas über den Taktstrich gehalten wird.
- **Init-Sounds (Y7):** am Ende der Sound-Liste jedes Bereichs (PRESETS ganz nach rechts): INIT RHY / INIT STR / INIT BASS (MKS-50) und INIT RHY 6 / INIT STR 6 / INIT BASS6 (JP-6): ein Sägezahn, Filter offen, keine Modulation. INIT BASS spielt eine Oktave höher (gut hörbar, über der Bassdrum). BEAT: EDIT + PRESETS setzt das Kit auf den Werksklang.

Aus dem 49. Build:
- **Pattern-Ketten in HOME (S16):** einen Platz halten (z. B. BEAT A) und einen anderen derselben Bank drücken (B): A und B laufen nacheinander, jedes einen ganzen Durchlauf. Weitere Drücke hängen an, bis 4 Plätze, auch mehrfach (A gehalten, B, B → A>B>B). Ist der Platz leer, wird der gehaltene dorthin kopiert („A COPIED TO B, CHAIN A>B“) und gleich gespielt. In HOME steht die Kette neben dem Bereich (spielender Platz hell), die Tasten der Kette leuchten gedimmt, die spielende voll. Ein einfacher Druck auf einen Platz löst die Kette auf. SAVE speichert die Ketten (Speicherversion 27; ältere Grooves laden ohne Kette).

Aus dem 48. Build:
- **RHYTHM nimmt nicht mehr ungewollt Akkorde auf (Y6):** Stab-Sounds mit Akkordspeicher (HOUSE STAB, ELEC STAB, GATE CHORD, 4THS STAB, POWER 5+8, ORCH HIT …) setzen den Akkord der Spur; der blieb bisher auch nach dem Wechsel auf einen anderen Sound hängen. Jetzt endet er mit dem nächsten Sound ohne Akkord. Abschalten von Hand: GLO halten + weiße Taste 1 („SINGLE NOTES“); Tasten 2–9 wählen einen Akkord, wie in STRINGS (GLO zeigt die Tafel CHORD).

Aus dem 47. Build:
- **Fills über den ganzen Takt:** neue Grooves bekommen Fills, die sich über den ganzen Takt aufbauen (vier Arten). Schon gespeicherte Fills bleiben; einen neuen bekommst du mit einem neuen Groove.
- **SEQ spielt den Fill auch in HOME,** immer im Takt nach dem aktuellen („FILL IN THE NEXT BAR“).
- **Fehler behoben:** Ein kurzer SEQ-Druck galt oft als „gehalten“ und der Fill wurde gleich wieder abgebrochen; dieselbe Ursache ließ die Hervorhebung beim Drehen kurz ausfallen.

Aus dem 46. Build:
- **PLAY leuchtet grün (N4):** solange der Groove läuft, grün, in der zweiten Hälfte jedes Viertels dunkel; gestoppt weiß gedimmt. (Die grüne LED gefunden in der Firmware Elixir.)

Aus dem 45. Build:
- **Eigenen Sound speichern mit GLO + SAVE:** In RHYTHM, STRINGS oder BASS den Sound mit den Reglern verändern, dann GLO halten + SAVE: Platz wählen (PRESETS), Name (KNOB 1 Stelle, KNOB 2 Buchstabe), SAVE speichert („SOUND SAVED AS U01“). Wiederfinden: PRESETS links vom ersten Werks-Sound oder GLO + PRESETS (nur eigene). SAVE allein speichert weiter den Groove. Im Emulator mit Neustart geprüft.

Aus dem 44. Build:
- **Beat länger (S13):** GLO + ALGORITHM von 1 auf 2 Takte übernimmt das bisherige Pattern in den neuen Takt (wenn der leer ist), mit Akzenten, Rolls und Step-Einstellungen.
- **Fehler behoben (S14):** Beat kürzer machen beim Spielen brachte ihn aus dem Takt; jetzt behält der Playhead seinen Platz im Takt (auch in den Synth-Bereichen).

Aus dem 43. Build:
- **Debug-Anzeigen aus:** keine Last-% oben, keine Last- und Taktzeilen unten in OPTIONS, kein Takttest beim Start (Schalter `EL_DEBUG_PANEL`, bei Bedarf wieder an).

Aus dem 42. Build:
- **Akzente im Lauflicht nur in der Akzent-Zeile:** Mit der 11. schwarzen Taste (Akzent-Zeile) gewählt zeigt das Lauflicht die Akzente voll; bei BD, SD usw. wieder nur die Schläge des Instruments (keine gedimmten Akzente mehr). STEP-Modus der Synths wie vor dem 39. Build.

Aus dem 41. Build:
- **BASS-Live-Aufnahme wie STRINGS (N16):** REC auf ein leeres BASS-Pattern: der Notenanfang rastet auf die nächste 1/16, die Note klingt so lange wie gehalten. Nach REC wird auf 1 oder 2 Takte gekürzt; läuft die Aufnahme über 2 Takte, rastet sie auf 1/8 um und wächst bis 4 Takte. BASS-Längen (GLO + ALGORITHM) nur 1, 2, 4, 8 Takte.

Aus dem 40. Build:
- **Hervorhebung beim Drehen flackert nicht mehr:** keine Öffnungsanimation mehr; die Fläche steht sofort und bleibt ruhig, solange gedreht wird, und geht 0,5 s nach dem letzten Schritt (im Emulator Bild für Bild geprüft).

Aus dem 39. Build (deine Feedback-Liste):
- **Speichern ohne Hänger:** Die nächste Kopie wird schon beim Einschalten gelöscht; SAVE beim Spielen braucht kein Löschen mehr (erst ein zweites SAVE ohne Stopp dazwischen löscht wieder).
- **Arpeggiator in STRINGS:** Mit ARP an spielt jeder STRINGS-Step seinen Akkord als Arpeggio (so lange der Step klingt); gehaltene Tasten haben Vorrang.
- **Akzente in der Lauflicht-Leiste:** BEAT: ein Step mit Akzent ohne Schlag leuchtet gedimmt. STEP-Modus: akzentuierte Steps voll, andere gedimmt.
- **Hervorhebung beim Drehen:** öffnet sich einmal am Anfang, bleibt beim Weiterdrehen ruhig stehen, Schrift mit Abstand zum Rand, Wert in gleicher Größe.
- **STRINGS-Längen:** nur 1, 2, 4, 8 … Takte (GLO + ALGORITHM verdoppelt/halbiert; Live-Aufnahmen runden auf).
- **Akkordwahl:** GLO gehalten in STRINGS zeigt die Tafel CHORD mit den 9 Möglichkeiten und den Tönen des aktiven Akkords; die Tasten 1–9 leuchten gedimmt, die aktive voll.
- **Eigene Sounds:** Im Editor (EDIT tippen) SAVE, Platz wählen, SAVE: dann steht „U01 …“ links vom ersten Werks-Sound. Solange keiner gespeichert ist, sagt PRESETS dort, wie es geht.

Emulator (neue Firmware mit einem Speicherstand des 36. Builds): Groove lädt, PEAK 58 %, MAX 72 %; eigener Sound gespeichert und in PRESETS gefunden.

Aus dem 38. Build:
- **Hi-Hats (B16):** Open und Closed Hat auf demselben Step: eine kurze Open Hat (90 ms) wie bei der 808, statt dass die Closed Hat sie sofort abwürgt.
- **Drum-Vorschau (N2):** OCT+ in BEAT schaltet sie an/aus (OCT+ gedimmt = aus). Aus: die Instrumenten-Taste wählt nur, bei REC wird ohne Ton aufgenommen. OCT− blättert die Step-Seiten 1–16 / 17–32.
- **Leerer Start (S11):** HOME, ARP halten + 16. weiße Taste zweimal: alles leer, Zufalls-Kit und -Sounds. Erst SAVE macht es dauerhaft.
- **STRINGS länger als 4 Takte (N7):** Läuft eine Live-Aufnahme über 4 Takte hinaus, rasten ihre Noten auf Viertel und sie wächst bis 8 Takte.
- **Gedrehter Wert (N3, U7):** Die Amber-Fläche springt kurz auf, der Wert ist eine Größe größer und geht nach 0,5 s zurück. Im STEP-Modus zeigen KNOB 1–4 jetzt die Werte des Steps (Note, Oktave, Akkord/Akzent, Umkehrung/Tie).
- **Live-Effekte (N10):** In HOME bekommt jeder gehaltene Effekt eine Kachel mit kleiner Animation.
- **PLAY (N4):** gedimmt bei Stopp (die LEDs können keine Farbe).

Emulator: ein Groove des 36. Builds lädt und spielt; PEAK 58 %, MAX 72 %.

Aus dem 37. Build:
- **Speicher (B12):** Tom und Conga sind ganz entfernt, ~3,1 KB RAM frei. Deine gespeicherten Grooves werden beim Start umgerechnet (Speicherversion 26; im Emulator mit einem Stand des 36. Builds geprüft). Nach dem Start einmal SAVE, dann ist der neue Stand gespeichert.
- **Kits merken sich deine Einstellungen (N1):** Kit wechseln und zurück bringt dein eingestelltes Kit. EDIT + PRESETS holt den Werksklang des Kits zurück.
- **Fill-ins (N12):** In BEAT spielt SEQ tippen im nächsten Takt den Fill, SEQ halten wiederholt ihn. GLO + SEQ: automatisch alle 8 / 16 / 32 Takte (Countdown unten), noch mal: AUS. EDIT + SEQ: Fill bearbeiten (Step-Tasten 1–16, EDIT = Akzent, GLO = Roll), EDIT + SEQ: fertig. Neue Grooves bringen einen Fill mit.
- **Mute-Modus (N13):** GLO kurz tippen in BEAT, dann schalten die Instrumenten-Tasten stumm/laut. Tasten: voll = spielt, gedimmt = nichts aufgenommen, blinkend = stumm. GLO noch mal tippen: aus.
- **STRINGS-Live-Aufnahme (N6, S8):** Auf ein leeres Pattern: der Notenanfang rastet auf die nächste Achtel, die Note klingt so lange wie gehalten. Nach REC wird das Pattern auf die genutzten ganzen Takte gekürzt (1–4).
- **EDIT kurz tippen (N8):** öffnet den Editor des Bereichs, noch mal tippen: zurück. Im Editor blättern SELECT und ALGORITHM im Kreis (N9).
- **Pattern-Länge (N11):** GLO + ALGORITHM ändert in ganzen Takten, die Taktzahl steht groß im Display. Einzelne Steps nur im STEP-Modus der Synths.
- **REC gedimmt (N5),** solange nichts aufgenommen wird.

Emulator (Groove ROTHER, Zufalls-Kit und -Sounds): PEAK 65 %, MAX 67 %.

Aus dem 36. Build:
- **Gedrehter Wert** (U3): Name und Wert stehen 0,5 s auf einer Amber-Fläche, dunkle Schrift.

Aus dem 35. Build:
- **Gedrehter Wert hervorgehoben** (U3): Der Regler, den du gerade drehst, bekommt unten einen Rahmen in Amber, Name und Wert leuchten 1 s in Amber.
- **Leise Releases enden früher** (P10): Abgeklungene MKS-50-Stimmen werden schneller frei, besonders bei vollen STRINGS-Akkorden. Bitte auf Knackser achten.

Aus dem 34. Build:
- **Zweiter Takttest:** OPTIONS zeigt unten `ADD … IND …/US`. ADD = abhängige Additionen (Gerät bisher 335), IND = vier unabhängige Ketten. IND etwa doppelt so hoch wie ADD: der Chip macht zwei Additionen pro Takt, läuft also nur mit ~165 MHz (dann lohnt 320 MHz). IND etwa gleich ADD: eine pro Takt, er läuft schon mit ~335 MHz. Bitte fotografieren.
- **Velocity-Sperre** (Drum-Step halten, KNOB 2) startet bei der gespielten Stufe (Akzent 7, normal 5), links leiser.

Aus dem 33. Build:
- **Takt-Messung:** OPTIONS zeigt unten `ADDS …/US`, gemessene Additionen pro Mikrosekunde (der Chip schafft zwei pro Takt). Etwa 490 ≙ 240 MHz, 650 ≙ 320 MHz, 730 ≙ 360 MHz. Bitte fotografieren.

Aus dem 32. Build:
- **Display schneller und ohne halbe Bilder:** 30 MHz statt 20, und ein Bild wird in einem Zug gezeichnet (vorher in 4-ms-Häppchen, dazwischen sah man halb neue Bilder).
- **Akzent ohne Tastenkombination:** In BEAT wählt die 11. schwarze Taste (nach den zehn Instrumenten) die Akzent-Zeile, dann setzen die Step-Tasten Akzente. Eine Instrumenten-Taste schaltet zurück. EDIT + Step geht weiter.
- **Erster Start ohne Speicherstand:** alle Plätze leer, ein zufälliges Kit und je Bereich ein zufälliger Werks-Sound.

Aus dem 31. Build:
- **Aus dem zweiten Chat (ADR 0031):** OPTIONS → **COMP MIX** (100…0 %, Parallel-Kompression; CLUB setzt 70 %). Ist der Verzerrungstyp OFF, sind die Send-Regler (HOME + EDIT) gesperrt und zeigen „OFF“.

Aus dem 30. Build:
- **Aus dem zweiten Chat (ADR 0030): Verzerrung ohne Phasenauslöschung.** Der Verzerrungs-Send kommt jetzt zeitgleich zum Original zurück (vorher 0,5 ms später: Kammfilter bei wenig Drive und bei TUBE). Der ganze Mix kommt dafür 0,5 ms später, untereinander ändert sich nichts.

Aus dem 29. Build:
- **Takt-Anzeige:** OPTIONS (HOME + SAVE) zeigt unten neben LATE den Takt, wie der Chip ihn meldet: `PLL…` (PLL in MHz), `S…=…` (Taktquelle und Systemtakt in MHz). Bitte fotografieren: Daraus folgt, ob wir auf 320 MHz gehen können oder schon höher laufen.

Aus dem 28. Build:
- **Aus dem zweiten Chat (ADR 0028): Drum-Locks pro Step.** BEAT-Step halten: **KNOB 1 = Tonhöhe** (−12…+12 Halbtöne), **KNOB 2 = Velocity**. Tom und Conga sind aus der Bedienung genommen; die zehn Instrumente liegen auf den ersten zehn schwarzen Tasten.
- **Master-Kompressor CLUB** (27. Build, ADR 0029): OPTIONS → COMP RATIO ganz nach rechts auf **CLUB**: 4:1, schneller Attack (der Anschlag kommt durch), Release passt sich an (Schläge lassen schnell los, der Teppich langsam, kein Pumpen), 30 % unkomprimiert parallel für Punch. Schwelle und Make-up wie eingestellt. Zum Vergleich am PC: `make comp-ab`.
- **Aus dem zweiten Chat (26. Build):** In PRESETS stehen die eigenen (User-)Sounds vor den Werks-Sounds, GLO + PRESETS blättert nur durch sie (ADR 0026). 23 neue eigene Sounds hinter den Werks-Sounds; STRINGS-Schritte auch 4 und 8 Takte, Generator-Stil LONG; eine Live-Aufnahme auf ein leeres STRINGS-Pattern läuft in Achteln (ADR 0027). Beide ADRs sind „vorgeschlagen“, bis du die Sounds gehört hast.
- **JP-6-Sounds sparsamer** (25. Build, bitgleich): Oszillator und Filter ohne Funktionsaufruf pro Sample. Emulator: JP6 STRNG STRINGS 40 → 35 %.

**Wichtig:** Die Dateien des 20.–23. Builds waren versehentlich noch der 19. Build (das Linken scheiterte unbemerkt an einer fehlenden Bibliotheksfunktion). Der 24. Build enthält alles, was für 20–23 beschrieben ist.

Neu im 23. Build:
- **Step-Aufnahme (REC 101): Pause mit der letzten Taste der Tastatur** statt EDIT + Taste.
- **Der Wert, an dem du drehst** (KNOB 1–4), ist im Display hinterlegt, sein Name hell, solange gedreht wird.

Aus dem 20.–22. Build:
- **Varianz und Wahrscheinlichkeit pro Step** (ADR 0025): Step-Taste halten: **PRESETS** stellt die Varianz ein (`1:1`, `1:2`, `2:2`, `1:4` … `4:4`), **ALGORITHM** die Wahrscheinlichkeit (100 % … 10 %, links seltener); beides kombinierbar. Nach einer Viertelsekunde zeigt das Display groß den Wert des zuletzt gedrehten Reglers.

Aus dem 18./19. Build:
- **Master sparsamer** (19. Build, bitgleich): Zustände während der Schleife in lokalen Variablen. Emulator mit DARK STR: PEAK 70 → 63 %.
- **SAVE ohne Aussetzer:** Der Speicherplatz für das nächste Speichern wird gelöscht, während der Groove kurz stillsteht (1,5 s nach dem Einschalten bzw. nach STOP). SAVE während des Spielens schreibt dann nur noch und unterbricht den Ton nicht mehr. Nur ein zweites SAVE ohne STOP dazwischen hat wieder die kurze Lücke.
- **Display flüssiger:** Das Display wird mit 20 statt 12 MHz angesteuert (ein ganzes Bild ~46 statt ~77 ms).

Aus dem 17. Build (alles bitgleicher Klang):
- **Synths sparsamer:** Die Rechenfunktionen (exp2, log2, Wurzel) riefen bei jeder Umwandlung ein langsames Kopierprogramm im Flash auf; die Hüllkurven-Zeiten werden pro Stimme gemerkt. Emulator: DARK STR STRINGS 45 → 39 %, Kern 1 81 → 68 %; JX STRINGS 38 → 32 %. Master, RHYTHM und BASS profitieren auch.
- **Hall, Delay, Gated Reverb sparsamer:** jeder Effekt in eigener Schleife, ohne Funktionsaufrufe pro Sample. Emulator: FX 18 → 15 %.
- Kitwechsel rechnet das Werks-Kit nicht mehr im Audio-Interrupt aus.

Aus dem 16. Build:
- **DARK STR, DARK DRONE, MACHINE PD** rechnen deutlich weniger (gleicher Klang, bitgleich): Ihre Saw-Form 5 lief über den langsamen allgemeinen Weg der Oszillatoren. Emulator: STRINGS 54–61 % → 45 %, Kern 1 89 % → 81 %. Alle anderen STRINGS-Sounds lagen schon bei 32–44 %.

Aus dem 15. Build:
- **Step-Varianz** (ADR 0025): Step-Taste halten (BEAT, oder ein Synth-Bereich im STEP-Modus) und **PRESETS** drehen: `1:2` spielt den Step nur im ersten von je zwei Durchläufen des Patterns, `2:2` im zweiten, `1:4` bis `4:4` in einem von vier, `1:1` immer. Ein kleiner weißer Strich markiert solche Steps. Ein klingender Step geht beim Loslassen nur aus, wenn kein Regler gedreht wurde. Variationen behalten die Varianz, ein neues Pattern beginnt ohne.
- **Tape-Stop** jetzt standardmäßig über eine Viertel.
- **Regler mit vielen Werten** (Filter, Pegel, die meisten Klangregler) werden schneller, je schneller man dreht; langsam bleibt es ein Wert pro Raste. Regler mit bis zu 16 Werten bleiben wie bisher.

Aus dem 14. Build:
- **Verzerrung entlastet** (13. Build auf dem Gerät: FX 34 %, PEAK 104 %, LATE BLOCKS 140): Sie rechnet jetzt auf dem zweiten Kern vor den Synths, parallel zu den Drums; Hall, Delay und Master bleiben auf dem ersten. Jeder Block wählt die Aufteilung, die am schnellsten fertig ist. Die Verzerrung selbst rechnet ein Drittel weniger. Bei Steps (jede 16tel) laufen Effekte und Master im längeren Teil des Blocks. Klang bitgleich. Emulator: mit Verzerrung PEAK 96 → 83 %, ohne 83 → 74 %.

Aus dem 13. Build:
- **Jeder Pattern-Platz behält seinen Sound** (ADR 0024): in BEAT Kit und alle Drum-Regler, in RHYTHM, STRINGS und BASS der Synth-Sound. Von A nach B und zurück ist A wieder so eingestellt wie vorher; die Drum-Einstellungen setzen sich beim Platzwechsel nicht mehr zurück. Was du einstellst, gilt für den Platz, der gerade spielt. Drum-Tonart und FOLLOW gelten weiter für den ganzen Bereich. Der gespeicherte Stand wird übernommen: Jeder Platz startet mit dem bisherigen Sound.
- Last unverändert (Emulator mit strengem Taktmodell: PEAK 84 %, MAX 89 %, LATE BLOCKS 0).

Aus dem 12. Build:
- **PO-12-Kit** rechnet viel weniger (die Werte, die sich während eines Schlags nicht ändern, einmal pro Schlag statt pro Sample; Klang gleich).
- **STRINGS:** Saw-Formen 2–4 über einen schnellen Weg (gleiche Welle).
- **Becken, Open Hat und Closed Hat** sind wieder unsere kalibrierte 808, jetzt in Festkomma nachgebaut (gleicher Klang wie das Gleitkomma-Modell, ADR 0022). Die Closed Hat ist an vier Aufnahmen einer echten 808 nachkalibriert (Variante B, ADR 0014).
- **Die ganze 808** ist wieder unser kalibriertes Modell, in Festkomma nachgebaut: BD, SD, Toms/Congas, Rim/Claves, Clap/Maracas, Cowbell, Becken und Hats (ADR 0022).
- **OPTIONS** (HOME + SAVE) zeigt bei laufendem Groove unten: `PEAK` (langsamster Audio-Block der letzten halben Sekunde, % seiner Zeit), `MAX` (seit dem Start), `C1` (langsamster Block auf Kern 1), `1CORE` falls Kern 1 ausgefallen ist, und `LATE BLOCKS` (zu spät gerechnete Blöcke seit dem Start = Knackser).
- Bereichstasten gedimmt, OCT blinkt am Ende der Oktave (ADR 0020).
- **Kein Knacksen mehr beim Verlassen von OPTIONS:** gespeichert wird nur, was sich geändert hat, und während der Groove läuft erst bei STOP (das Löschen des Flash hält den Ton ~50 ms je Sektor an, ADR 0023). SAVE speichert weiter sofort.
- **Hall-Wurf** (schwarze Taste 6) rechnet sparsamer, gleicher Klang.
- **Verzerrung** (HOME + EDIT, KNOB 1–4, auch in den JP-6-Sounds) rechnet jetzt in Festkomma, Abweichung zur bisherigen unter −76 dB.
- **Sequencer-Balken** läuft gerade: die Position wird für ein ganzes Bild festgehalten.
- **Nur Drums, dichtes Kit:** Effekte und Master wandern dann auf den zweiten Kern (der sonst die Synths rechnet). ZAP und PULSE rechnen in Festkomma.

**Last:** Gegenüber dem 7. Build (Gerät: DR49, PEAK 100 %, MAX 103 %, LATE BLOCKS 11) rechnen die Drums sparsamer, bei gleichem Klang: Mischung blockweise, Koeffizienten nur bei Reglerbewegung, Oszillatoren springen über die Strecken ohne Kante, DRIVE über eine Tabelle. Emulator: Kern 0 mit Groove 91 % → 82 %. Bitte wieder die OPTIONS-Zeilen fotografieren (HOME + SAVE, Groove läuft).

**Installieren, ohne dass deine Grooves und Sounds verloren gehen:** mit `platform/tools/fm1_install.py` (`python3 platform/tools/fm1_install.py firmware/FM1_ELECTRO-<Version>.fwsc`, braucht `pip3 install mido python-rtmidi`). Dieser Weg benutzt den Update-Loader aus dem Paket, der nur den Programmbereich schreibt; der Speicher bleibt (im Emulator geprüft, P12). **Der M-Flasher löscht dabei sehr wahrscheinlich alles:** Er installiert mit seinem eigenen Loader (M-Bootloader), und der löscht auch Grooves und eigene Sounds, selbst nach SAVE (Meldung 21.11.). Für den Wechsel von einer anderen Firmware oder als Rettung ist er weiter gut. Ob fm-static und der FM-1 Firmware Hub den Speicher behalten, ist noch nicht geprüft. Rettung: OCT− beim Einschalten. Geprüft: `make test`, Hardware-Prüfung im Emulator (`tools/fm1-emu/check.sh`). Auf dem Gerät noch nicht gelaufen.

SHA-256 (`FM1_ELECTRO-0.5.6-alpha.fwsc`): `aec77e85e18b0fb96690129bcc0e2830ccc4e3f99eefd9745fe5074f94adaabd`

## Älterer SDK-Build `FM1_ELECTRO.fwsc`

`FM1_ELECTRO.fwsc` ist ein Testbuild vom Stand 05.11.2026, im selben Commit wie diese Zeile.

**Neu in diesem Build (Messbuild, ADR 0019):** Der Build vom 04.11. startet, ist aber beim Spielen etwa dreifach überlastet (Sequencer zu langsam und stumm). Dieser Build behebt das noch nicht vollständig. Er zeigt, wie viel Rechenzeit das Gerät wirklich hat:
- **Oben im Header** steht die Last in Prozent, rechts neben dem Tempo: grün unter 70 %, gelb ab 70 %, rot ab 88 % oder wenn Audio-Blöcke ausfallen.
- **Im OPTIONS-Menü** (HOME + SAVE) stehen unten zwei Zeilen mit dem CPU-Test vom Start, in Nanosekunden pro Operation: `NS LOOP … INT … ADD …` und `MUL … M4 … DIV … DEN …`. Bitte ein Foto davon schicken.
- Im Stillstand pausiert die Master-Bearbeitung jetzt; die Bedienung sollte ohne laufenden Groove flüssig sein.
- **Seit dem zweiten Messbuild:** Während ein Groove läuft, zeigt die erste der beiden Zeilen, wie viel Prozent eines Audio-Blocks jeder Teil braucht: `DR` Drums, `RH` RHYTHM, `ST` STRINGS, `BA` BASS, `FX` Effekte, `MB` Master, `PU` Punch-ins. Die zweite Zeile zeigt weitere Messwerte (`R` Schleife aus dem RAM, `RM` Multiplikation aus dem RAM, `LD`/`RND` Speicher, `C` Funktionsaufruf).
- **Seit dem dritten Messbuild:** eine dritte Zeile unten (statt „HOME OR SAVE: DONE“) misst Ganzzahl-Addition `IA`, Ganzzahl-Multiplikation `IM`, 64-Bit-Multiplikation `M64`, Kommazahl-Addition `FA` und vier unabhängige Ganzzahl-Multiplikationen `IM4`, alle aus dem RAM: entscheidet, ob Festkomma schneller ist.
- Alle Funktionstasten leuchten jetzt; aktive Zustände blinken (PLAY im Takt, REC schnell, ARP/SEQ/EDIT langsam, ADR 0020).

**Behoben gegenüber dem Build vom 29.10.:** Der erste Build startete auf dem echten FM-1 in einer Schleife neu (Display blinkte etwa im Sekundentakt, oben ein Streifen der Oberfläche). Ursache: eine Division durch null im Master-Limiter bei Stille, die die CPU mit dem eingeschalteten Divisions-Trap des SDK als Ausnahme behandelt und das Gerät neu startet. Der Trap ist jetzt aus, und die Division kann nicht mehr null werden (ADR 0018).

Er enthält den neuen Sound: Clap, Cowbell und Hats nach den Vergleichen (ADR 0008, 0012, 0014), Metall-Oszillatoren mit Drift, Gated Reverb neu (0013, Clap trocken), längere Snare (0015), Zap nach deiner Referenz (0017) und die Drum-Tonart (0016).

- **Gebaut** mit der JieLi-Toolchain für Linux, nicht mit der offiziellen Windows-Toolchain 2.5.3.
- **Gepackt** mit `tools/package_fm1.py`, Benutzerbereich 384 KB.
- **Geprüft:** Die Prüfungen aus `Build.ps1` bestehen. Im Emulator fm1-emu startet die Firmware: Display, Tasten und PLAY laufen, die Audio-Puffer füllen sich.
- **Hardware-Prüfung im Emulator** (`tools/fm1-emu/check.sh`, ADR 0018): kein Divisions-Trap, keine Division durch null, kein NaN/Inf, keine unausgerichteten Zugriffe, Stacks in ihren Fenstern, Watchdog bedient, auch mit zufälligem RAM und Flash-Inhalt beim Start. Der alte Build fällt bei dieser Prüfung durch.
- **Auf einem echten FM-1:** Der Build vom 04.11. startet und spielt Synths über die Tastatur. Mit Groove ist er etwa dreifach überlastet (ADR 0019). Dieser Messbuild ist noch nicht auf dem Gerät gelaufen.

SHA-256: `aab77dd83d2e42e6bff2756491e382ded9d3b619474113f67981ae4540efcf34`

Geprüft vor dem Packen: `make test` (alle Host-Tests), die Prüfungen aus `Build.ps1` (Pflicht-Symbole, Audio-Pfad im SRAM, 80 KB Heap), Start im Emulator fm1-emu (Display, PLAY, Audio im DMA-Puffer, Benutzerbereich 384 KB erkannt). Rechenlast im Emulator: etwa 15 % im Leerlauf, 55 % bei der Prüffolge mit laufendem Groove.

## Update auf dem Mac, ohne dass der Speicher verloren geht

Für Updates von FM1-Electro auf FM1-Electro (P12: der M-Flasher löscht dabei Grooves und Sounds).

**Einmalig vorbereiten:**
1. Auf GitHub die Seite dieses Repositorys öffnen, grüner Knopf **Code** → **Download ZIP**. Der Ordner `fm1-electro-one-main` landet in „Downloads“ (Doppelklick auf die ZIP, falls er nicht entpackt ist).
2. Programm **Terminal** öffnen (Cmd + Leertaste, „Terminal“ tippen, Enter).
3. Eintippen und Enter: `python3 --version`. Fragt der Mac, ob er die „Befehlszeilenentwickler-Werkzeuge“ installieren soll: **Installieren**, warten, dann den Befehl noch einmal.
4. Eintippen und Enter: `python3 -m pip install --user mido python-rtmidi`

**Jedes Update:**
1. FM-1 einschalten (FM1-Electro läuft), per USB an den Mac. M-Flasher und andere Musikprogramme schließen.
2. Im Terminal `python3 ` tippen (mit Leerzeichen), die Datei `platform/tools/fm1_install.py` aus dem Ordner ins Terminal-Fenster ziehen, ein Leerzeichen tippen, dann die neue Datei `firmware/FM1_ELECTRO-<Version>.fwsc` ins Fenster ziehen, Enter.
3. Das Terminal zeigt Paket und Gerät und fragt `Install? … [y/N]`: `y` und Enter. Während des Schreibens das Kabel nicht ziehen. Danach startet das FM-1 neu, mit deinem Stand.

Neue Versionen: die ZIP neu herunterladen (oder nur die neue `.fwsc`-Datei).

## Flashen

1. **Vorher sichern:** Projekte und Samples von FM1 Open bzw. der Original-Firmware gehen beim Wechsel verloren. Auch Bluetooth-Kopplungen können zurückgesetzt werden.
2. Die Datei mit einem Flasher übertragen, der eigene `.fwsc`-Dateien annimmt (Update von FM1-Electro auf FM1-Electro: `tools/fm1_install.py`, dann bleibt der Speicher; der M-Flasher löscht ihn): fm-static (https://seajaysec.github.io/fm-static/, im Browser), M-Flasher oder `tools/fm1_install.py`. Die FM1-Workbench nimmt nur ihre eingebauten Pakete.
3. **Zurück:** Die Original-Firmware lässt sich wieder aufspielen (Workbench oder die offizielle Datei mit einem der Flasher). Startet das Gerät gar nicht mehr, hilft der Download-Modus des Bootloaders (M-Flasher `download-mode`) oder der FM-1 Transporter mit einem RP2040.

## Beim ersten Test darauf achten

- Startet das Gerät, und erscheint die FM1-Electro-Oberfläche?
- Kommt Ton, wenn du PLAY drückst?
- Regelt der MASTER-Regler die Lautstärke?
- Bleiben die Grooves nach SAVE und einem Neustart erhalten?

Selbst bauen: siehe „Firmware bauen“ im Haupt-README.
