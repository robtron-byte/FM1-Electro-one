#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Ordnet die Seitentabellen (page_t) der Firmwares nach einer Regel (ADR 0067, Wunsch des Nutzers 07.12.):
Tasten in der Reihenfolge HOME, EDIT, ENV, LFO, FX, ARP, SEQ, GLO, SEL (so läuft auch SELECT); in EDIT der Filter zuerst,
VCA/AMP zu den Hüllkurven (ENV), Glide/VOICE zu GLO, unter FX zuerst Sends/Chorus, dann Delay, Hall, Distortion, unter SEQ
der Sequencer vor LOOP, unter GLO VOICE vor TEMPO/MIDI/SYSTEM. Sonst bleibt die Reihenfolge (stabil). Gleiche Namen
hintereinander werden nummeriert (VCF, VCF 2). Keine Seite geht verloren (geprüft).

Aufruf: seiten_ordnen.py DATEI TABELLE [TABELLE ...]
Grenze: eine Seite mit #if/#else, deren Zweige je die Klammern der Seite schließen, ordnet es nicht (POLY-8P SYSTEM;
dort wurde von Hand nach derselben Regel geordnet)."""
import re, sys

GROUPS = ["G_HOME", "G_EDIT", "G_ENV", "G_LFO", "G_FX", "G_ARP", "G_SEQ", "G_GLO", "G_SEL"]


def entries(body):
    """Einträge der obersten Ebene mit allem davor (Leerraum, Kommentare)."""
    out, depth, start, i, pre = [], 0, None, 0, ""
    while i < len(body):
        if body.startswith("/*", i):
            j = body.index("*/", i) + 2
            if depth == 0: pre += body[i:j]
            i = j; continue
        if body.startswith('"', i):
            j = i + 1
            while body[j] != '"': j += 2 if body[j] == "\\" else 1
            i = j + 1; continue
        c = body[i]
        if c == "{":
            if depth == 0: start = i
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                out.append([pre, body[start:i + 1]]); pre = ""
        elif depth == 0 and c not in ",":
            pre += c
        i += 1
    return out, pre


def fields(e):
    m = re.match(r'\{\s*(G_[A-Z]+),\s*(ST_[A-Z0-9_]+),\s*"([^"]*)"', e)
    assert m, e[:60]
    return m.group(1), m.group(2), m.group(3)


def regroup(g, st, t):
    base = re.sub(r" \d+$", "", t)
    if g == "G_EDIT" and base in ("VCA", "AMP"): return "G_ENV"
    if g == "G_LFO" and base in ("GLIDE", "VOICE"): return "G_GLO"
    return g


def rank(g, st, t):
    base = re.sub(r" \d+$", "", t)
    if g == "G_EDIT": return 0 if ("VCF" in st or "FILTER" in st or base.startswith(("VCF", "FILTER"))) else 1
    if g == "G_ENV":
        if base in ("VCA", "AMP"): return 1
        return 0 if base.startswith("ENV") and base != "ENV KEY" else 2
    if g == "G_FX":
        if base in ("SENDS", "CHORUS", "EFFECTS", "CHORUS + EQ"): return 0
        return 1 if base.startswith("DELAY") else 2 if base.startswith("REVERB") else 3 if base.startswith("DIST") else 4
    if g == "G_SEQ": return 1 if base == "LOOP" else 0
    if g == "G_GLO":
        return {"VOICE": 0, "GLIDE": 0, "TEMPO": 1, "MIDI": 2, "VOICES": 2, "SYSTEM": 4}.get(base, 3)
    return 0


def order(src, table):
    a = re.search(r"static const page_t " + re.escape(table) + r"\[\] = \{\n", src)
    assert a, table
    b = src.index("\n};", a.end())
    es, tail = entries(src[a.end():b])
    items = []
    for k, (pre, e) in enumerate(es):
        g, st, t = fields(e)
        ng = regroup(g, st, t)
        if ng != g: e = e.replace(g, ng, 1)
        items.append((GROUPS.index(ng), rank(ng, st, t), k, pre, e, ng, re.sub(r" \d+$", "", t), t))
    items.sort(key=lambda x: (x[0], x[1], x[2]))
    seen, lines = {}, []
    for *_, pre, e, g, base, t in items:
        n = seen.get((g, base), 0) + 1
        seen[(g, base)] = n
        nt = base if n == 1 else ("DCO-2 FINE" if base == "DCO-2" and n == 2 else f"{base} {n}")
        if nt != t: e = e.replace(f'"{t}"', f'"{nt}"', 1)
        p = pre.strip("\n")
        lines.append((p + "\n" if p.strip() else "") + "    " + e.lstrip() + ",")
    assert len(lines) == len(es)
    return src[:a.end()] + "\n".join(lines) + src[b:], [(x[5], x[4][:0] or fields(x[4])[2]) for x in items]


def main(path, *tables):
    s = open(path).read()
    for t in tables:
        s, got = order(s, t)
        print(f"{path} {t}: " + " | ".join(f"{g[2:]}:{n}" for g, n in got))
    open(path, "w").write(s)


if __name__ == "__main__":
    if len(sys.argv) < 3: sys.exit(__doc__)
    main(*sys.argv[1:])
