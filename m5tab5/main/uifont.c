/*
 * uifont.c -- the screen text's own glyphs, ahead of the card's fonts.
 *
 * gfx.c's glyph_for() asks ark12_min, then arabixel (empty with
 * CONFIG_FECKLESS_GFX_FONT_FILES), then fontfiles_glyph(), the card's
 * files. main/CMakeLists.txt links with -Wl,--wrap=fontfiles_glyph, so
 * that last call lands here: uifont_tab.c first, then the real one. A
 * glyph found here is never "missed", so the fonts prompt is not raised
 * by the player's own labels, only by a title or name it cannot draw.
 *
 * Only the launcher's image has gfx.c, so only it links this; in a box
 * under another launcher, that launcher's fonts draw the screen.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <string.h>

#include "uifont.h"

bool __real_fontfiles_glyph(uint32_t cp, int *w, int *adv, uint16_t rows[12]);
bool __wrap_fontfiles_glyph(uint32_t cp, int *w, int *adv, uint16_t rows[12]);

const uifont_glyph_t *uifont_find(uint32_t cp)
{
    unsigned lo = 0, hi = uifont_count;
    while (lo < hi) {
        const unsigned mid = (lo + hi) / 2;
        if (uifont_glyphs[mid].cp < cp) lo = mid + 1;
        else hi = mid;
    }
    return lo < uifont_count && uifont_glyphs[lo].cp == cp ? &uifont_glyphs[lo] : NULL;
}

bool __wrap_fontfiles_glyph(uint32_t cp, int *w, int *adv, uint16_t rows[12])
{
    const uifont_glyph_t *g = uifont_find(cp);
    if (g) {
        *w = g->w;
        *adv = g->adv;
        memcpy(rows, g->rows, sizeof g->rows);
        return true;
    }
    return __real_fontfiles_glyph(cp, w, adv, rows);
}
