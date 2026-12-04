/*
 * fonts.c -- see fonts.h. 8149.
 *
 * The files and what they should be are feckless's gfx_fontfiles.h, at
 * the feckless tag this build pins: gfx_font_files[] (name, size,
 * sha256) and GFX_FONT_URL_BASE GFX_FONT_TAG "/" name, a release asset.
 * A file on the card that is not that size and hash is from another
 * release; it is removed rather than loaded, so the prompt offers this
 * build's.
 *
 * Downloads go through feckless_fetch, one file after another on a task
 * of their own, and feckless_fetch runs one download at a time: with a
 * podcast episode downloading, the fonts say so and wait to be asked
 * again. The id is FONTS_FETCH_ID, which no episode has, so the
 * podcast screens do not take its progress for theirs.
 *
 * SPDX-License-Identifier: MIT
 */
#include "fonts.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Mbed TLS 4 (IDF 6) hashes through PSA; approve.c does the same. */
#include "psa/crypto.h"

#include "ethernet.h"           /* net_online() */
#include "feckless_fetch.h"
#include "gfx.h"
#include "gfx_fontfiles.h"
#include "storage.h"
#include "storage_io.h"

static const char *TAG = "tab5_fonts";

#define FONTS_FETCH_ID   (-8149)
#define FONTS_STACK      (6144)
#define FONTS_FILE_MAX   (4 * 1024 * 1024)

#ifndef GFX_FONT_TAG
#error "feckless_graphics_handler defines GFX_FONT_TAG from v0.13.x's 9026 on"
#endif

static bool s_supported = true;         /* false once gfx_font_load() says NOT_SUPPORTED */
static bool s_not_now;
static volatile bool s_busy;
static volatile bool s_result;          /* s_res_head and _body for fonts_poll() to hand over */
static const char *s_res_head, *s_res_body;
static bool s_card_was;

static bool dir_of(char *out, size_t n)
{
    return snprintf(out, n, "%s" FONTS_SUBDIR, storage_mount_path(STORAGE_SD)) < (int)n;
}

/* Is the file at path this build's: its size, then its sha256. The file
 * is read whole -- 565 KB at most -- because the box hashes in one call. */
static bool file_ok(const char *path, const gfx_font_file_t *want)
{
    struct stat st;
    storage_io_acquire(STORAGE_IO_BACKGROUND);
    const bool there = stat(path, &st) == 0 && st.st_size == (off_t)want->size;
    storage_io_release();
    if (!there) return false;
    uint8_t *buf = heap_caps_malloc(want->size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf) return false;
    bool ok = false;
    storage_io_acquire(STORAGE_IO_BACKGROUND);
    FILE *f = fopen(path, "rb");
    if (f) {
        ok = fread(buf, 1, want->size, f) == want->size;
        fclose(f);
    }
    storage_io_release();
    if (ok) {
        uint8_t h[32];
        size_t hl = 0;
        ok = psa_hash_compute(PSA_ALG_SHA_256, buf, want->size, h, sizeof h, &hl) == PSA_SUCCESS
             && hl == sizeof h && memcmp(h, want->sha256, sizeof h) == 0;
    }
    heap_caps_free(buf);
    return ok;
}

/* Check what is on the card, remove what is stale, load the rest. */
static void check_and_load(void)
{
    char dir[96], path[160];
    if (!dir_of(dir, sizeof dir)) return;
    int good = 0, stale = 0;
    for (int i = 0; i < GFX_FONT_FILES; i++) {
        snprintf(path, sizeof path, "%s/%s", dir, gfx_font_files[i].name);
        if (file_ok(path, &gfx_font_files[i])) {
            good++;
            continue;
        }
        struct stat st;
        storage_io_acquire(STORAGE_IO_BACKGROUND);
        if (stat(path, &st) == 0) {
            remove(path);
            stale++;
        }
        storage_io_release();
    }
    if (stale) ESP_LOGI(TAG, "%d font file%s not this build's (%s); removed",
                        stale, stale == 1 ? "" : "s", GFX_FONT_TAG);
    storage_io_acquire(STORAGE_IO_BACKGROUND);
    const esp_err_t e = gfx_font_load(dir);
    storage_io_release();
    if (e == ESP_ERR_NOT_SUPPORTED) {
        s_supported = false;
        ESP_LOGW(TAG, "the launcher has the fonts built in; nothing to load");
        return;
    }
    ESP_LOGI(TAG, "%d of %d font files loaded from %s (0x%" PRIx32 ")",
             good, GFX_FONT_FILES, dir, gfx_font_loaded());
}

/* A card for the listener, by fonts_poll(). English on purpose, like the
 * prompt: the reason for it may be that the UI language's own glyphs are
 * among what is missing. Lines of about 20 characters: the card's width. */
static void result(const char *head, const char *body)
{
    s_res_head = head;
    s_res_body = body;
    s_result = true;
}

/* ---- the download -------------------------------------------------------- */

typedef struct {
    const gfx_font_file_t *want;        /* NULL for a licence: no hash to check */
} verify_t;

static bool on_event(feckless_fetch_ev_t *ev)
{
    if (ev->kind != FECKLESS_FETCH_EV_VERIFY) return true;
    const verify_t *v = ev->arg;
    if (!v->want) return ev->size > 0 && ev->size < 64 * 1024;     /* a licence's text */
    const bool ok = file_ok(ev->part, v->want);
    if (!ok) ESP_LOGW(TAG, "%s: not the file this build expects", v->want->name);
    return ok;
}

