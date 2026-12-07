# 0067: Seitenreihenfolge im Gerüst (Filter zuerst, Bereiche je Engine gleich), Tasten ohne Seitengedächtnis

- **Status:** vorgeschlagen (noch nicht gebaut: im Container fehlten Toolchain, SDK und Emulator)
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
- **JXSH, beide Engines gleich aufgebaut:** HOME (PLAY, PARTS, MIX) · EDIT (VCF, VCF 2, dann Klangquellen) · ENV
  (Hüllkurven, VCA, Rest) · LFO · FX (Sends des Parts bzw. CHORUS mit den Sends, DELAY, REVERB, DIST) · ARP · SEQ ·
  GLO (VOICE mit Glide, TEMPO, MIDI, SYSTEM) · SOUNDS. SELECT läuft in dieser Reihenfolge. Doppelte Seitennamen
  nummeriert (VCF 2, LFO 2, CHORUS 2, VOICE 2, DCO-2 FINE).

## Alternativen

- Seitengedächtnis behalten: vom Nutzer nicht mehr gewünscht; die erste Seite trägt das Wichtigste.

## Folgen

- Offen: Gerätebuild JXSH (neue Version), check.sh; dieselbe Ordnung für SH101, JP6, MKSULTRA (eigene Seitentabellen)
  und für die eigenen Oberflächen (JX8P, MKS50, DK808/DK101, FM1-Electro).

## Verlauf

- 2026-12-07: angelegt; Umbau auf Zweig `claude/peaceful-franklin-1yx468` (auf `main` 4548806), noch nicht gebaut
