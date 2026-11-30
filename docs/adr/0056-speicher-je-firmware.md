# 0056: Speicher je Firmware

- **Status:** angenommen (vom Nutzer bestätigt am 30.11.2026)
- **Stand:** 2026-11-30 (umgesetzt in den Gerüst-Firmwares, JX-8P, MKS-50 und DK808; Host-Test, Emulator A→B→A und Update-Nachweis je Firmware; am Gerät ungeprüft)

## Kontext

Mit dem Web-Installer wechselt man zwischen den Firmwares (SH-101 → JX-8P → SH-101). Alle legten ihre Daten an dieselben
Orte der Plattform: Journal (16 Sektoren ab `SLOTS_AT` 0x97000), Blobs 0xF4000.., Einstellungen 0xFC000. Eine andere
Firmware startete leer (fremder STORE_MAGIC) und überschrieb den Bereich beim ersten Speichern.

**Fund:** FM1-Electros Speicher liegt ebenfalls ab `SLOTS_AT` (8 Sektoren, `fm1/el_app.c`). Das Journal jeder
Gerüst-, JX- und MKS-Firmware überschrieb ihn also bisher, und umgekehrt.

## Präzisierung des Nutzers (30.11.2026)

Erhalten bleiben **muss** etwas nur bei Updates derselben Firmware, dann aber alles: eigene Sounds, Sets, Patterns,
Schleifen und Einstellungen (letzter Stand). Beim Wechsel zwischen verschiedenen Firmwares muss nichts erhalten bleiben.
Diese Lösung leistet beides (sie behält auch beim Wechsel alles) und bleibt deshalb unverändert; das Behalten beim Wechsel
ist eine Zugabe, kein Muss. Wird der Platz einmal knapp, darf sie in diese Richtung vereinfacht werden.

## Entscheidung

- **Nur FM-1, nur angemeldete Firmwares** (`STORE_DIR`; Gerüst-Varianten mit `gm_ui.c` von selbst, DK808 mit
  `GM_STORE_DIR`, JX-8P und MKS-50 in ihrer `*_app.c`). `store.h` erlaubt dann nur noch das Update-Fenster und
  0xA7000–0xDFFFF; die alten Orte werden nur gelesen, der FM1-Electro-Bereich (0x97000–0x9EFFF) nie beschrieben.
- **Verzeichnis** 0xA7000: 128 Einträge zu 32 Byte (STORE_MAGIC, Paketname `APP_PKG`, Bereich, Blob-Maske,
  Journal-Sektoren, CRC, Zustand). Einträge werden nur angehängt; der Zustand ändert sich nur durch Bitlöschen
  (beansprucht → bereit → frei). Ein Stromausfall lässt höchstens einen halben Eintrag (CRC falsch, zählt nicht) oder
  eine beanspruchte Kopie (wird beim nächsten Start wiederholt). Reste ohne gültigen Eintrag (Werkszustand) werden
  einmal gelöscht.
- **Pool** 0xA8000–0xDFFFF (56 Sektoren): je Firmware ein Bereich = 4 Journal-Sektoren + je benutztem Blob ein Sektor.
  `blob_load/blob_save` bleiben, wie sie sind, und landen im eigenen Bereich; die Apps ändern nur
  `JR_AT` → `STORE_JR_AT`, `JR_SECT` → `STORE_JR_SECT`. Die Plattform öffnet den Bereich beim Start
  (`platform.c` `store_boot`, Modul `store_dir.h`).
- **Übernahme beim ersten Start:** die eigenen alten Blobs (Kopf mit eigenem STORE_MAGIC) und der neueste gültige Satz
  des alten Journals (eigenes `JR_MAGIC`, Satzlänge 512 bzw. 320 bei MKS-50). Daten zuerst, Kopf zuletzt; „bereit“
  erst nach der Kopie.
- **Wachsen:** braucht eine Fassung einen Blob mehr, kommt ein neuer Bereich, Journal und Blobs werden kopiert, dann
  wird der alte frei.
- **Voll:** kein freier Lauf: beim Start `MEMORY FULL`; OCT −/+ wählt eine andere Firmware (Name aus dem
  Verzeichnis), SAVE zweimal gibt ihren Bereich frei, HOME startet ohne Speichern (Treiber verweigert dann alles).
- **Belegung heute:** SH-101 7, MKS Ultra 7, JP-6 7, JXSH 8, JX-8P 8, MKS-50 8, DK808 2 Sektoren = 47 von 56. Die
  808-Kombis kommen dazu; dann wird es voll, MEMORY FULL greift.

## Nachweis: Update derselben Firmware (30.11.2026)