/* One file; true when it is at path. Waits for feckless_fetch. */
static bool fetch_one(const char *name, const char *path, const gfx_font_file_t *want)
{
    static char url[256];
    static verify_t v;
    v.want = want;
    snprintf(url, sizeof url, "%s%s/%s", GFX_FONT_URL_BASE, GFX_FONT_TAG, name);
    const feckless_fetch_opts_t o = {
        .url = url,
        .path = path,
        .part = NULL,                   /* path + ".part" */
        .conns = 1,
        .https_only = true,
        .cb = on_event,
        .arg = &v,
        .id = FONTS_FETCH_ID,
    };
    if (!feckless_fetch_start(&o)) {
        char why[64];
        feckless_fetch_why(why, sizeof why);
        ESP_LOGW(TAG, "%s: not started: %s", name, why);
        return false;
    }
    feckless_fetch_state_t st;
    while ((st = feckless_fetch_state(NULL, NULL, NULL, NULL, 0, NULL)) == FECKLESS_FETCH_RUNNING)
        vTaskDelay(pdMS_TO_TICKS(250));
    if (st != FECKLESS_FETCH_DONE) {
        char why[64];
        feckless_fetch_why(why, sizeof why);
        ESP_LOGW(TAG, "%s: %s", name, why[0] ? why : "failed");
        feckless_fetch_cancel();        /* its part file: a stale one would only resume wrong */
        return false;
    }
    ESP_LOGI(TAG, "%s: downloaded", name);
    return true;
}

static void download_task(void *arg)
{
    (void)arg;
    char dir[96], path[160];
    int got = 0, failed = 0;
    if (dir_of(dir, sizeof dir)) {
        for (int i = 0; i < GFX_FONT_FILES; i++) {
            snprintf(path, sizeof path, "%s/%s", dir, gfx_font_files[i].name);
            if (gfx_font_loaded() & (1u << i)) continue;
            if (fetch_one(gfx_font_files[i].name, path, &gfx_font_files[i])) got++;
            else { failed++; break; }   /* the network, most likely: the rest would fail too */
        }
        /* The licences travel with the files they cover. */
        for (int i = 0; !failed && i < GFX_FONT_LICENCES; i++) {
            struct stat st;
            snprintf(path, sizeof path, "%s/%s", dir, gfx_font_licences[i]);
            storage_io_acquire(STORAGE_IO_BACKGROUND);
            const bool there = stat(path, &st) == 0 && st.st_size > 0;
            storage_io_release();
            if (!there && !fetch_one(gfx_font_licences[i], path, NULL)) failed++;
        }
        storage_io_acquire(STORAGE_IO_BACKGROUND);
        storage_mark_hidden(dir);
        dir[strlen(dir) - strlen("/fonts")] = '\0';
        storage_mark_hidden(dir);       /* .feckless */
        dir[strlen(dir)] = '/';
        (void)gfx_font_load(dir);
        storage_io_release();
    }
    const bool all = gfx_font_loaded() == (1u << GFX_FONT_FILES) - 1u;
    ESP_LOGI(TAG, "download: %d fetched, %d failed; 0x%" PRIx32 " loaded", got, failed,
             gfx_font_loaded());
    if (!all) s_not_now = true;         /* asked once; ask again next boot */
    result(all ? "Fonts downloaded" : "Fonts",
           all ? "In use now, from\nthe SD card." : "Not all downloaded.\nThe log says why.");
    s_busy = false;
    vTaskDelete(NULL);
}

/* ---- the interface ------------------------------------------------------- */

bool fonts_poll(const char **head, const char **body)
{
    static int64_t last;
    const int64_t now = esp_timer_get_time();
    if (s_result) {
        s_result = false;
        *head = s_res_head;
        *body = s_res_body;
        return true;
    }
    if (now - last < 1000000) return false;
    last = now;
    const bool card = storage_present(STORAGE_SD);
    if (card != s_card_was && !s_busy) {
        s_card_was = card;
        if (s_supported) {
            if (card) {
                check_and_load();
            } else {
                (void)gfx_font_load("/nonexistent");      /* forget them: their card is gone */
            }
        }
    }
    return false;
}

bool fonts_should_ask(void)
{
    return s_supported && !s_not_now && !s_busy && gfx_font_wanted() != 0
           && storage_present(STORAGE_SD) && net_online();
}

bool fonts_busy(void) { return s_busy; }

void fonts_not_now(void)
{
    s_not_now = true;
    gfx_font_wanted_clear();
}

void fonts_download(void)
{
    gfx_font_wanted_clear();
    if (s_busy) return;
    if (feckless_fetch_state(NULL, NULL, NULL, NULL, 0, NULL) == FECKLESS_FETCH_RUNNING) {
        result("Fonts", "A podcast is\ndownloading; asked\nagain after it.");
        return;
    }
    s_busy = true;
    if (xTaskCreate(download_task, "fonts", FONTS_STACK, NULL, 3, NULL) != pdPASS) {
        s_busy = false;
        result("Fonts", "No memory to start\nthe download.");
    }
}
