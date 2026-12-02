# 0065: Batterieanzeige in jeder Firmware

- **Status:** angenommen (Wunsch des Nutzers, über den Koordinator 02.12.2026)
- **Stand:** 2026-12-02 (Baustein `gm_batt.h` im Gerüst; Emulator mit Testwerten; am Gerät ungeprüft)

## Kontext

„In jede Firmware eine kleine Batterieanzeige, wirklich nur klein, auf jeder Seite zu sehen. Sie ändert sich, wenn ein
Kabel drin steckt, sodass man sieht, dass geladen wird. Sie blinkt, wenn die Batterie fast leer ist.“

Messbar ist die Akkuspannung an PB1 über einen Teiler (`fm1_adc_read(FM1_ADC_BATT)`, 10 Bit). Das Teilerverhältnis ist
weder im Repository noch in der Plattform von FM1 Open dokumentiert. Die Schwellen der Original-Firmware stehen aber in
fm1-x0x (github.com/charlesvestal/fm1-x0x, GPL-3.0, `firmware/src/app/plat_fm1.c`; dieselben nutzen melodee und dxsloop,
Fund des Koordinators im Firmware Hub): roh ≥ 591 drei Striche (voll), ≥ 561 zwei, ≥ 531 einer, darunter leer; dort
geglättet mit `raw += (b − raw) / 32`; eine Ladeleitung gibt es auch dort nicht, ein USB-Host gilt als „USB POWER“. Den Ladezustand meldet der AC79 in PMU-Registern
(SDK: `CHARGE_FULL_FLAG_GET`, `P3_LDO5V_CON`, `asm/p33.h`), die nur über den P33-Bus des SDK erreichbar sind; die eigene
Plattform spricht ihn nicht.

## Entscheidung

- **Baustein** `bausteine/varianten/gemeinsam/app/gm_batt.h`, nur Bedienkern, nie im Audio. `gm_batt_poll(now, usb)`
  misst höchstens alle 3 s (8 Lesungen, geglättet mit 1/4 je Messung; langsamer als fm1-x0x, damit der Anstieg beim
  Laden nach etwa einer Minute sichtbar wird). Stand in `gm_batt` (`valid`, `pct`, `level`, `charging`, `low`, `raw`).
- **Schwellen** wie die Original-Firmware (über fm1-x0x): `GM_BATT_RAW_3` 591 (voll, 3 Striche), `GM_BATT_RAW_2` 561,
  `GM_BATT_RAW_1` 531 (darunter leer); Prozent linear 531 → 0 %, 620 (`GM_BATT_RAW_100`) → 100 %, begrenzt. Alle als
  Konstanten; die Seite SYSTEM zeigt den Rohwert (`BAT`) zum Prüfen am Gerät.
- **Laden** = ein USB-Host ist da (`usb_host_live()` in `platform/firmware/src/usb.c`: aufgezählt, nicht im Ruhezustand)
  oder die Spannung steigt (≥ 3 Rohwerte in 60 s). Ein reines Ladegerät erkennt nur der Anstieg (verzögert).
- **Symbol** 13 × 7 Pixel (`gm_batt_draw(x, y, now)`, mit `GM_BATT_DRAW` und den Zeichenfunktionen des Gerüsts):
  Rahmen und Pol, 3 Striche wie das Original; lädt: grün, die Striche laufen durch; leer (unter 531): rot, blinkt
  mit 1 Hz.
- **Gerüst:** unter dem Kopf rechts (x 225, y 24), frei von Reitern, Stimmenbalken und `EDITED`.
- **Andere Bedienungen** (FM1-Electro, JX-8P, MKS-50, DK808, DK101): `gm_batt_poll` aufrufen und `gm_batt` lesen bzw.
  mit eigenen Zeichenfunktionen `GM_BATT_DRAW` setzen (braucht `R`, `FRAME`, `T_GREEN`, `T_DIM`, `RGB`).
- **Emulator** (kein Akku): ungültige Werte (außerhalb 200…1000) → keine Anzeige. Testwerte: `-DGM_BATT_TEST=<Prozent>`,
  `-DGM_BATT_TEST_CHG=1`.

## Alternativen

- P33-Bus nachbauen und die Ladebits lesen: genauer, aber ein neuer Treiber ohne Gerät zum Prüfen.
- Prozent als Zahl: zu groß für „wirklich nur klein“.

## Folgen

- Die Schwellen stammen aus der Original-Firmware; die Prozentangabe darüber ist eine Schätzung (620 = 100 %).
- Ohne USB-Host zeigt das Laden erst nach etwa einer Minute.

## Verlauf

- 2026-12-02: angelegt (sh101-Chat), Baustein früh gepusht für die anderen Chats.
- 2026-12-02: Nummer 0064 → 0065 (0064 hatte die Bau-Chat-Vertretung schon für FM1-Electro vergeben).
- 2026-12-02: Schwellen der Original-Firmware über fm1-x0x (591/561/531, 3 Striche, leer rot blinkend), statt der Annahme 1:2.
- 2026-12-02: eingebaut in die eigenen Oberflächen (jx8p-Chat): DRUM-808 0.2.6 und DRUM-808 + MONO-101 0.1.5 in der
  Kopfzeile zwischen Tempo und PLAY (x 189, y 21), Rohwert „BAT“ in HOME unten rechts; POLY-8P 0.3.2 rechts unten über OCT
  (x 222, y 218; oben stehen die vier Parts, die Seitenpunkte reichen bis x 173), Rohwert auf SYSTEM oben rechts.
