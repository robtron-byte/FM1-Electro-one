# 0056: Speicher je Firmware

- **Status:** vorgeschlagen
- **Stand:** 2026-11-29 (umgesetzt in den Gerüst-Firmwares, JX-8P, MKS-50 und DK808; Host-Test und Emulator; am Gerät ungeprüft)

## Kontext

Mit dem Web-Installer wechselt man zwischen den Firmwares (SH-101 → JX-8P → SH-101). Alle legten ihre Daten an dieselben
Orte der Plattform: Journal (16 Sektoren ab `SLOTS_AT` 0x97000), Blobs 0xF4000.., Einstellungen 0xFC000. Eine andere
Firmware startete leer (fremder STORE_MAGIC) und überschrieb den Bereich beim ersten Speichern.

**Fund:** FM1-Electros Speicher liegt ebenfalls ab `SLOTS_AT` (8 Sektoren, `fm1/el_app.c`). Das Journal jeder
Gerüst-, JX- und MKS-Firmware überschrieb ihn also bisher, und umgekehrt.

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
