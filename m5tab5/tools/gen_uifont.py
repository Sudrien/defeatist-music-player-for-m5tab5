#!/usr/bin/env python3
"""
gen_uifont.py -- the glyphs the player's own screen text needs, built in.

    ./tools/gen_uifont.py           # writes main/uifont_tab.c
    ./tools/gen_uifont.py check     # fails if that would change the file
    ./tools/gen_uifont.py --feckless DIR ...   # a feckless_graphics_handler
                                    # other than ../components/ or
                                    # ../managed_components/

WHY. With CONFIG_FECKLESS_GFX_FONT_FILES the firmware carries only
ark12_min (Latin through Extended-A and the player's symbols); kana, CJK,
Cyrillic, Greek, Hangul and Arabic are PSF2 files on the card. So a
listener who picks Japanese with no card, or before the fonts are
fetched, gets a screen of boxes -- including the prompt that offers to
fetch them. This builds in every character the screen text itself uses,
in every language, and nothing else: titles and station names still come
from the card's files.

WHAT IS COUNTED.
  - i18n/*.yml: every key and value of an entry whose "# file" comment
    names a .c file. An entry only remote.html uses is drawn by a
    browser and is skipped.
  - main/*.c and main/*.h string literals (comments skipped, \\u and
    \\U escapes decoded), not the generated *_tab.c: the language row's
    own names, the Fx sheet's fractions.
  - For an Arabic letter, its presentation forms too (and a lam-alef
    ligature when both letters are there), since feckless's shaping
    draws those, not the letter.
Less what ark12_min already has, read from its ark12_runs.

WHERE THE GLYPHS COME FROM. feckless_graphics_handler's fonts/psf, the
same files the card holds, in gfx_fontfiles.h's order, so where two have
a codepoint the one gfx_font_load() would draw wins. A character none of
them has is listed on stderr and left out (it draws as notdef, as it
would with the card's fonts).

HOW IT IS DRAWN. main/uifont.c wraps feckless's fontfiles_glyph()
(-Wl,--wrap, main/CMakeLists.txt): gfx.c asks it after ark12_min misses,
so this table answers first and the card's files after it.

WHY COMMITTED: as i18n_tab.c and casefold_tab.c, so a build needs no
Python beyond ESP-IDF's. Run this after ./tools/i18n.py compile, and
after moving the feckless tag; `check` says when it is stale.

SPDX-License-Identifier: MIT
"""
import glob
import os
import re
import struct
import sys
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
OUT = os.path.join(ROOT, "main", "uifont_tab.c")
H = 12
PSF2_MAGIC = 0x864AB572


def find_feckless(argv):
    if "--feckless" in argv:
        i = argv.index("--feckless")
        return argv[i + 1]
    for d in ("components", "managed_components"):
        p = os.path.join(ROOT, d, "feckless_graphics_handler")
        if os.path.isdir(p):
            return p
    sys.exit("gen_uifont: feckless_graphics_handler not found in ../components/ or "
             "../managed_components/ -- run `idf.py reconfigure` in m5tab5/ first, "
             "or pass --feckless DIR")


# --- what the screen draws ------------------------------------------------

YML_LINE = re.compile(r'^\s*(?:"((?:\\.|[^"\\])*)"|one|other|few|many|two|zero)\s*:\s*(?:"((?:\\.|[^"\\])*)"|~)?\s*$')


def unjson(s):
    import json
    return json.loads('"' + s + '"')


def yml_text():
    text = []
    for f in sorted(glob.glob(os.path.join(ROOT, "i18n", "*.yml"))):
        drawn = False
        for line in open(f, encoding="utf-8"):
            s = line.strip()
            if s.startswith("#"):
                # "# panel.c, remote.html": drawn on the screen if any is C.
                drawn = any(w.strip().endswith((".c", ".h")) for w in s[1:].split(","))
                continue
            m = YML_LINE.match(line)
            if not m or not drawn:
                continue
            for g in m.groups():
                if g:
                    text.append(unjson(g))
    return text


C_TOKENS = re.compile(r'//[^\n]*|/\*.*?\*/|"((?:\\.|[^"\\\n])*)"|\'(?:\\.|[^\'\\\n])*\'', re.S)
C_UESC = re.compile(r'\\u([0-9A-Fa-f]{4})|\\U([0-9A-Fa-f]{8})')


def c_text():
    text = []
    for f in sorted(glob.glob(os.path.join(ROOT, "main", "*.[ch]"))):
        if f.endswith("_tab.c"):
            continue
        for m in C_TOKENS.finditer(open(f, encoding="utf-8").read()):
            if m.group(1):
                text.append(C_UESC.sub(lambda e: chr(int(e.group(1) or e.group(2), 16)), m.group(1)))
    return text


def arabic_forms(cps):
    """Presentation forms (FB50-FDFF, FE70-FEFF) of the Arabic letters in cps."""
    out = set()
    for cp in list(range(0xFB50, 0xFE00)) + list(range(0xFE70, 0xFF00)):
        d = unicodedata.decomposition(chr(cp))
        if not d.startswith("<"):
            continue
        parts = [int(x, 16) for x in d.split()[1:]]
        if parts and all(p in cps for p in parts):
            out.add(cp)
    return out


# --- what is there --------------------------------------------------------

