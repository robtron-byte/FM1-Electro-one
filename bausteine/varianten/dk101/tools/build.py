#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Kombi 808 + 101 (ADR 0049): JIELI_TOOLCHAIN=~/.jieli/toolchain AC79_SDK=~/fw-AC79_AIoT_SDK python3 tools/build.py
Ergebnis: build/DK101-<VERSION>.fwsc. Die 808 aus varianten/dk808/app, der SH-101 aus bausteine/sh101.
DK_LAST=1: Messmuster (808 wie solo, dazu SH-101 im schwersten Fall); GM_EXTRA_CFLAGS z. B. -DDK_K1_MASK=… -DDK_LAST_PUNCH=0."""
import os
import sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]
V = R.parent
B = V.parent
G = V / "gemeinsam"
D = V / "dk808" / "app"
sys.path.insert(0, str(G / "tools"))
import build as g   # noqa: E402

LAST = os.environ.get("DK_LAST", "0")
SH101 = ["-DSH101_LADDER_2X=1",   # Ladder 2× statt 4× (Last; SH-101 solo bleibt 4×, ADR 0049)
         "-DSH101_FLOAT=1", "-DSH101_FASTMATH=1", "-DSH101_WITH_POLY=0", "-DSH101_WITH_ARPSEQ=0",
         '-DSH101_TABLES=__attribute__((section(".pool")))']
# 808 in den Kombis (ADR 0049): BD SD RS CP CB CY OH CH, LT/HT (die zehn schwarzen Tasten); ohne Congas, LG, CL, MA, MT
MASK = "-DDK808_INSTRUMENTS=(DK808_MASK_ALL&~((1u<<DK_MT)|(1u<<DK_MC)|(1u<<DK_LC)|(1u<<DK_HC)|(1u<<DK_LG)|(1u<<DK_CL)|(1u<<DK_MA)))"
g.build(dict(name="DK101", root=R, app=R / "app" / "dk101_app.c",
             dsp=[B / "dk808" / "dk808.c", B / "dk808" / "dk808_bs.c", D / "dk_beat.c", B / "sh101" / "sh101.c",
                  G / "shared" / "fx" / "syn_fx.c", G / "fx" / "gm_dist.c"],
             flash=[G / "fx" / "gm_dist_tab.c"],
             double=[B / "sh101" / "sh101.c"],
             inc=[R / "app", D, B / "dk808", B, G / "fx", B.parent / "sdk_include"],
             defs=SH101 + ["-DGM_ANIM=1", "-DDK_ANIM_NAME=\"DRUM-808 + MONO-101\"",   # Pixel-Figur (ADR 0062, U17)
                            "-DDK808_FLOAT=1", MASK, "-DDB_RAM=1", "-DDB_COMBO=1", "-DDK_PUNCH=1", "-DDK_PUNCH_SET=(1u|8u|16u|32u|64u)", "-DDK_PUNCH_ONE=1",   # Punch-ins STUTTER, REPEAT, DELAY, BITCRUSH, PHASER (Nutzer 30.11., ADR 0049)
                             "-DDK_K1_MASK=(DK808_MASK_ALL&~((1u<<DK_BD)|(1u<<DK_SD)|(1u<<DK_CP)))",   # Kern 0: SH-101, BD SD CP (RS auf Kern 1, 0.1.3); Kern 1: der Rest (ADR 0049)
                            f"-DDK_LAST={LAST}", "-DSYN_FX_DLY_MAX_S=0.6f", "-DGM_DIST_ROM=1",
                                   # Speicher wie JXSH: Hall-Diffusoren ins RAMTEXT, Bildpuffer ins NOINIT
                                   "-DSYN_FX_DIFF_ATTR=__attribute__((section(\".ram_bss.rvdiff\")))", "-DCV_SECTION=\".noinit.cv\""],
             product="FM-1_910", prefix="FM-1_91", screen="808+101", colour=0xFBC0, family="DK101",
             store_magic=0x31303144))   # "D101"
