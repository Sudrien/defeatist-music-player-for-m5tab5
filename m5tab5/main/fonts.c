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

#include "ethernet.h"           /* net_online() */
#include "feckless_fetch.h"
#include "gfx.h"
#include "gfx_fontfiles.h"
#include "i18n.h"             /* 9009: N_() for the result cards */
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

/* SHA-256, here rather than through PSA: the box's psa_hash_compute
 * takes at most 64 KB in one call (feckless-libs box_crypto.c, IN_MAX)
 * and has no multi-part form, and ark12-full and galmuri11-full are far
 * past that -- every download of them failed the check. This streams. */
typedef struct {
    uint32_t h[8];
    uint64_t len;
    uint8_t blk[64];
    size_t n;
} sha256_t;

static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha256_block(sha256_t *c, const uint8_t *p)
{
    uint32_t w[64], a, b, d, e, f, g, h, cc;
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        const uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const uint32_t s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = c->h[0]; b = c->h[1]; cc = c->h[2]; d = c->h[3];
    e = c->h[4]; f = c->h[5]; g = c->h[6]; h = c->h[7];
    for (int i = 0; i < 64; i++) {
        const uint32_t t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K256[i] + w[i];
        const uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & cc) ^ (b & cc));
        h = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += h;
}

static void sha256_init(sha256_t *c)
{
    static const uint32_t iv[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                    0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    memcpy(c->h, iv, sizeof iv);
    c->len = 0;
    c->n = 0;
}

static void sha256_update(sha256_t *c, const uint8_t *p, size_t n)
{
    c->len += n;
    while (n) {
        if (c->n == 0 && n >= 64) {
            sha256_block(c, p);
            p += 64;
            n -= 64;
            continue;
        }
        const size_t k = 64 - c->n < n ? 64 - c->n : n;
        memcpy(c->blk + c->n, p, k);
        c->n += k;
        p += k;
        n -= k;
        if (c->n == 64) {
            sha256_block(c, c->blk);
            c->n = 0;
        }
    }
}

static void sha256_final(sha256_t *c, uint8_t out[32])
{
    const uint64_t bits = c->len * 8;
    uint8_t pad[72] = { 0x80 };
    const size_t padn = (c->n < 56 ? 56 : 120) - c->n;
    for (int i = 0; i < 8; i++) pad[padn + i] = (uint8_t)(bits >> (56 - 8 * i));
    sha256_update(c, pad, padn + 8);
    for (int i = 0; i < 8; i++) {
        out[4 * i] = (uint8_t)(c->h[i] >> 24);
        out[4 * i + 1] = (uint8_t)(c->h[i] >> 16);
        out[4 * i + 2] = (uint8_t)(c->h[i] >> 8);
        out[4 * i + 3] = (uint8_t)c->h[i];
    }
}

#define HASH_CHUNK (16 * 1024)

/* Is the file at path this build's: its size, then its sha256, read in
 * HASH_CHUNK pieces. */
static bool file_ok(const char *path, const gfx_font_file_t *want)
{
    struct stat st;
    storage_io_acquire(STORAGE_IO_BACKGROUND);
    const bool there = stat(path, &st) == 0 && st.st_size == (off_t)want->size;
    storage_io_release();
    if (!there) return false;
    uint8_t *buf = heap_caps_malloc(HASH_CHUNK, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf) return false;
    sha256_t c;
    sha256_init(&c);
    size_t total = 0;
    storage_io_acquire(STORAGE_IO_BACKGROUND);
    FILE *f = fopen(path, "rb");
    if (f) {
        size_t r;
        while ((r = fread(buf, 1, HASH_CHUNK, f)) > 0) {
            sha256_update(&c, buf, r);
            total += r;
        }
        fclose(f);
    }
    storage_io_release();
    heap_caps_free(buf);
    if (!f || total != want->size) return false;
    uint8_t h[32];
    sha256_final(&c, h);
    return memcmp(h, want->sha256, sizeof h) == 0;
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

/* A card for the listener, by fonts_poll(). Marked N_() and translated
 * where the card is drawn, as every notice (player.c, 6017): 9009, where
 * 8149 kept them English in case the language's glyphs were the missing
 * ones -- 9007 builds every translation's characters in. Lines of about
 * 20 characters in English: the card's width. */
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
    result(all ? N_("Fonts downloaded") : N_("Fonts"),
           all ? N_("In use now, from\nthe SD card.") : N_("Not all downloaded.\nThe log says why."));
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
        result(N_("Fonts"), N_("A podcast is\ndownloading; asked\nagain after it."));
        return;
    }
    s_busy = true;
    if (xTaskCreate(download_task, "fonts", FONTS_STACK, NULL, 3, NULL) != pdPASS) {
        s_busy = false;
        result(N_("Fonts"), N_("No memory to start\nthe download."));
    }
}
