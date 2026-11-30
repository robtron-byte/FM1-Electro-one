# 0057: FM1-Electro: JP-6 ohne eigene Distortion, Distortion-Send mit TUBE zuerst

- **Status:** vorgeschlagen (bis zur Bestätigung des Nutzers; Entscheidung des Nutzers 28.11.2026)
- **Stand:** 2026-11-30

## Kontext

Der Nutzer will keine Distortion in den Synth-Engines (Arbeitstafel, „Keine Distortion in den Synth-Engines“, 28.11.).
Distortion gibt es nur noch als Send-Effekt der Firmware für alle Parts. In FM1-Electro rechnete die JP-6-Engine
(`engine/jp6.c`) aber je Part noch ihre eigene Distortion (`dist_process` nach dem DC-Blocker, Regler DIST, DRIVE,
DIST TONE, DIST LVL, DIST MIX auf der Seite FX). Daneben gibt es den Send DIST für alle Parts (`engine/fx.c`). Dessen
Typen standen bisher in der Reihenfolge OFF, OD, DIST, RAT, TUBE, und RAT war der Startwert. Der Nutzer will TUBE zuerst
und als Startwert, in jeder Firmware mit Distortion-Send.

## Entscheidung

- **Schalter `EL_JP6_DIST`** (`engine/el_config.h`), nach ADR 0006, aber **Standard 0 = ohne**: Der Nutzer hat
  ausdrücklich entschieden. Mit 0 ruft `jp6_render` kein `dist_process` mehr auf. Die Seite FX des JP-6-Editors heißt
  „CHORUS / SENDS“ und zeigt nur noch Chorus, Chorus-Rate, Chorus-Modus, Delay-Send und Reverb-Send. Die fünf
  DIST-Werte bleiben im Sound gespeichert (Speicherformat unverändert) und wirken wieder, wenn jemand mit 1 baut.
- Anhören: `make jp6dist-ab` rendert jedes JP-6-Preset mit (`build/jp6dist_ab/an`) und ohne (`build/jp6dist_ab/aus`).
  Ohne die Distortion fällt auch ihre Laufzeit weg, deshalb weichen auch Presets mit DIST OFF um ein paar Samples ab.
- Der Baustein `bausteine/jp6` baut mit `EL_JP6_DIST=1` und bleibt so bitgleich mit der Vorlage (ADR 0048). JP-6 solo
  bindet ohnehin `dist_aus.c`.
- **Distortion-Send: TUBE zuerst.** Der Regler PRESETS (HOME + EDIT) geht jetzt OFF → TUBE → OD → DIST → RAT
  (`fx_dist_mode_step` in `engine/fx.c`). Startwert bei einem neuen Set ist TUBE (`fx_init`). Die gespeicherten
  Nummern (`DIST_*` in `engine/dist.h`) bleiben gleich. Ein gespeichertes Set behält also seinen Typ, und es muss nichts
  umgerechnet werden. Nur die Reihenfolge am Regler ist neu.

## Alternativen

- `dist.c` aus dem Gerätebuild entfernen: Das geht nicht, der Send DIST braucht dieselbe Distortion.
- Die DIST-Regler auf der JP-6-Seite lassen: Sie würden nichts bewirken. Was man dreht, soll man hören.
- Die Typen-Nummern umsortieren und beim Laden umrechnen: Das kostet eine neue Speicherversion, und das Ergebnis ist
  dasselbe. Die Reihenfolge am Regler genügt.

## Folgen

- JP-6-Sounds mit eigener Distortion klingen in FM1-Electro ohne sie. Wer Verzerrung will, nimmt den Send DIST des Parts.
- Etwas weniger Last je JP-6-Part (keine Distortion je Part im Audio-Interrupt).
- Host-Test `ui_sim`: Der Editor erwartet die DIST-Regler nur noch bei `EL_JP6_DIST=1`. Er prüft auch die Reihenfolge
  am Regler (TUBE OD DIST RAT).

## Verlauf

- 2026-11-29: angelegt und umgesetzt (Bau-Chat-Vertretung), FEATURES N32, für FM1-Electro 0.5.7-alpha.
- 2026-11-30: Update 0.5.6 → 0.5.7 im Emulator geprüft (ADR 0058, Nachweis). Jeder gespeicherte Typ (OFF/OD/DIST/
  RAT/TUBE) bleibt derselbe. Ein JUPI-6-Sound mit eigener Verzerrung lädt und spielt ohne sie.
- 2026-11-30: Status auf „vorgeschlagen“ zurückgesetzt (Wunsch des Nutzers: neue Entscheidungen bleiben vorgeschlagen, bis er sie am Ende bestätigt).
