# 0067: Seitenreihenfolge in allen Firmwares außer FM1-Electro (Filter zuerst, Bereiche gleich), Tasten ohne Seitengedächtnis

- **Status:** angenommen (gebaut und im Emulator geprüft für die Gerüst-Firmwares; Gerät offen)
- **Stand:** 2026-12-07

## Kontext

Wunsch des Nutzers (07.12.): das Wichtige auf die ersten Seiten, der Filter als erstes auf seiner Seite, die letzte
Seite muss nicht mehr gemerkt werden, die Reihenfolge so, dass die Bereiche zusammenpassen und man schnell und logisch
zum Ziel kommt. In POLY-8P + MONO-101 (JXSH) hatten die beiden Engines verschieden geordnete Seitenlisten; beim Wechsel
auf einen Part der anderen Engine blieb nur die Seitennummer stehen (fremde Seite). Der Filter stand auf Seite 4 bzw. 6
von EDIT, Glide beim MONO-101 unter LFO, beim POLY-8P unter GLO, die Sends des MONO-101 zuletzt unter FX.

## Entscheidung

- **Gerüst `gm_ui.c`:** Eine Taste öffnet immer die erste Seite ihres Bereichs; auf einer ihrer Seiten die nächste, nach
  der letzten wieder die erste (`group_button`, kein `grp_last` mehr). Nach dem Einschalten kommt weiter die zuletzt
  offene Seite (Speicher wie bisher). Wechselt der gewählte Part den Erzeuger (Part oder Sound einer anderen Engine),
  bleibt man im selben Bereich an derselben Stelle (`page_follow_engine`).
- **Alle Firmwares außer FM1-Electro** (Wunsch des Nutzers: „bei allen, außer bei der Electro-Firmware, da kann es so
  bleiben“): MONO-101, JUPI-6, ALPHA ULTRA, POLY-8P + MONO-101 (Gerüst), POLY-8P und ALPHA-50 (eigene Oberfläche, gleiche
  Tastenlogik), DRUM-808 + MONO-101 (LFO = BASS öffnet immer FILTER; BEAT öffnete schon immer die Instrument-Seite).
  Die Seitentabellen ordnet `bausteine/varianten/gemeinsam/tools/seiten_ordnen.py` nach einer Regel (POLY-8P solo wegen
  einer `#if`-Seite zeilenweise nach derselben Regel); die Seitentabellen der Anleitungen (de/en) sind mit derselben Regel
  umgeordnet, die Sätze zum Seitengedächtnis angepasst.
- **Regel:** HOME (PLAY, PARTS, MIX) · EDIT (VCF, VCF 2, dann Klangquellen) · ENV
  (Hüllkurven, VCA, Rest) · LFO · FX (Sends des Parts bzw. CHORUS mit den Sends, DELAY, REVERB, DIST) · ARP · SEQ ·
  GLO (VOICE mit Glide, TEMPO, MIDI, SYSTEM) · SOUNDS. SELECT läuft in dieser Reihenfolge. Doppelte Seitennamen
  nummeriert (VCF 2, LFO 2, CHORUS 2, VOICE 2, DCO-2 FINE).

## Alternativen

- Seitengedächtnis behalten: vom Nutzer nicht mehr gewünscht; die erste Seite trägt das Wichtigste.

## Folgen

- Offen: Gerätebuilds aller betroffenen Firmwares (je neue Version), check.sh, Blick im Emulator; dann auf `main`.
- FM1-Electro bleibt, wie es ist.

## Verlauf

- 2026-12-07: angelegt; Umbau auf Zweig `claude/peaceful-franklin-1yx468` (auf `main` 4548806), noch nicht gebaut
- 2026-12-07: auf alle Firmwares außer FM1-Electro ausgedehnt (Wunsch des Nutzers), Anleitungen nachgeführt; noch nicht gebaut
- 2026-12-07: angenommen; gebaut als SH101 0.2.2, JXSH 0.2.0, JP6 0.2.0, MKSULTRA 0.2.4 (sh101-Chat): ohne Compilerfehler,
  check.sh ok, JXSH EDIT öffnet mit VCF (CUTOFF, RESO, ENV, HPF); kein Update-Nachweis (Wunsch des Koordinators).