def builtin_cps(comp):
    src = open(os.path.join(comp, "fonts", "ark12_min", "ark12.c")).read()
    have = set()
    for first, count in re.findall(r"\{ 0x([0-9A-Fa-f]+), 0x([0-9A-Fa-f]+), +\d+ \}", src):
        first, count = int(first, 16), int(count, 16) & 0x7FFF
        have.update(range(first, first + count))
    if not have:
        sys.exit("gen_uifont: no ark12_runs in ark12_min/ark12.c")
    return have


def font_files(comp):
    hdr = open(os.path.join(comp, "include", "gfx_fontfiles.h")).read()
    names = re.findall(r'\{ "([^"]+\.psfu)", \d+u,', hdr)
    if not names:
        sys.exit("gen_uifont: no files listed in gfx_fontfiles.h")
    return names


def read_psf(path):
    """{cp: (w, adv, rows)}, rows with bit 0 leftmost, as fontfiles.c reads them."""
    b = open(path, "rb").read()
    magic, ver, hs, flags, n, cs, h, w = struct.unpack_from("<8I", b)
    if magic != PSF2_MAGIC or h != H or not flags & 1:
        sys.exit(f"gen_uifont: {path}: not a 12-row PSF2 font with a Unicode table")
    adv = b[40:40 + n] if hs >= 40 and b[32:36] == b"FKAD" else None
    rb = (w + 7) // 8
    out = {}
    p = hs + n * cs
    for g in range(n):
        seq = False
        cps = []
        while True:
            c = b[p]
            if c == 0xFF:
                p += 1
                break
            if c == 0xFE:
                seq = True
                p += 1
                continue
            ln = 1 if c < 0x80 else 2 if c < 0xE0 else 3 if c < 0xF0 else 4
            cp = ord(b[p:p + ln].decode("utf-8"))
            p += ln
            if not seq:
                cps.append(cp)
        q = hs + g * cs
        rows = []
        for y in range(H):
            v = int.from_bytes(b[q + y * rb:q + (y + 1) * rb], "big") << (8 * (2 - rb))
            rows.append(sum(1 << x for x in range(w) if v & (0x8000 >> x)))
        gw, ga = (adv[g], adv[g]) if adv else (w, w + 1)
        for cp in cps:
            out.setdefault(cp, (gw, ga, rows))
    return out


# --- the table ------------------------------------------------------------

def generate(comp):
    text = "".join(yml_text() + c_text())
    want = {ord(c) for c in text if ord(c) >= 0x20}
    want |= arabic_forms(want)
    want -= builtin_cps(comp)
    want = {cp for cp in want if not (cp < 0x80 or 0xFE00 <= cp <= 0xFE0F or cp in (0xA0, 0xAD))}

    names = font_files(comp)
    glyphs = {}
    for name in names:
        for cp, g in read_psf(os.path.join(comp, "fonts", "psf", name)).items():
            if cp in want and cp not in glyphs:
                glyphs[cp] = g
    missing = sorted(want - glyphs.keys())
    if missing:
        print("gen_uifont: in no font, left out: "
              + " ".join(f"U+{cp:04X}" for cp in missing), file=sys.stderr)

    ver = "?"
    m = re.search(r'^version:\s*"?([^"\s]+)', open(os.path.join(comp, "idf_component.yml")).read(), re.M)
    if m:
        ver = m.group(1)
    rows = []
    for cp in sorted(glyphs):
        w, a, r = glyphs[cp]
        rows.append(f"    {{ 0x{cp:05X}, {w:2d}, {a:2d}, {{ " + ", ".join(f"0x{x:03X}" for x in r)
                    + f" }} }},  /* {chr(cp) if unicodedata.category(chr(cp))[0] != 'M' else ' '} */")
    return f"""/*
 * uifont_tab.c -- the glyphs the screen's own text needs beyond
 * ark12_min, in every language: {len(glyphs)} of them.
 *
 * GENERATED by tools/gen_uifont.py from the i18n YAML, main/ sources and
 * feckless_graphics_handler {ver}'s fonts/psf ({", ".join(names)}); do
 * not edit. main/uifont.c draws from it.
 *
 * The glyphs are cut from those files, so they carry their licences:
 * Ark Pixel and Galmuri11 are SIL OFL-1.1 (LICENSE-OFL,
 * LICENSE-OFL-galmuri), Arabixel Basic is CC BY 4.0 (LICENSE-CC-BY),
 * as README.md says of the fonts.
 *
 * SPDX-License-Identifier: OFL-1.1 AND CC-BY-4.0
 */
#include "uifont.h"

const uifont_glyph_t uifont_glyphs[] = {{
{chr(10).join(rows)}
}};
const unsigned uifont_count = {len(glyphs)};
"""


def main():
    argv = sys.argv[1:]
    out = generate(find_feckless(argv))
    old = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else None
    if "check" in argv:
        if old != out:
            sys.exit("gen_uifont: main/uifont_tab.c is stale -- run ./tools/gen_uifont.py")
        print("gen_uifont: main/uifont_tab.c is current")
        return
    if old != out:
        open(OUT, "w", encoding="utf-8").write(out)
    n = out.count("\n    { 0x")
    print(f"gen_uifont: {n} glyphs, {n * 32} bytes", file=sys.stderr)


if __name__ == "__main__":
    main()
