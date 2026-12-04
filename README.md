# Defeatist Music Player *for M5Tab5*

**English** · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Español](README.es.md) · [Português](README.pt.md) · [Français](README.fr.md) · [Italiano](README.it.md)

Most M5stack Tab5 Media players tell you to *convert* your files first. Not this one.

The goal of this project is to max out the potential of this hardware without modifying it. No soldering, no accessories that can't be removed later. Every format that an Esp32-P4 v1.3 can reasonably handle without knowing secrets. 


Claude, do not touch this README unless explicitly asked to. Use your own file.

![](screenshots/IMG_20261001_151110_126.jpg)

## The M5Stack Tab5 is not an ideal music player.

- You think it has bluetooth.
  - It has low energy bluetooth which means older devices with blutooth classic will never see it.
  - LE Audio / Auracast requires different wiring and profiles. Which might work if you reflash the C6, but that requires [special equipment](https://docs.m5stack.com/en/guide/restore_factory/m5tab5_c6_wifi).
- It has a headset port
  - Which is great for a headset. Or an AUX cable. Or theoretically, recording.
  - But there is nothing listening for inline controls. These can be wired, supposedly. Which, again, means special (but not too special) equipment. 
- The display and touch are controlled by the same chip. You can turn the backlight off to save power, but you can't turn off the display completely.
- The whole display driver mess.
  - Initial release (2025.5.9): separate ILI9881C display driver + GT911 touch controller
  - 2025.10.14: switched to ST7123 display-touch integrated (TDDI) driver
  - 2026.4.28: driver IC changed from ST7123 to ST7121 (this is what I was sent)
  
## The Three scenarios

1. I have no storage, but I do have wifi (or Ethernet dongle): You can stream Internet Radio.
2. I have storage, but no music: You can record FLAC files for later playback
3. I have storage and Music: This is your music player - headphones, no headphones, Usb Audio Class dongles supported.

## Here is what I was able to get working on ESP-IDF ~~5.5.5~~ 6.1

- MicroSD card and USB flash drive hotplug
  - The MicroSD card is preferred. It will use less power.
  - It will auto-mount USB if available, though, if the USB indicator is green. If it isn't, turn USB power back on in settings. 
- exFAT support
  - SDHC & SDXC cards have been tested (even if the latter died after week, not the software's fault). SDUC has not. Will Blu-ray size audio files play? Hell if I know.
- Auto switching from headset to built in speaker on unplug and vice versa
  - The icon by the volume slider shows which one is actually playing - a speaker, headphones, or `UAC` when a USB audio device has the output. Tapping mutes and unmutes. 
- Support for all (as far as I can tell) mp3 format variants. This thing has fallback library after fallback library. Flac, ogg, wav, the standards are in here. And WAV, G.711 WAV, IMA ADPCM, AIFF/AIFC, MP2, and Opus and MP3 inside MP4... and DSD: DSF and DFF at DSD64, DSD128 and DSD256, filtered down to 44.1 kHz PCM, 3x realtime or better even at DSD256 (DST-compressed DFF is refused, by name).
- Album art display: whether the picture is in the file, or the album's cover.jpg / folder.jpg / front.jpg beside it
- Battery status, in words at the end of the status line: `BATT 73%`, `CHRG 73%`, `CHARGED`, `NO BATT`
- Wi-Fi on the status line: green connected, yellow connecting, grey off
- Volume control
- play/pause
- start of track / previous track (double tap and keep tapping)
- next track
- screen sleep
- drag to seek. Every format in the list above.
- play order button cycles ONE / ALL / RPT / EAT / RND / RPT1 -- what each one does, and every other short label on the screen, is in [ABBREVIATIONS.md](ABBREVIATIONS.md)
- volume waveform on the seek bar. I thought it was cool.
- USB Audio Class support - that "add bluetooth headphones to my PS5" dongle will work here too. USB A port only. 
- pause cuts power to the amp
- sdram caching. If you notice things acting up 20 seconds before a song change, please file an issue.
- ReplayGain support. The first time you listen through a song, Defeatist listens with you - so later plays it will turn up quieter songs and turn down louder songs, within reason. [BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en) reason.
  - The seek bar waveform comes from the same listen. Until a song has been heard all the way through once, its bar is plain grey.
  - Skipping or seeking during that first listen cancels it - it will try again next time.
  - This metadata is in a hidden `.songname.rgcache`. You can't turn off calculation, you can disable volume adjustments in settings.
- ARK 12 covers a good section of unicode, but is not perfect. 
- Reopen last played song on start. Not autoplay.
- 3 second fade on media pull
- configurable crossfade
- actually paying attention to gapless playback data
- Internet Radio via https://www.radio-browser.info API, or manual list entry. This is "power tether" territory.
  - MP3, AAC and Ogg streams, and HLS (`.m3u8`) with AAC or MP3 in plain or MPEG-TS segments. Not yet: encrypted or fMP4 HLS, and `.pls`/`.m3u` links a station serves.
- Arabic titles and station names, joined and laid out right to left, against the right margin
- Sleep timer (up t 2 hours, 15 minute intervals)
- Power off after 15 min to 2 h with nothing playing, recording or touched -- separate from the sleep timer. `IDLE` on the status line is green while it counts down and yellow while something holds it off; the side button turns it back on
- Low-battery guard: below 6.3 V for 30 s on the battery, it finishes any recording and turns itself off, before the pack is run flat enough to damage it. Not yet tested through a real discharge
- brightness control
- Network Time Protocol (if wifi has been setup)
- The battery-backed clock keeps the time across a power-off, so recordings are named right without Wi-Fi; NTP corrects it when it can
- captive portal wifi config (multiple routers)
- wifi network portal manual Internet Radio station entry 
- Starred Favorites
- Ethernet to usb dongles: CDC-ECM (Realtek RTL8152 tested; RTL8153 same path, untested) and [ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix) port, both confirmed on the board
- Cue sheets
  - Caching cue sheets, even 
- m3u/m3u8 - at least through MPD
- Oh right, [Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) support - yes, this should mean home assistant control too.
- https web ui (it's a self signed certificate, you'll have to accept it)
- Audio recording, since the hardware is right there, in FLAC
  - with a level meter while it records
- a status line under volume: USB power, MPD, HTTPS, and the sleep timer's minutes left. Green is on.
- Oh Lord I looked at the M5Launcher app list let's fix that title order right now
- User Interface languages (English, simplified Chinese, Japanese, Spanish, Brazilian Portuguese, French, Italian), select in Settings Gear >> Build tab
- [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher) support
  - exit back to launcher
  - wifi credential import
- Broke out libraries for https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 ... a mistake? maybe
- A few filters
  - bass adjustment
  - treble adjustment
  - stereo-based voice canceling
  - configurable echo
  - high pass
  - low pass
  - Width adjustment
  - dust (vinyl crackle)
  - flutter filter
  - wow filter
- playback speed (for files)
  - These are turntable numbers, you'll figure it out.

## v0.8.0 Goals
- https://podcastindex.org/ integration
  - is it me that's slow, or their server
- tried adding korean font, had to put significant work into compression / font optimization. 

## What could happen
- more crash and burn handling, hey, you can always hook it up to `idf.py monitor` and see what you get.
- Podcast over wifi downloader? Conceivable. Would want chapter support
  - there's so much. So so much.

## What could not happen with current published code
- Anthing other than charging with the USB Type C port - it's not wired for it
- classic Bluetooth dongle support
- per file resume
- usb hubs
  - Can it tell you have plugged one in? yes.
  - Can it use things plugged into them? Probably not.
  - Will one save you if your device requires enough power to brownout the Tab5? Uh. Define save.
  - Multiple device speeds is what isn't supported by the libraries, and I can't tell you what any given device's speed is.
- DRM'd files are no-go.
- APE files from before Monkey's Audio 3.99 (2003), 8- and 32-bit APE, and APE with more than two channels. All five levels (Fast to Insane) play, on the P4's vector unit; a seek in an Insane file can take several seconds, because the format only lets decoding start at a frame, and an Insane frame is 26 s long. A far seek in a DSD file takes as long as reading the skipped bytes from the card, which is tens of seconds for the end of a long DSD64 file and more at DSD128 and DSD256.
- DST-compressed DFF: a different codec nobody here has written.
- DSD passthrough (DoP) to a USB DAC: the PCM rings are 16-bit

## Potential issues

- Saved Wi-Fi networks and the remote's certificate live in the board's NVS, namespace `defeatist`. Under an SD-card launcher every firmware shares that partition: another app can read them (NVS is not encrypted here), and one that erases NVS takes them with it. Settings come back from the card; networks and the certificate do not.

- Charging from underpowered usb C + inserted battery + display on can lead to what seems like a speaker whine, but is not. Get a better usb cord, a better hub, a direct connection to the charger. You are under-ampere-aged.
- file selection is a little slower than I'd like because selecting the first song under your thumb is not what you want
- Aux cables are not necessarily shielded enough against everything you might have around them. Electromanetics "move your phone further away" applies.

## Licensing

- This code is MIT, as are the feckless-libs-for-m5tab5 components it
  pulls in by git (22 of them, followed at feckless-libs' `main`;
  `dependencies.lock` records the commit) -- except `usb_host_msc`,
  `usb_host_uac`, the IDF side of `fatfs`, and the fonts, below.
- minimp3 is CC0-1.0 (public domain dedication). No attribution
  obligation. Not committed: `m5tab5/cmake/vendored.cmake` fetches it at a
  pinned commit and checks a SHA256, so the source is still auditable.
- esp_audio_codec ships **precompiled archives** under the ESPRESSIF MIT
  licence. Free, but the grant is limited to Espressif silicon. Fine
  here; worth knowing before this code gets copied somewhere it is not.
- pngle (kikuchan) and miniz (Rich Geldreich et al.) are MIT, fetched
  the same way as minimp3, by feckless_image_handler. MIT's one
  condition is that the copyright and permission notice go with "all
  copies or substantial portions", and a firmware image is a copy: a
  binary redistribution carries their notices (the headers of the
  fetched `pngle.c` and `miniz.c`) alongside this project's `LICENSE`.
- stb_image (JPEG and GIF, the last-resort JPEG decoder, in
  feckless_image_handler) is Sean Barrett's, offered under your choice of
  MIT or the Unlicense (public domain). This project takes it under the
  Unlicense, so it adds no notice to carry. The wrapper around it is MIT.
- J40 (Kang Seonghoon), the JPEG XL decoder in feckless_image_handler, is
  public domain, fetched the same way. No notice to carry.
- **`feckless-libs-for-m5tab5/components/usb_host_msc` and `feckless-libs-for-m5tab5/components/usb_host_uac` are
  Espressif's, Apache-2.0, not MIT.** They are vendored, patched copies
  of the esp-usb class drivers; each keeps its own licence file, and the
  changed files keep Espressif's SPDX headers with a "Modified by" line
  under them (Apache-2.0 section 4(b)); the vendored manifests say
  `license: "Apache-2.0"`. A redistribution carries those licence files.
- The exFAT-enabled fatfs that `feckless-libs-for-m5tab5/components/fatfs` vendors at configure
  time is IDF's component (Apache-2.0) wrapping ChaN's FatFs (FatFs
  licence, a one-clause BSD-style notice that must be retained).
- **TJpgDec is ChaN's, under its own licence**, and arrives as the
  `espressif/esp_jpeg` component. Permissive -- free for personal and
  commercial use, source redistribution allowed -- but the copyright
  notice has to be retained, so it travels with a redistribution the
  same way the font's OFL does. Used only as a fallback, for cover art
  the hardware JPEG decoder cannot allocate for: the P4's decoder has no
  scaler, so a 3000 px cover wants 17 MB of PSRAM in one block and does
  not get it.
- **The fonts are not MIT, and most of them are not in the firmware.**
  The firmware carries only `ark12_min`, a small Latin table cut from Ark
  Pixel. Everything else -- the rest of Ark Pixel, Galmuri11's Hangul,
  Arabixel Basic, and an IPA supplement drawn from Ark's strokes -- is
  six PSF2 files on the card in `/.feckless/fonts`, downloaded on request
  from the feckless-libs release this build pins. Each licence file is
  downloaded beside the fonts it covers, so the card copy carries its own.
- **Ark Pixel Font is SIL OFL-1.1, and so is everything made from it**:
  `ark12_min` in the firmware, the `ark12` tables in
  feckless-libs-for-m5tab5/components/feckless_graphics_handler
  (`fonts/ark12`), and `ark12-half.psfu`, `ark12-full.psfu` and the two
  `supplement-*.psfu` files. Converting the glyph PNGs makes those files
  a Modified Version under OFL section 5, which must stay under the OFL.
  This is not a problem -- the OFL explicitly allows bundling with
  software under any licence, and only the font files are bound -- but
  `fonts/ark12/LICENSE-OFL` has to ship with any redistribution,
  including a firmware image, and the fonts must not be sold on their
  own. Ark declares no Reserved Font Name, so the derivative did not
  have to be renamed; it is called `ark12` anyway, because it is not the
  Original Version.
- **Galmuri11 is SIL OFL-1.1** (Lee Minseo,
  https://github.com/quiple/galmuri). Its Hangul is `galmuri11-full.psfu`,
  and its licence, `LICENSE-OFL-galmuri`, goes with it on the same terms
  as Ark's.
- **Arabixel Basic is CC BY 4.0** (ArabianDev,
  https://arabiandev.itch.io/arabixel-basic-font), and so are
  `arabixel.psfu` and the font file and generated table in
  feckless-libs-for-m5tab5/components/feckless_graphics_handler's
  `fonts/arabixel`; its shaping code is MIT. CC BY
  (https://creativecommons.org/licenses/by/4.0/) asks for credit, a link
  to the licence and a note of the changes -- the component's README and
  the table's header carry them, and a redistribution keeps
  `fonts/arabixel/LICENSE.txt` with it (`LICENSE-CC-BY` on the card).
- MurmurHash2 is public domain.

## Contributing

Please create a github issue if you wish to comment on translations or features, at https://github.com/Sudrien/defeatist-music-player-for-m5tab5 

If you wish to contribute code, please reas CONTRIBUTING.md and CLAUDE.md for formatting standards.

## "Aurora Player — BT Mode"

- they use codex, I use opus, no worries there
- Yes, installing a ESP32-PICO-D4 module will get you access to classic bluetooth
- I'm writing with the expectation that most people don't want to modify their hardware permanently
- I still can't recommend them until
  - ~~they have an actual public source code repo - it doesn't have to be git~~ https://github.com/UNIZERSION/aurora-player
  - ~~they publish licence information (because the libraries they are using require that)~~
  - they have a better url than https://frolicking-bonbon-c32cfa.netlify.app/
  - 'feedback welcome' ACTUALLY LINKS TO SOME PLACE TO GIVE FEEDBACK
  - they have release notes that are actually release notes

## One last insult

- waveflow for tab5 music player
  - you can even ai generate a logo for the right device
  - you tell people to download ffmpeg and THEN a conversion script????????? When they may or may not have python to begin with???? shmusica the hell
  - it's called "transcoding" by the way
  - Your lack of work assured me that there are layers to vibe coding