Im Emulator mit `FM1_FLASH_STATE` (der Datenbereich bleibt von Lauf zu Lauf): die vorige veröffentlichte Fassung
aufspielen, eigenen Sound speichern (SAVE lang, SAVE), Pattern im Step-Sequencer aufnehmen, eine Schleife (LOOP)
aufnehmen, Oktave ändern (letzter Stand), bei JX-8P/MKS-50 dazu ein Set speichern; dann die aktuelle Fassung darüber.
Geprüft wurde zweimal: auf Datenebene (Nutzdaten der alten Orte gleich denen im eigenen Bereich, Journal-Satz gleich)
und am Display (Sound mit `USER`, `STEPS 2`, `OCT+1`, Schleife mit 1 Takt läuft, Set 01).

| Firmware | vorher → nachher | eigener Sound | Set | Pattern | Loop | letzter Stand |
| --- | --- | --- | --- | --- | --- | --- |
| SH-101 | 0.1.6 → 0.1.8 | ✓ | – (keine Sets) | ✓ | ✓ | ✓ |
| JX + SH | 0.1.4 → 0.1.6 | ✓ | – (keine Sets) | ✓ | ✓ | ✓ |
| JP-6 | 0.1.4 → 0.1.6 | ✓ | – (keine Sets) | ✓ | ✓ | ✓ |
| MKS Ultra | 0.1.3 → 0.1.5 | ✓ | – (keine Sets) | ✓ | ✓ | ✓ (siehe unten) |
| JX-8P | 0.2.8 → 0.3.0 | ✓ | ✓ | ✓ | ✓ | ✓ |
| MKS-50 | 0.2.8 → 0.2.9 | ✓ | ✓ | ✓ | ✓ | ✓ |

✓ = nachher gleich wie vorher (Datenebene) und am Display sichtbar. Die Bank des JX + SH war vorher leer und ist es
nachher auch. Fehlendes wurde nicht gefunden; nichts neu gebaut außer den vier Gerüst-Paketen aus dem aktuellen main.

**Nebenbefund MKS Ultra (kein Speicherfehler):** Der Startsound „041 Lead 6 short …“ ist mono mit eingeschaltetem
Arpeggiator des Presets. Nach dem Loslassen bleibt dessen Stimme offen (der Kern setzt beim Ende des Arps im Mono-Betrieb
Stimme 0 nicht zurück, `vm_reset_all`; der C-Kern ist bitgleich zur Vorlage). Solange sie klingt, ist keine Spielpause,
und Folgen, Schleifen und der letzte Stand werden nicht gesichert (SAVE für Sounds geht). Mit einem anderen Sound
(hier MICRO TICK) geht alles. Ob das gewollt ist oder behoben wird, entscheidet der Nutzer (Klang, ADR 0006).

Werkzeug: Tasten mit `--keys`; im Emulator ist `enc0` SELECT, `enc2`–`enc5` KNOB 1–4, `enc6` PRESETS.

## Alternativen

- Feste Bereiche je Firmware: zu wenig Platz für alle (56 Sektoren), Größe je Firmware verschieden.
- „gelöscht = frei“ ohne Verzeichnis: Reste und gelöschte Journal-Sektoren sähen frei aus; ein Stromausfall könnte
  fremde Daten verwaisen lassen.
- Alte Orte weiter beschreiben: verletzt „fremde Daten nie überschreiben“ (FM1-Electro, ältere Pakete).

## Folgen

- Ältere Pakete (vor ADR 0056) schreiben weiter an die alten Orte; die neuen lesen dort nur.
- Das Verzeichnis fasst 128 Einträge (Neuanlagen und Wachstum); danach meldet eine neue Firmware MEMORY FULL.
  Verdichten ist nicht vorgesehen.
- Emulator: `FM1_FLASH_STATE=datei` trägt den Datenbereich von Lauf zu Lauf (Patch in `tools/fm1-emu`).
- Host-Test `gemeinsam/platform/firmware/src/test_store_dir.c` (`make -C bausteine test`): Übernahme, A/B/A,
  voll und freigeben, Wachsen, Reste, Stromausfall an jeder Stelle (≈ 37 000 Fälle), nie ein Schreibzugriff außerhalb.

## Verlauf

- 2026-11-29: angelegt (sh101-Chat), Auftrag des Koordinators nach Wunsch des Nutzers
- 2026-11-29: Gegenseite FM1-Electro geprüft und abgesichert (ADR 0059): schreibt nur 0x97000–0x9EFFF und das Update-Fenster, kein Eintrag im Verzeichnis.
- 2026-11-30: Präzisierung des Nutzers (Muss nur bei Updates derselben Firmware, dann alles; Wechsel kein Muss), Lösung bleibt. Update-Nachweis je Firmware im Emulator (Tabelle); Pakete SH101 0.1.8, JXSH 0.1.6, JP6 0.1.6, MKSULTRA 0.1.5 aus main neu gepackt (sh101-Chat).
