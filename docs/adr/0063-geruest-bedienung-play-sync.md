# 0063: Gerüst-Bedienung nach dem Gerätetest JXSH 0.1.7: PLAY tippen, Farbe je Part, Folgenlänge, MONO-101 umziehen, LFO SYNC am Takt

- **Status:** angenommen (Rückmeldung des Nutzers vom Gerät, POLY-8P + MONO-101 0.1.7, über den Koordinator 02.12.2026)
- **Stand:** 2026-12-02 (umgesetzt in SH101 0.2.0, JXSH 0.1.8, JP6 0.1.8, MKSULTRA 0.2.2; Emulator, check.sh, Update-Nachweis; am Gerät ungeprüft)

## Kontext

Der Nutzer meldete vom Gerät („falls das auch in anderen Firmwares vorkommt, gleich in allen ändern“):

1. Der Boxer (ADR 0062) steht in den Parts nur da, statt im Takt zu schlagen.
2. Der Sequencer soll mit PLAY (kurz) starten und stoppen; die PLAY-Anzeige grün statt rot.
3. Nach VARIATION springt die eingestellte Länge der Folge auf 16 zurück.
4. Den MONO-101-Part auf andere Plätze bringen können wie den POLY-8P-Part.
5. SH-101- und POLY-Part klar unterschiedlich färben.
6. LFO SYNC: RATE soll Notenwerte zeigen, und der LFO soll wirklich synchron zum Tempo laufen.

**Befunde:**
1. Die Figur schlug nur bei `xport == 1` (mit PLAY gestartet). Nach dem Einschalten ist `xport == 0`; die Folge läuft dann
   von selbst (der Takt zählt), die Figur stand trotzdem in Deckung. Auf den Seiten ohne Bild (HOME, SEQUENCER, LOOP,
   TEMPO) wird sie wie bisher nicht gezeichnet.
2. PLAY tippen schaltete Arp-HOLD, Start/Stopp lag auf PLAY halten. Die Tastenlichter des FM-1 sind einfarbig (an/aus,
   `fm1_input.h`); grün geht nur im Display.
3. `sx_write` (NEW und VARY) setzte die Länge immer auf 16.
4. Beide Part-Arten haben dieselbe Folgen-Bank (STORE/SLOT); der Unterschied ist die Seite PARTS: POLY-8P darf auf
   beliebig viele Parts, MONO-101 nur auf einen (`SH-101 IN USE`; ein zweiter SH-101 passt nicht in die Last).
5. Im Kopf war der gewählte Part immer weiß (`GM_ACCENT`), egal welcher Erzeuger.
6. Alle Kerne mit SYNC rechnen die Geschwindigkeit aus dem Tempo, die Phase läuft aber frei (nicht am Takt). JX/JP-6:
   mit SYNC gilt der Wert NOTE (`JP_LFO_DIV`), RATE wirkt nicht; im JXSH hatte der POLY-8P-Part keine Seite für NOTE
   (fest auf dem Startwert 1/4), RATE zeigte eine Zahl. SH-101 und MKS Ultra: RATE wählt mit SYNC eine von 32 Stufen,
   die Anzeige zeigte aber die Zahl.

## Entscheidung

- **Laufzustand** `gm_running()` (gm_ui.c): gestartet, der MIDI-Clock gefolgt, oder nie gestartet und eine Folge, ein Arp
  oder eine Schleife spielt; gestoppt nie. Danach richten sich die Figur, das PLAY-Licht (blinkt im Takt) und PLAY.
- **PLAY tippen** = Start/Stopp (`play_tap`): läuft der Takt, hält er an; sonst startet er ab Schritt 1, und hat der
  gewählte Part eine Folge, die aus ist, wird sie eingeschaltet. Meldung `PLAY` grün (`msg_set(…, 2)`), `STOP` weiß.
  **PLAY halten** (0,6 s) = Arp-HOLD. Während einer Live-Aufnahme verwirft PLAY tippen wie bisher den Durchgang.
- **Länge bleibt**: `sx_write(g, all)` schreibt die 16 Schritte, ohne die Länge zu ändern; nur eine leere Folge bekommt
  16. NEW füllt eine längere Folge mit Wiederholungen, VARY ändert nur die ersten 16.
- **MONO-101 umziehen** (`GM_ENG_MOVE`, nur JXSH): Wird auf PARTS ein Part auf einen Erzeuger gestellt, den
  `GM_ENG_OK` nur einem Part erlaubt, zieht er mit Sound (auch ungespeichert) und Folge dorthin um (`SH-101 TO C`); der
  bisherige Part spielt INIT des ersten Erzeugers (INIT JX). Auslegung des sh101-Chats, beim Koordinator nachgefragt.
- **Farbe je Erzeuger** (`GM_ENG_ACCENT(e)`, Standard `GM_ACCENT`): JXSH MONO-101 rot (wie SH-101 solo), POLY-8P türkis;
  gewählter Part ausgefüllt, die anderen mit Rahmen in ihrer Farbe.
- **LFO SYNC** (gilt als Fehlerbehebung, kein Schalter nach ADR 0006):
  - Haken `GM_LFO_LOCK(q)` im Gerüst: je Block auf Kern 0, solange der Takt nicht gestoppt ist; `q` = Viertel seit dem
    Start (`clk_ticks / 24` plus Rest aus `int_acc`). Die Varianten setzen damit die Phase ihrer LFOs auf den Takt; liegt
    das Ziel knapp hinter dem Wrap, wickelt der Kern selbst (Sample & Hold sieht den Wrap). Gestoppt läuft der LFO im
    Tempo frei weiter.
  - SH-101 (solo und im JXSH): `sh_lfo_lock` über `eng.lfo_phase`; MKS Ultra: `mksultra_lfo_lock` (Baustein, neu, nur
    angehängt); JP-6: `jp6_bs_lfo_lock` (Baustein-Hülle, neu); POLY-8P im JXSH: `synth.part[p].lfo_phase`.
  - Anzeige: `GM_PRM_TEXT` (SH-101, MKS Ultra: RATE zeigt mit SYNC den Notenwert der Stufe, `gm_sync.h`),
    `GM_PRM_MAP` (JP-6, POLY-8P: RATE stellt mit SYNC den Wert NOTE ein und zeigt ihn).

## Alternativen

- PLAY-Licht grün: geht nicht, die Tastenlichter sind einfarbig. Stattdessen grüne Meldung im Display.
- Figur bei fehlender Animation ganz herausnehmen: nicht nötig, sie läuft jetzt im Takt.
- Zweiter MONO-101 auf einem weiteren Part: zu viel Last (Kern 0 schon 60 %, ADR 0052).
- LFO-Phase im Kern selbst aus dem Takt rechnen: hätte die Kerne (teils bitgleich zu den Vorlagen) geändert; der Haken
  lässt sie unverändert.

## Folgen

- Wer PLAY tippt, um HOLD zu schalten, startet jetzt den Takt; HOLD liegt auf PLAY halten und auf der Seite ARP 2.
- Mit SYNC und laufendem Takt bestimmt der Takt die Phase; KEY TRIG (Neustart je Note) wirkt dann nicht.
- Die Kombi-Firmwares der anderen Chats (DK101, JX-8P, MKS-50, FM1-Electro) haben eigene Bedienungen und sind nicht
  geändert; der Haken steht ihnen offen.

## Verlauf

- 2026-12-02: angelegt (sh101-Chat), umgesetzt in SH101 0.2.0, JXSH 0.1.8, JP6 0.1.8, MKSULTRA 0.2.2.
