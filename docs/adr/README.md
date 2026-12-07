# Architecture Decision Records

Hier steht, **was** an FM1-Electro grundsätzlich entschieden wurde, **warum**, und welche Alternativen es gab. Jede Entscheidung hat eine eigene Datei. Die Records werden bei jeder neuen oder geänderten Entscheidung im selben Commit nachgeführt (siehe [0001](0001-adrs-fuehren.md) und `CLAUDE.md`).

**Status:** *vorgeschlagen* (offen, z. B. A/B-Hörvergleich läuft), *angenommen*, *abgelöst durch NNNN*, *verworfen*.

| Nr. | Entscheidung | Status | Stand |
|---|---|---|---|
| [0001](0001-adrs-fuehren.md) | Entscheidungen als ADRs festhalten | angenommen | 2026-10-29 |
| [0002](0002-einbau-in-fm1-open.md) | Einbau in FM1 Open: eigene App-Schicht statt der SDK-App | angenommen | 2026-10-26 |
| [0003](0003-eigener-packer.md) | Eigener Packer mit 384-KB-Benutzerbereich | angenommen | 2026-10-26 |
| [0004](0004-sdk-start.md) | SDK-Start: Standardspuren aus, Master-Pegel voll | angenommen | 2026-10-26 |
| [0005](0005-codegroesse.md) | Codegröße: Mathe-Helfer und 808-Stimmen ausgelagert | angenommen | 2026-10-26 |
| [0006](0006-808-modell-und-fremde-ideen.md) | 808: eigenes kalibriertes Modell, fremde Ideen nur als eigene Umsetzung | angenommen | 2026-10-29 |
| [0007](0007-bass-mono.md) | BASS einstimmig und mono | angenommen | 2026-10-26 |
| [0008](0008-clap.md) | Clap: Ausklang nach dem Original (gefittete Variante D) | angenommen | 2026-10-29 |
| [0009](0009-808-metall.md) | 808-Metall: wandernde Oszillatoren, linearer Open Hat (Variante D) | angenommen | 2026-10-29 |
| [0010](0010-bd-ausklang.md) | Bassdrum-Ausklang: Oktav-Körper (Variante C) | angenommen | 2026-10-26 |
| [0011](0011-live-effekte.md) | Live-Effekte auf den schwarzen Tasten 5–11 | angenommen | 2026-11-06 |
| [0012](0012-cowbell.md) | Cowbell an die echte Cowbell der Aufnahme angepasst | angenommen | 2026-10-29 |
| [0013](0013-gated-reverb.md) | Gated Reverb: echter Hall mit Gate (Variante C), Clap trocken | angenommen | 2026-10-29 |
| [0014](0014-hats.md) | Hi-Hats in X0X-/8W8-Bauweise (Variante D), Closed Hat an echter 808 nachkalibriert (B) | angenommen | 2026-11-06 |
| [0015](0015-snare.md) | Snare: A bleibt, Körper länger | angenommen | 2026-10-29 |
| [0016](0016-drum-tonart.md) | Drum-Tonart: tonale Drums auf eine Tonart gestimmt | angenommen | 2026-10-29 |
| [0017](0017-zap.md) | Zap nach der Referenz des Nutzers (Modell 3), ohne Bass | angenommen | 2026-10-29 |
| [0018](0018-divisions-trap.md) | Divisions-Trap aus, keine Division durch null, Hardware-Prüfung vor jedem Flashen | angenommen | 2026-11-04 |
| [0019](0019-rechenlast.md) | Rechenlast: Lastanzeige, CPU-Test, Master schläft bei Stille | vorgeschlagen | 2026-11-05 |
| [0020](0020-tasten-leds.md) | Funktionstasten leuchten, aktive Zustände blinken, inaktive Bereiche gedimmt | vorgeschlagen | 2026-11-06 |
| [0021](0021-eigene-grundlage.md) | Eigene Grundlage ohne das SDK von FM1 Open (Felucca-Plattform, Dinghy) | vorgeschlagen | 2026-11-05 |
| [0022](0022-drums-festkomma.md) | Drums in Festkomma auf der eigenen Plattform (Felucca-Drumstimmen) | vorgeschlagen | 2026-11-06 |
| [0023](0023-speichern-im-stillstand.md) | Automatisch speichern erst bei STOP (Flash-Löschen stoppt den Ton) | vorgeschlagen | 2026-11-06 |
| [0024](0024-sound-pro-platz.md) | Jeder Pattern-Platz behält seinen Sound (Drums und Synths) | vorgeschlagen | 2026-11-06 |
| [0025](0025-step-varianz.md) | Step-Varianz: ein Step spielt nur in jedem zweiten oder vierten Durchlauf | vorgeschlagen | 2026-11-06 |
| [0026](0026-eigene-sounds-zuerst.md) | Eigene Sounds vor den Werks-Sounds, GLO + PRESETS als Schnellspur | vorgeschlagen | 2026-11-07 |
| [0027](0027-eigene-sounds-und-lange-streicher.md) | Eigene schlichte Sounds und Pads, Bässe neben der Bassdrum, STRINGS bis 8 Takte pro Step, Live-Aufnahme in Achteln | vorgeschlagen | 2026-11-07 |
| [0028](0028-drum-locks-ohne-toms.md) | Drum-Locks für Tonhöhe (Halbtöne) und Lautstärke pro Step; Tom und Conga aus der Bedienung | vorgeschlagen | 2026-11-07 |
| [0029](0029-master-kompressor-club.md) | Master-Kompressor CLUB (Programm-Release, parallel) | vorgeschlagen | 2026-11-07 |
| [0030](0030-verzerrung-phasengleich.md) | Die Verzerrung kommt phasengleich zum Original zurück (trockene Busse um 24 Samples verzögert) | vorgeschlagen | 2026-11-07 |
| [0031](0031-kompressor-mix-und-send-sperre.md) | Mix-Regler für den Master-Kompressor (parallel); kein Send bei Verzerrung OFF | vorgeschlagen | 2026-11-07 |
| [0032](0032-fills-und-tipp-kuerzel.md) | Fill-ins je Platz; EDIT, GLO und SEQ getippt (Editor, Mute-Modus, Fill) | vorgeschlagen | 2026-11-07 |
| [0033](0033-mono-delay.md) | Live-Effekt MONO DELAY nach Korg Monotron Delay (34 ms, Korg-35, GLO + ALGORITHM) | vorgeschlagen | 2026-11-08 |
| [0034](0034-pattern-ketten.md) | Pattern-Ketten in HOME: Platz halten + weiteren drücken, leerer Platz wird kopiert, gespeichert (Version 27) | vorgeschlagen | 2026-11-12 |
| [0035](0035-versionen.md) | Versionsnummern statt Build-Zählung: Datei VERSION, 0.5.2-alpha, Anzeige in OPTIONS | angenommen | 2026-11-14 |
| [0036](0036-midi-clock-schwungrad.md) | Externe MIDI-Clock über ein Schwungrad (α-β-Filter): Steps framegenau, Tempo ruhig | vorgeschlagen | 2026-11-20 |
| [0037](0037-neue-aufnahme-transpose-bass-init.md) | Neue Aufnahme (REC halten), Transpose für alle Synth-Bereiche (gespeichert, Version 28), BASS nur Einzeltöne, INIT+-Sounds | vorgeschlagen | 2026-11-20 |
| [0038](0038-stand-beim-update.md) | Stand bleibt beim Firmware-Update: vor dem Update automatisch speichern (Hook APP_BEFORE_UPDATE), Speicher außerhalb der Update-Bereiche | vorgeschlagen | 2026-11-20 |
| [0039](0039-jx8p-statt-mks50.md) | JX-8P (aus fm1-synths) statt MKS-50, Schalter `EL_SYNTH_JX` (Standard 1 ab 0.5.6-alpha), `make jx-ab` / `make test-jx` | angenommen | 2026-11-21 |
| [0040](0040-bausteine.md) | Bausteine: Klangerzeuger als austauschbare Teile in `bausteine/`, volle Genauigkeit zuerst, Arbeitstafel für parallele Chats | angenommen | 2026-11-28 |
| [0042](0042-sh101-im-geraet.md) | SH-101 im FM-1: Gerätefassung (`SH101_FLOAT`, `SH101_FASTMATH`), eine Stimme 39 % statt 143 % im Emulator, Arp/Seq aus dem Gerüst | angenommen | 2026-11-28 |
| [0043](0043-mksultra-baustein.md) | mksultra: Alpha Juno des Rust-Nachbaus „MKS Ultra“ als bitgenauer C-Baustein (7/7 Golden), Sparen zuerst an den Stimmen (`MKSULTRA_VOICES`), Filter unverändert | angenommen | 2026-11-28 |
| [0044](0044-solo-firmware-geruest.md) | Gemeinsames Gerüst der Solo-/Kombi-Firmwares aus fm1-synths (`bausteine/varianten/gemeinsam`), Kennung FM-1_94 für SH-101 solo | angenommen | 2026-11-28 |
| [0045](0045-mksultra-solo.md) | MKS Ultra solo: volles Filter, 1 Stimme (A) bzw. 2 Stimmen mit VCF 2× (B, Schalter), Stimmen Kern 1 / Master Kern 0 im Fließband; 6 Stimmen passen nicht | Stimmen/Filter abgelöst durch 0061 | 2026-12-01 |
| [0046](0046-jx8p-baustein.md) | jx8p: JX-8P aus `engine/` als Baustein eingebunden (keine Kopie), Adapter auf `baustein.h`, bitgleich (74 Presets); JX-8P solo = fm1-synths fortgeführt (FM-1_97, 0.2.5), Pool-Kern bitgleich | angenommen | 2026-11-28 |
| [0047](0047-mks50-baustein.md) | mks50: MKS-50 aus `engine/mks.c` als Baustein eingebunden (keine Kopie), Adapter wie jx8p, bitgleich (79 Presets, 23 eigene); MKS-50 solo = fm1-synths fortgeführt (FM-1_95, 0.2.5), Pool-Kern bitgleich (mit RELEASE_HURRY) | angenommen | 2026-11-28 |
| [0048](0048-jp6-baustein.md) | jp6: Jupiter-6 aus `engine/jp6.c` (mit `dist.c`) als Baustein eingebunden (keine Kopie), Adapter wie jx8p, bitgleich (79 Presets, 5 eigene); JP-6 solo in Arbeit | angenommen | 2026-11-28 |
| [0049](0049-kombis-808.md) | Kombis mit der 808: 808 + 101 (BEAT 10 Instrumente, SH-101 Ladder 2×, fünf Punch-ins (einer zur Zeit), Kern 0 SH-101 + BD/SD/CP + Punch-ins; Last bis 70,1 % / 70,9 % nur bei allen 10 zugleich), 808 + 101 + JX verworfen (passte erst ohne Toms, Distortion und mit billigerem Hall unter 70 %) | angenommen | 2026-12-01 |
| [0050](0050-dk808-float-adapter.md) | dk808 im Gerät: float-Schalter `DK808_FLOAT` (−62 dB), Gerüst-Adapter `dk808_bs`, `vca` bitgleich schneller; 808 solo 0.2.0 als Drum-Computer wie BEAT (eigene App, Drum-Machine und Punch-ins aus FM1-Electro, 15 Instrumente, zwei Kerne: volles Pattern 51 % / 57 %), Kennung FM-1_91 geteilt | angenommen | 2026-11-29 |
| [0051](0051-eigene-presets.md) | Eigene Presets des Nutzers aus den iPhone-Apps: `tools/iphone_presets_pull.sh`, Werkzeug je Baustein, eingecheckte Tabelle, eigene zuerst | angenommen | 2026-11-28 |
| [0052](0052-kombi-jx8p-sh101.md) | Kombi JX-8P + SH-101: Gerüst mit zwei Klangerzeugern (`GM_ENGINES`, PARTS), SH-101 auf Kern 0, JX-Pool und Effekte auf Kern 1, ein SH-Part | angenommen | 2026-11-28 |
| [0053](0053-live-aufnahme.md) | Live-Aufnahme nach RK-008 in jeder Firmware: ein Modul (`gemeinsam/shared/seq/syn_live.h`), REC sofort/Einzählen, Länge auf ganze Takte, Overdub, 1/16, Seite LOOP, Blob 4 | angenommen | 2026-11-28 |
| [0054](0054-web-installer.md) | Web-Installer im Browser: Web MIDI (M-UPGRADE wie `fm1_install.py`), Liste aus `firmware/`, GitHub Pages | angenommen | 2026-11-28 |
| [0055](0055-grafik-kopf.md) | Grafik-Kopf je Seite (LFO, Hüllkurve mit Punkt der Note, Filterkurve, Delay, Hall, Distortion, gedrehter Wert): Modul `gemeinsam/app/gm_viz.c`, Haken `GM_VIZ` | angenommen | 2026-11-28 |
| [0056](0056-speicher-je-firmware.md) | Speicher je Firmware: Verzeichnis 0xA7000 (Einträge nur angehängt, Zustand durch Bitlöschen), Pool 0xA8000–0xDFFFF, je Firmware Journal + Blobs, Übernahme beim ersten Start, MEMORY FULL mit Freigeben; alte Orte und FM1-Electro nur lesen | angenommen | 2026-11-29 |
| [0057](0057-jp6-ohne-distortion-tube-zuerst.md) | FM1-Electro: JP-6 ohne eigene Distortion (`EL_JP6_DIST`, Standard 0, `make jp6dist-ab`), Distortion-Send mit TUBE zuerst (TUBE, OD, DIST, RAT; Startwert TUBE, gespeicherte Nummern bleiben) | angenommen | 2026-11-30 |
| [0060](0060-versionsabfrage.md) | FM1-Electro: Versionsabfrage cmd 0x12 (Version, Build-Datum; `platform/firmware/src/ota.c` wie im Gerüst), Bauen auf dem Mac über `mac_docker.py` | angenommen | 2026-11-29 |
| [0061](0061-alpha-ultra-3-stimmen.md) | ALPHA ULTRA mit 3 Stimmen: VCF 2×, DCO 1×, gleich klingende Schalter (FASTDIV, SATTAB, Festkomma-Arp), Kategorie USER | angenommen | 2026-12-01 |
| [0062](0062-pixel-animationen.md) | Pixel-Animationen mit eigenen Figuren (SpriteCook), `GM_ANIM`, `tools/spr2c.py` | angenommen | 2026-12-01 |
| [0064](0064-electro-lfo-sync-takt.md) | FM1-Electro: LFO SYNC auf dem Takt, Boxer ein Schlag je Viertel und gestoppt in Deckung (Gerätetest 02.12.) | vorgeschlagen | 2026-12-02 |
| [0059](0059-electro-eigener-speicher.md) | FM1-Electro schreibt nur 0x97000–0x9EFFF und das Update-Fenster (Emulator-Spur, `EL_STORE_SECT` sperrt den Rest), kein Eintrag im Verzeichnis von ADR 0056 | angenommen | 2026-11-30 |
| [0058](0058-electro-live-aufnahme.md) | FM1-Electro: Live-Aufnahme nach RK-008 als Schleife je Synth-Bereich (`syn_live.h`, im Takt der Drums), REC/PLAY/N28/EDIT + REC/GLO + ALGORITHM, Satz 30/31, Schalter `EL_LIVE_LOOP` (Standard 1) | angenommen | 2026-11-30 |
| [0063](0063-geruest-bedienung-play-sync.md) | Gerüst nach Gerätetest JXSH 0.1.7: PLAY tippen = Start/Stopp (halten = HOLD), Figur im Takt sobald etwas spielt, Folgenlänge bleibt bei NEW/VARY, MONO-101 auf 2 Parts (eine Stimme), Figur je Firmware, Farbe je Erzeuger, LFO SYNC mit Notenwerten und Phase am Takt (`GM_LFO_LOCK`) | angenommen | 2026-12-02 |
| [0065](0065-batterieanzeige.md) | Batterieanzeige in jeder Firmware: `gm_batt.h` (PB1, Grenzen als Konstanten, Laden = USB-Host oder Anstieg, 13 × 7 px, unter 10 % rot blinkend) | angenommen | 2026-12-02 |
| [0066](0066-figur-seiten-sh-im-takt.md) | Figur nur auf HOME, SEQ und ARP (fester Platz unten rechts, verdeckt nichts), bewegt sich auch beim Spielen; LFO S&H in allen Gerüst-Synths sichtbar benannt, mit SYNC genau ein Sprung je Notenwert | angenommen | 2026-12-02 |
| [0067](0067-seitenreihenfolge.md) | Seitenreihenfolge aller Firmwares außer FM1-Electro (Filter zuerst), Tasten öffnen ihre erste Seite | vorgeschlagen | 2026-12-07 |

Neue Records: `TEMPLATE.md` kopieren, nächste freie Nummer, Zeile in diese Tabelle.
