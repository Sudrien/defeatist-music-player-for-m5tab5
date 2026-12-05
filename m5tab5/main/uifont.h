/*
 * uifont.h -- the glyphs the player's own screen text needs, built in
 * (tools/gen_uifont.py writes uifont_tab.c).
 *
 * With feckless's CONFIG_FECKLESS_GFX_FONT_FILES the firmware carries
 * only ark12_min, Latin; every other script is a font file on the card.
 * This table holds what the i18n YAML and main/ sources draw -- kana, CJK,
 * Cyrillic, Greek, Hangul, Arabic -- so a language picked with no card,
 * or before the fonts are fetched, still reads. uifont.c puts it in
 * front of the card's files by wrapping fontfiles_glyph().
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

typedef struct {
    uint32_t cp;
    uint8_t w;          /* pixels drawn */
    uint8_t adv;        /* pixels advanced */
    uint16_t rows[12];  /* bit 0 leftmost, as gfx.c's glyph_t */
} uifont_glyph_t;

/* Sorted by cp. */
extern const uifont_glyph_t uifont_glyphs[];
extern const unsigned uifont_count;

const uifont_glyph_t *uifont_find(uint32_t cp);
