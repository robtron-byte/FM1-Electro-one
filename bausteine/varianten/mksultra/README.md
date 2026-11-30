# MKS Ultra solo

Der Baustein [`../../mksultra`](../../mksultra/) (Alpha Juno / MKS-50 „Ultra“) als Firmware für das M-VAVE FM-1, auf dem
Gerüst [`../gemeinsam`](../gemeinsam/). Entscheidung und Messungen: [ADR 0045](../../../docs/adr/0045-mksultra-solo.md),
3 Stimmen: [ADR 0061](../../../docs/adr/0061-alpha-ultra-3-stimmen.md).

| | |
|---|---|
| Firmware | `firmware/MKSULTRA-0.2.0-alpha.fwsc` (ALPHA ULTRA, Kennung FM-1_93), `check.sh` ok |
| Klang | 3 Stimmen, VCF 2×, DCO 1×, dazu gleich klingend FASTDIV und SATTAB (ADR 0061) |
| Last | Emulator, dichtester Fall Stringer mit 3 Tasten, Delay und Hall: Kern 1 66,5 %, Kern 0 68,1 % |
| A/B | `MKU_DCO1X=0 MKU_AB=1 python3 tools/build.py` → `build/MKSULTRA-ab-…`: DCO 2× zum Anhören (Kern 1 ~80 %) |
| Messbau | `GM_EXTRA_CFLAGS="-DMKU_LAST=<Preset 0–5>"` (Last), `-DMKU_PROF` (Stimmen auf Kern 0 für `FM1_COST_DUMP`); nie ins Paket |
| Presets | USER (eigene Presets 1–6) vorn, dann Bank A, Bank B, MKS, emptyvessel (213); INIT = `default` der Vorlage |
| Am Gerät | nicht geprüft |

Kern 1 rechnet die Stimmen (Block N), Kern 0 die Master-Kette (Block N−1): bitgleich mit dem Baustein, 1,45 ms später.
Effekte, Arpeggiator und Akkorde sind die des Bausteins; der Sequencer (REC/SEQ) kommt aus dem Gerüst.

## Bedienung

Raster wie alle Firmwares aus fm1-synths: KNOB 1–4 = vier Felder, SELECT = Seite, PRESETS = Sound, Taste tippen = Seiten,
halten = vier wichtigste Werte. Regler 0..100 (Schalter mit ihren Stufen). Seiten: HOME (PLAY, PERFORM), EDIT (DCO, DCO 2,
DCO MOD, VCF, VCF 2, VCF 3, SPECIAL, SPECIAL 2, UNISON), ENV (ENV, ENV 2 mit Bild, VCA), LFO (LFO, LFO 2, CONTROL, GLIDE),
FX (CHORUS + EQ, DELAY, DELAY 2, REVERB), ARP (Arp des Bausteins), SEQ, GLO (TEMPO, VOICES, SYSTEM), SEL (Soundliste).
Eigene Sounds: 36 Plätze (SAVE).

## Bauen

```sh
JIELI_TOOLCHAIN=~/.jieli/toolchain AC79_SDK=~/fw-AC79_AIoT_SDK python3 bausteine/varianten/mksultra/tools/build.py
tools/fm1-emu/check.sh ~/fm1-emu $PWD/bausteine/varianten/mksultra/build/mksultra.fwsc $PWD/bausteine/varianten/mksultra/build/dinghy.elf
```

Last im Emulator: `mku_meas` (Takte des letzten Blocks: Stimmen Kern 1, Master Kern 0, Spitzen) per `--dump` lesen.
