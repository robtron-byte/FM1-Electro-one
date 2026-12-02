# 0065: Batterieanzeige in jeder Firmware

- **Status:** angenommen (Wunsch des Nutzers, über den Koordinator 02.12.2026)
- **Stand:** 2026-12-02 (Baustein `gm_batt.h` im Gerüst; Emulator mit Testwerten; am Gerät ungeprüft)

## Kontext

„In jede Firmware eine kleine Batterieanzeige, wirklich nur klein, auf jeder Seite zu sehen. Sie ändert sich, wenn ein
Kabel drin steckt, sodass man sieht, dass geladen wird. Sie blinkt, wenn die Batterie fast leer ist.“

Messbar ist die Akkuspannung an PB1 über einen Teiler (`fm1_adc_read(FM1_ADC_BATT)`, 10 Bit). Das Teilerverhältnis ist
weder im Repository noch in der Plattform von FM1 Open dokumentiert. Den Ladezustand meldet der AC79 in PMU-Registern
(SDK: `CHARGE_FULL_FLAG_GET`, `P3_LDO5V_CON`, `asm/p33.h`), die nur über den P33-Bus des SDK erreichbar sind; die eigene
Plattform spricht ihn nicht.

## Entscheidung

- **Baustein** `bausteine/varianten/gemeinsam/app/gm_batt.h`, nur Bedienkern, nie im Audio. `gm_batt_poll(now, usb)`
  misst höchstens alle 3 s (8 Lesungen, gleitend geglättet), rechnet Prozent (linear zwischen `GM_BATT_RAW_EMPTY` und
  `GM_BATT_RAW_FULL`) und 0–4 Striche. Stand in `gm_batt` (`valid`, `pct`, `level`, `charging`, `low`, `raw`).
- **Grenzen** als Konstanten zum Nachstellen: Annahme Teiler 1:2 und 3,3 V Referenz → voll 644 (≈ 4,15 V), leer 527
  (≈ 3,40 V). Die Seite SYSTEM zeigt den Rohwert (`BAT`), damit man am Gerät voll und fast leer abliest.
- **Laden** = ein USB-Host ist da (`usb_host_live()` in `platform/firmware/src/usb.c`: aufgezählt, nicht im Ruhezustand)
  oder die Spannung steigt (≥ 3 Rohwerte in 60 s). Ein reines Ladegerät erkennt nur der Anstieg (verzögert).
- **Symbol** 13 × 7 Pixel (`gm_batt_draw(x, y, now)`, mit `GM_BATT_DRAW` und den Zeichenfunktionen des Gerüsts):
  Rahmen und Pol, Füllung in 4 Stufen; lädt: grün, die Füllung läuft durch; unter 10 %: rot, blinkt mit 1 Hz.
- **Gerüst:** unter dem Kopf rechts (x 225, y 24), frei von Reitern, Stimmenbalken und `EDITED`.
- **Andere Bedienungen** (FM1-Electro, JX-8P, MKS-50, DK808, DK101): `gm_batt_poll` aufrufen und `gm_batt` lesen bzw.
  mit eigenen Zeichenfunktionen `GM_BATT_DRAW` setzen (braucht `R`, `FRAME`, `T_GREEN`, `T_DIM`, `RGB`).
- **Emulator** (kein Akku): ungültige Werte (außerhalb 200…1000) → keine Anzeige. Testwerte: `-DGM_BATT_TEST=<Prozent>`,
  `-DGM_BATT_TEST_CHG=1`.

## Alternativen

- P33-Bus nachbauen und die Ladebits lesen: genauer, aber ein neuer Treiber ohne Gerät zum Prüfen.
- Prozent als Zahl: zu groß für „wirklich nur klein“.

## Folgen

- Die Grenzen stimmen erst nach dem Ablesen am Gerät; bis dahin ist die Anzeige eine Schätzung.
- Ohne USB-Host zeigt das Laden erst nach etwa einer Minute.

## Verlauf

- 2026-12-02: angelegt (sh101-Chat), Baustein früh gepusht für die anderen Chats.
- 2026-12-02: Nummer 0064 → 0065 (0064 hatte die Bau-Chat-Vertretung schon für FM1-Electro vergeben).
