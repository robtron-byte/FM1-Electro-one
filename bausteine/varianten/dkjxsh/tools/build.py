#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Kombi 808 + 101 + JX (ADR 0049): JIELI_TOOLCHAIN=~/.jieli/toolchain AC79_SDK=~/fw-AC79_AIoT_SDK python3 tools/build.py
Ergebnis: build/DKJXSH-<VERSION>.fwsc. Die 808 aus varianten/dk808/app, der SH-101 aus bausteine/sh101.
DK_LAST=1: Messmuster (808 wie solo, dazu SH-101 im schwersten Fall); GM_EXTRA_CFLAGS z. B. -DDK_K1_MASK=… -DDK_LAST_PUNCH=0."""
import os
import sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]
V = R.parent
B = V.parent
G = V / "gemeinsam"
D = V / "dk808" / "app"
JX = V / "jx8p" / "engine"
POOL = os.environ.get("JX_POOL", "3")
sys.path.insert(0, str(G / "tools"))
import build as g   # noqa: E402

LAST = os.environ.get("DK_LAST", "0")
SH101 = ["-DSH101_LADDER_2X=1",   # Ladder 2× statt 4× (Last; SH-101 solo bleibt 4×, ADR 0049)
         "-DSH101_FLOAT=1", "-DSH101_FASTMATH=1", "-DSH101_WITH_POLY=0", "-DSH101_WITH_ARPSEQ=0",
         '-DSH101_TABLES=__attribute__((section(".pool")))']
# 808 in 808 + 101 + JX (ADR 0049): BD SD RS CP CB CY OH CH; ohne Toms, Congas, LG, CL, MA
MASK = "-DDK808_INSTRUMENTS=(DK808_MASK_ALL&~((1u<<DK_LT)|(1u<<DK_HT)|(1u<<DK_MT)|(1u<<DK_MC)|(1u<<DK_LC)|(1u<<DK_HC)|(1u<<DK_LG)|(1u<<DK_CL)|(1u<<DK_MA)))"
g.build(dict(name="DKJXSH", root=R, app=R / "app" / "dkjxsh_app.c",
             dsp=[B / "dk808" / "dk808.c", B / "dk808" / "dk808_bs.c", D / "dk_beat.c", B / "sh101" / "sh101.c",
                  G / "shared" / "fx" / "syn_fx.c", G / "fx" / "gm_dist.c"],
             flash=[JX / "jx.c", JX / "jx_presets.c",   # (jx.c: Klangcode per EL_DSP_CODE im SRAM, der Rest im Flash)
                   G / "fx" / "gm_dist_tab.c"],
             double=[B / "sh101" / "sh101.c"],
             inc=[R / "app", D, B / "dk808", B, JX, G / "shared" / "dsp", G / "fx", B.parent / "sdk_include"],
             defs=SH101 + ["-DDK808_FLOAT=1", MASK, "-DDB_RAM=1", "-DDB_COMBO=1", "-DDK_K1_MASK=(DK808_MASK_ALL&~((1u<<DK_BD)|(1u<<DK_SD)|(1u<<DK_RS)|(1u<<DK_CP)))",   # Kern 0: SH-101, BD SD RS CP; Kern 1: der Rest (ADR 0049)
                            f"-DDK_LAST={LAST}", f"-DJX_POOL={POOL}", "-DSYN_FX_DLY_MAX_S=0.35f", "-DSYN_FX_DL_BITS=14",   # Delay höchstens 0,35 s (Pool, ADR 0049)
                             "-DGM_DIST_ROM=1",
                                   # Speicher wie JXSH: Hall-Diffusoren ins RAMTEXT, Bildpuffer ins NOINIT
                                   "-DSYN_FX_DIFF_ATTR=__attribute__((section(\".ram_bss.rvdiff\")))", "-DCV_SECTION=\".noinit.cv\""],
             product="FM-1_900", prefix="FM-1_90", screen="808+101+JX", colour=0xFBC0, family="DKJXSH",
             store_magic=0x584A4B44))   # "DKJX"
