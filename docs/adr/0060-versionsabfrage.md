# 0060: FM1-Electro: Versionsabfrage cmd 0x12 für den Web-Installer

- **Status:** angenommen (Wunsch des Nutzers)
- **Stand:** 2026-11-29

## Kontext

Der Web-Installer (ADR 0054) fragt nach dem Verbinden mit cmd 0x12 die Version der laufenden Firmware ab. So zeigt er
„installiert“ bzw. „Update“. Das Gerüst der Solo-Firmwares beantwortet die Abfrage schon
(`bausteine/varianten/gemeinsam/platform/firmware/src/ota.c`). FM1-Electro hat eine eigene Kopie der Plattform
(`platform/`) und schwieg bisher. Der Installer zeigte dann „Version unbekannt“ und schlug nie ein Update vor.

## Entscheidung

- `platform/firmware/src/ota.c` ist jetzt wieder gleich der Fassung des Gerüsts. Die App beantwortet cmd 0x12 mit
  `APP_VER "\0" APP_DATE ["\0" APP_PKG]` (höchstens 32 Byte). Der Update-Lader antwortet nicht.
- `tools/build_platform.py` setzt `APP_DATE` (Build-Tag, überschreibbar mit `EL_APP_DATE`). Den Paketnamen
  `APP_PKG="FM1_ELECTRO"` setzt es nur, wenn alles in 32 Byte passt; bei „0.5.7-alpha“ sind das 34 Byte, also kein
  Paketname. Der Installer erkennt FM1-Electro dann an der Kennung FM-1_96Y. Die Kennung hat nur FM1-Electro, das reicht
  (`installedName` in `web/installer/logik.js`).
- Bauen auf dem Mac: `python3 bausteine/varianten/gemeinsam/tools/mac_docker.py "$PWD" tools/build_platform.py` (mit
  `JIELI_TOOLCHAIN`, `AC79_SDK`). Der Shim hängt das ganze Repository in Docker ein. `build_platform.py` allein hängt nur
  `platform/` ein und findet `engine/` nicht.

## Alternativen

- Den Paketnamen kürzen (z. B. „ELECTRO“): Dann stimmt er nicht mit dem Listennamen `FM1_ELECTRO` überein, und der
  Installer würde ihn nicht zuordnen. Die Kennung genügt.

## Folgen

- Ab 0.5.7-alpha zeigt der Installer die installierte Version von FM1-Electro. Ältere Fassungen bleiben „unbekannt“.
- Ändert jemand `ota.c` im Gerüst, sollte er die Kopie in `platform/` mitziehen (oder umgekehrt).

## Verlauf

- 2026-11-29: angelegt und umgesetzt (Bau-Chat-Vertretung), FEATURES P19, für 0.5.7-alpha.
