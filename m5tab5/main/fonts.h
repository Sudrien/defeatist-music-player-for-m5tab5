/*
 * fonts.h -- the fonts on the card (8149), with feckless-libs'
 * CONFIG_FECKLESS_GFX_FONT_FILES.
 *
 * The firmware draws Latin and the player's own symbols from a small
 * table built in; Cyrillic, Greek, kana, CJK, Hangul, Arabic and the IPA
 * are PSF2 files in FONTS_DIR on the SD card (feckless's gfx_fontfiles.h
 * lists them). This loads them when the card is there, and when a
 * character outside the built-in table is drawn while one is missing,
 * with the internet up, asks whether to fetch them from the feckless
 * release this build was made against.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* Shared by any feckless app, so one download serves them all. */
#define FONTS_SUBDIR "/.feckless/fonts"

/*
 * Call from the UI task every pass; it does its work once a second. On
 * the card going in it checks the files there against this build's
 * sizes and sha256s, removes stale ones, and loads the rest; on it
 * coming out it forgets them. True, with a card's heading and body
 * (lines split on '\n'), when a download has ended and the listener
 * should be told how it went.
 */
bool fonts_poll(const char **head, const char **body);

/* Should the prompt be up: a character was drawn that no loaded file
 * has, some file is missing, the internet is up, the card is in, no
 * download is running and the listener has not said "Not now" this
 * boot. */
bool fonts_should_ask(void);

/* The prompt's answers. Download fetches every file that is missing or
 * stale, one at a time, then loads them; "Not now" stops asking until
 * the next boot. */
void fonts_download(void);
void fonts_not_now(void);

/* A download of the fonts is running (the bar can say so). */
bool fonts_busy(void);
