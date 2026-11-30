# 0059: FM1-Electro schreibt nur in seinen eigenen Bereich, kein Eintrag im Verzeichnis

- **Status:** vorgeschlagen (bis zur Bestätigung des Nutzers; Wunsch des Nutzers: nie in den Pool der anderen Firmwares schreiben)
- **Stand:** 2026-11-30

## Kontext

ADR 0056 gibt den Solo- und Kombi-Firmwares ein Verzeichnis (0xA7000) und einen Pool (0xA8000–0xDFFFF). Den Bereich von
FM1-Electro (0x97000–0x9EFFF) lesen sie nur, schreiben ihn aber nie. Umgekehrt muss FM1-Electro das Verzeichnis und den
Pool in Ruhe lassen. Außerdem stand die Frage im Raum, ob FM1-Electro einen eigenen Eintrag im Verzeichnis bekommt.

## Befund

- **Code:** FM1-Electro speichert nur über `fm1_flash_read/erase/write` (`fm1/el_app.c`). Diese Funktionen sind auf
  `EL_STORE_AT` = `SLOTS_AT` = 0x97000 und 8 Sektoren begrenzt. Die übrigen Speicher der Plattform (`settings_save`,
  `blob_save`, `slot_save`) ruft FM1-Electro nicht auf. Dazu kommt das Update-Fenster 0xE0000–0xE4FFF (`ota.c`:
  Lader-Ablage und UPDATA-Satz), das alle Firmwares teilen.
- **Emulator** (`fm1-emu`, `FM1_FLASH_TRACE=1`, 9 s mit PLAY, Noten, STOP, dreimal SAVE, REC, STOP). Gelöscht wurden
  0x99000–0x9E000 und 0xE0000–0xE4000 (Reste der Lader-Ablage beim Start), geschrieben nur 0x99000–0x9D000. Im
  Verzeichnis und im Pool wurde nichts gelöscht oder geschrieben. Befehl:
  `FM1_FLASH_TRACE=1 FM1_FLASH_UNDER=random fm1-emu --fwsc <paket> --ms 9000 --quiet --keys '800:PLAY,1200:n7,1400:k12,2500:PLAY,3500:SAVE,4500:SAVE,5000:SAVE,6000:REC,6200:n7,6600:REC,7000:PLAY,7600:PLAY'`,
  dann die Zeilen `flash cmd 20` (Löschen) und `flash cmd 02` (Schreiben) auswerten.

## Entscheidung

- **Absichern:** `tools/build_platform.py` baut mit `EL_STORE_SECT=8`. Damit lässt `store.h` den Flash-Treiber nur
  noch 0x97000–0x9EFFF und das Update-Fenster beschreiben (`FL_RANGE_OK`); alles andere verweigert er. `_Static_assert`s
  in `store.h` und `fm1/el_app.c` brechen den Build ab, wenn der Bereich oder das Update-Fenster ins Verzeichnis oder in
  den Pool reicht.
- **Kein Eintrag im Verzeichnis.** Der feste Bereich bleibt. ADR 0056 hält ihn ohnehin für FM1-Electro frei. Ein Umzug
  in den Pool würde 8 seiner 56 Sektoren kosten (47 sind schon belegt, die 808-Kombis kommen dazu) und eine Übernahme mit
  Stromausfall-Risiko brauchen. Gewonnen wäre nur, dass FM1-Electro bei MEMORY FULL mit Namen in der Liste steht.
- Die gespeicherten Grooves bleiben, wo sie sind; beim Update geht nichts verloren (ADR 0038).

## Alternativen

- Eintrag im Verzeichnis mit Umzug in den Pool: siehe oben, mehr Risiko als Nutzen.
- Eintrag im Verzeichnis, der auf den festen Bereich zeigt: Das sieht ADR 0056 nicht vor (Bereiche liegen im Pool).
  Andere Firmwares könnten ihn falsch lesen.

## Folgen

- Ältere Pakete der Solo-Firmwares (vor ADR 0056) beschreiben 0x97000 weiterhin. Wer sie installiert, kann FM1-Electros
  Speicher verlieren. Die neuen Pakete tun das nicht.
- Braucht FM1-Electro einmal mehr als 8 Sektoren: Bis zum Verzeichnis liegen noch 8 Sektoren (0x9F000–0xA6FFF). Sie sind
  aber die hintere Hälfte des alten 16-Sektor-Journals, das die neueren Solo-Firmwares bei der Übernahme noch lesen
  (ADR 0056). Erst prüfen, dann `EL_STORE_BYTES` und `EL_STORE_SECT` gemeinsam ändern. Die Live-Schleifen (ADR 0058)
  passen noch in die 8 Sektoren.

## Verlauf

- 2026-11-29: angelegt (Bau-Chat-Vertretung), geprüft im Emulator, abgesichert für 0.5.7-alpha.
- 2026-11-29: Folgen berichtigt: bis zum Verzeichnis sind 8 Sektoren frei, nicht 16, und sie gehören zum alten Journal.
- 2026-11-30: Status auf „vorgeschlagen“ zurückgesetzt (Wunsch des Nutzers: neue Entscheidungen bleiben vorgeschlagen, bis er sie am Ende bestätigt).
