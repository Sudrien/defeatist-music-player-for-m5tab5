# IDF 6 moved cJSON out of the tree: it is the registry's espressif/cjson
# (idf_component.yml), whose component is `cjson`. `usb` is espressif/usb,
# pulled in by usb_host_msc and usb_host_uac's manifests.
# esp_driver_ledc and esp_driver_usb_serial_jtag are named because IDF 6's
# `driver` no longer brings them along.
set(DMP_JSON cjson)

# 8087: one directory, two builds. ../elf/ sets DEFEATIST_ELF and builds the
# player into an ELF for esp_elf, checked against the feckless ABI -- every
# source here but the three that are the shim's (standalone.c, shim_import.c,
# nvsns.c); the top level builds those and launcher.c, which ui.c uses too,
# runs ../elf/ and embeds what it made. The shape is Errant's,
# Lothesome's, Unprofitable Mahjong's and Spurious's.
#
# u-defeatist-0028: the ELF is for a feckless box (feckless-libs' umode
# branch), and the shim runs it in one: standalone.c is the whole of a
# launcher. In the ELF, beside the player's sources: elf_main.c (was
# boxed/'s boxed_main.c), absent.c (what a box does not answer, as the
# app's own functions), absent_codec.c with -DDEFEATIST_BOXED_CODEC=OFF,
# and feckless_storage_handler's storage_list.c, whose reader calls the
# app's filter for every entry -- something a launcher cannot do.
idf_build_get_property(_dmp_elf DEFEATIST_ELF)

if(NOT _dmp_elf)
    idf_component_register(
        SRCS "standalone.c" "nvsns.c"   # u-defeatist-0059: launcher.c + shim_import.c are feckless_launcher + feckless_shim_import now
             "uifont.c" "uifont_tab.c"   # 9007: the screen text's glyphs, built in
        INCLUDE_DIRS "."
        PRIV_REQUIRES feckless_abi feckless_abi_storage feckless_abi_network
                      feckless_abi_nvs feckless_abi_image feckless_abi_crypto
                      feckless_abi_audio   # 8093: the shim gives the ELF the codec
                      nvs_flash app_update spi_flash esp_driver_usb_serial_jtag
                      feckless_drivers feckless_storage_handler
                      feckless_network_handler feckless_nvs_handler ${DMP_JSON}
                      feckless_umode feckless_box_calls       # u-defeatist-0028: the box
                      feckless_graphics_handler               # u-defeatist-0028: the panel first
                      feckless_launcher feckless_shim_import   # u-defeatist-0059
    )
    # 9007: gfx.c's call to the card's fonts lands in uifont.c
    # first, so every language's screen text draws without the card
    # (tools/gen_uifont.py). -u keeps the wrapper in from libmain.a.
    target_link_libraries(${COMPONENT_LIB} INTERFACE
        "-Wl,--wrap=fontfiles_glyph" "-Wl,-u,__wrap_fontfiles_glyph")
    if(NOT CMAKE_BUILD_EARLY_EXPANSION)
        include(ExternalProject)
        idf_build_get_property(_idf_path IDF_PATH)
        idf_build_get_property(_target IDF_TARGET)
        idf_build_get_property(_build_dir BUILD_DIR)
        idf_build_get_property(_sdkconfig SDKCONFIG)
        idf_build_get_property(_project_dir PROJECT_DIR)
        idf_build_get_property(_project_ver PROJECT_VER)

        set(_elf_dir "${_build_dir}/elf")
        set(_elf "${_elf_dir}/defeatist_player.app.elf")
        # u-defeatist-0028: esp_audio_codec through the box by default;
        # -DDEFEATIST_BOXED_CODEC=OFF builds the ELF without it
        # (absent_codec.c), for a launcher that does not link the codec.
        if(NOT DEFINED DEFEATIST_BOXED_CODEC)
            set(DEFEATIST_BOXED_CODEC ON)
        endif()
        if(DEFEATIST_BOXED_CODEC)
            set(_dmp_codec ON)
        else()
            set(_dmp_codec OFF)
        endif()

        externalproject_add(defeatist_elf
            SOURCE_DIR "${_project_dir}/elf"
            BINARY_DIR "${_elf_dir}"
            CMAKE_ARGS -DIDF_PATH=${_idf_path}
                       -DIDF_TARGET=${_target}
                       -DSDKCONFIG=${_elf_dir}/sdkconfig
                       -DDEFEATIST_HOST_SDKCONFIG=${_sdkconfig}
                       -DDEFEATIST_PROJECT_VER=${_project_ver}
                       # u-defeatist-0028: the codec setting, to the ELF's build
                       -DDEFEATIST_BOXED_CODEC=${_dmp_codec}
                       # u-defeatist-0026: what CMake 4.5 passes by itself (policy
                       # CMP0225), given here so it does not warn and every
                       # CMake does the same. Nothing is installed.
                       -DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>
                       # u-defeatist-0039: elf_loader's unstripped copy,
                       # <name>.app.elf.debug, saved before its strip. The
                       # ELF a launcher loads is stripped as before.
                       -DELF_LOADER_KEEP_DEBUG_ELF=ON
            CMAKE_GENERATOR "Unix Makefiles"
            BUILD_COMMAND make elf
            BUILD_ALWAYS 1
            BUILD_BYPRODUCTS "${_elf}" "${_elf}.debug"
            INSTALL_COMMAND ""
        )

        # elf/ checked it against the ABI as it linked it; embedding
        # waits for that.
        add_dependencies(${COMPONENT_LIB} defeatist_elf)

        # u-defeatist-0028: and a copy beside the .bin,
        # build/defeatist_player.app.elf, the file a launcher is given (its
        # name, up to the first '_', is the NVS namespace Avoidant gives it).
        add_custom_command(TARGET defeatist_elf POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_elf}" "${_build_dir}/defeatist_player.app.elf"
            # u-defeatist-0039: and its symbols beside it, for addr2line on
            # the link addresses feckless_umode logs ("from 0x... in the app")
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_elf}.debug" "${_build_dir}/defeatist_player.app.elf.debug"
            VERBATIM)

        # u-defeatist-0057: embedded compressed, so the .bin fits a 3 MB
        # slot for other launchers. The file is the ELF's length, 4 bytes
        # little-endian, then a zlib stream; standalone.c inflates it into
        # PSRAM with the ROM's tinfl before the load. The ELF a launcher is
        # given (build/defeatist_player.app.elf) is the plain one.
        idf_build_get_property(_python PYTHON)
        set(_elfz "${_build_dir}/defeatist_player.app.elfz")
        add_custom_command(OUTPUT "${_elfz}"
            COMMAND ${_python} -c "import sys,zlib,struct; d=open(sys.argv[1],'rb').read(); open(sys.argv[2],'wb').write(struct.pack('<I',len(d))+zlib.compress(d,9))" "${_elf}" "${_elfz}"
            DEPENDS defeatist_elf "${_elf}"
            COMMENT "Compressing defeatist_player.app.elf"
            VERBATIM)
        add_custom_target(defeatist_elfz DEPENDS "${_elfz}")
        add_dependencies(${COMPONENT_LIB} defeatist_elfz)
        target_add_binary_data(${COMPONENT_LIB} "${_elfz}" BINARY)
    endif()
    return()
endif()

idf_component_register(
    SRCS "player.c" "decoder.c" "albumart.c" "covertag.c" "folderart.c" "tagextra.c" "mediacache.c" "ui.c"
         "playlist.c" "settings.c"
       "browser.c" "panel.c" "i18n.c" "i18n_tab.c" "duration.c" "cbrseek.c" "flacseek.c" "oggseek.c" "tsseek.c" "mp4seek.c" "waveform.c" "replaygain.c" "loudness.c"
         "portal.c" "portalweb.c" "dnsreply.c"
         "sleeppage.c" "streamprobe.c" "netstream.c" "netdec.c" "stations.c" "favorites.c" "starred.c" "streamgain.c" "radiobrowser.c" "bench.c" "cuedir.c" "cardtime.c" "mediacat.c" "mediawalk.c" "mediasync.c" "medialib.c" "mediadir.c" "rateconv.c" "varispeed.c" "fx.c" "radiokeep.c" "heapmap.c" "flacenc.c" "recorder.c" "beam.c"
         "mpdqueue.c" "mpdproto.c" "mpdfilter.c" "casefold_tab.c" "mpduri.c" "mpdmode.c" "mpdidle.c" "mpd.c" "uireq.c" "m3uline.c" "urlclean.c" "remote.c" "approve.c" "podindex.c" "poddl.c" "remoteproto.c" "wifijoin.c"
         "netform.c" "wifiadd.c"   # u-defeatist-0048: adding a network on the screen
         "hotspot.c"               # u-defeatist-0049: Wi-Fi off / on / hotspot
         "fonts.c"                 # 8149: the fonts from the card
         "elf_main.c" "absent.c"     # u-defeatist-0028: the box's entry; what a box does not answer
    INCLUDE_DIRS "."
    EMBED_FILES "remote_i18n.html.gz"    # 6028: generated from remote.html; 6127: gzipped
                "favicon.ico"
    REQUIRES feckless_abi feckless_abi_storage feckless_abi_network   # 8087
             feckless_abi_nvs feckless_abi_image feckless_abi_crypto
             feckless_abi_audio   # 8093: esp_audio_codec's headers; its code is the launcher's
             driver esp_app_format esp_driver_i2c esp_driver_i2s esp_driver_sdmmc
             esp_driver_ledc esp_driver_usb_serial_jtag esp_lcd esp_lcd_touch fatfs sdmmc
             usb usb_host_msc usb_host_uac esp_timer lwip ${DMP_JSON}
             nvs_flash esp_netif esp_event esp_http_server esp_https_server esp_http_client mbedtls
             esp_usbh_asix iot_eth iot_usbh_ecm iot_usbh_cdc
             app_update spi_flash   # u-defeatist-0059: absent.c fakes esp_ota_ops + esp_partition for feckless_launcher
             feckless_launcher   # u-defeatist-0059: ui.c's exit button; its esp_* calls hit absent.c's fakes
             feckless_network_handler feckless_storage_handler   # 6053
             feckless_nvs_handler   # 8064
             feckless_drivers   # 6054
             feckless_graphics_handler   # 6055: gfx, lcd, ark12, arabixel
             feckless_image_handler   # 8069: every decoder, the fit, the ico converter; miniz.h
             feckless_box_libc        # u-defeatist-0028: linked into the ELF
             feckless_keyboard        # u-defeatist-0048: netform's keys; into the ELF
    PRIV_REQUIRES minimp3
)

# u-defeatist-0028: esp_audio_codec through the box unless built with
# -DDEFEATIST_BOXED_CODEC=OFF, which puts absent_codec.c in the app.
if(NOT DEFINED DEFEATIST_BOXED_CODEC OR DEFEATIST_BOXED_CODEC)
    set_property(SOURCE elf_main.c APPEND PROPERTY COMPILE_DEFINITIONS DEFEATIST_BOXED_CODEC=1)
else()
    target_sources(${COMPONENT_LIB} PRIVATE "absent_codec.c")
endif()

# u-defeatist-0028: storage_list.c from feckless_storage_handler, compiled
# into the app: its reader calls the app's filter for every entry.
idf_component_get_property(_sh feckless_storage_handler COMPONENT_DIR)
target_sources(${COMPONENT_LIB} PRIVATE "${_sh}/src/storage_list.c")

# Heap integrity checkpoints, off by default. Build with
#   idf.py -DHEAPCHECK=1 build
# to have main/heapcheck.h's HEAP_CHECK() name the last subsystem to run
# before the heap went bad. See its header for why that is the question
# worth asking. Pair with CONFIG_HEAP_POISONING_COMPREHENSIVE to catch
# the write itself rather than the next free.
# The waveform scan, off by default as of 0101. Build with
#   idf.py -DWAVEFORM=1 build
# to put it back. It reads the whole file to draw the seek bar's envelope,
# which on a Xing-less MP3 is the second whole-file read of the same track
# -- decoder_open()'s index build is the first. Off until that duplication
# is resolved; the code is intentionally still compiled, see do_walk().
if(WAVEFORM)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE WAVEFORM_SCAN=1)
    message(STATUS "waveform envelope scan ENABLED")
endif()

# 5092's --wrap of eh_host_port_dma_alloc moved to
# feckless-network-handler's CMakeLists.txt with hostedwrap.c (6053).

# 8031: the files nothing waits on, at -Os. sdkconfig.defaults keeps
# COMPILER_OPTIMIZATION_PERF for the whole app (the DPI underrun fixes
# lean on it), and the app was past its 3 MB slot with the partition table
# off limits, so what gives is code that runs on no timing path: the MPD
# server (5245's three files and its four small ones but mpdqueue, which the
# player's next-track path reads), the web pages and the portal, the podcast,
# station and radio-browser lists, the certificate and Wi-Fi join code, the
# launcher import. NOT here, and not to be added without a board run: player,
# ui, panel and browser (drawing), albumart/decoder (decode), fx, varispeed,
# rateconv, loudness, replaygain, flacenc, recorder, waveform, bench, netstream
# and netdec (they feed a decoder), and the *seek files (they run at track
# start). Per source file and APPENDed, as decoder.c's -O3 is (5276), so it
# lands after IDF's -O2; O3CHECK below is after this, so it still wins.
# The proof it took: build/compile_commands.json has -Os on these entries.
set_property(SOURCE
        mpd.c mpdproto.c mpdfilter.c mpdidle.c mpdmode.c mpduri.c
        remote.c remoteproto.c portal.c portalweb.c dnsreply.c sleeppage.c
        poddl.c podindex.c radiobrowser.c stations.c favorites.c starred.c
        approve.c wifijoin.c launcher.c netform.c wifiadd.c hotspot.c
    APPEND PROPERTY COMPILE_OPTIONS -Os)
# 8032: -Os inlines further, and -Wformat-truncation then sees ranges it did
# not at -O2 (poddl.c's picture path was the first). Those files only, a
# warning and not an error, so one build lists every such snprintf at once
# instead of stopping at the first. Each one in the log gets fixed at its
# snprintf and this comes out when the log has none.
set_property(SOURCE
        mpd.c mpdproto.c mpdfilter.c mpdidle.c mpdmode.c mpduri.c
        remote.c remoteproto.c portal.c portalweb.c dnsreply.c sleeppage.c
        poddl.c podindex.c radiobrowser.c stations.c favorites.c starred.c
        approve.c wifijoin.c launcher.c netform.c wifiadd.c hotspot.c
    APPEND PROPERTY COMPILE_OPTIONS -Wno-error=format-truncation)

# 5277: every file in main at -O3, off by default. Build with
#   idf.py -DO3CHECK=1 build
# to have GCC's stronger -O3 analysis -- deeper inlining, more unrolling,
# more paths followed -- look at all of main, not only decoder.c (5276).
# A CHECK, not a shipping setting: 5276 measured -O3 no faster here and
# 13 KB bigger for minimp3 alone. IDF builds with -Werror=all, so what it
# finds stops the build. Not cached away: a later plain `idf.py build`
# keeps O3CHECK in CMakeCache.txt until `idf.py -DO3CHECK=0 build`.
#
# Per source file, APPENDed, and not target_compile_options(): GCC takes
# the last -O it is given, and a source file's options come after the
# component's, where IDF's own -O2 is -- the order 5245's -Os relied on.
# APPEND keeps decoder.c's own options (5276).
if(O3CHECK)
    get_target_property(_o3_srcs ${COMPONENT_LIB} SOURCES)
    set_property(SOURCE ${_o3_srcs} APPEND PROPERTY COMPILE_OPTIONS -O3)
    message(STATUS "O3CHECK: main compiled at -O3 (a warning check, not a release build)")
endif()

# 5279: minimp3's decode cost in CPU cycles, logged every ~30 s of audio
# and at the end of each MP3 track. Off by default. Build with
#   idf.py -DDECBENCH=1 build
# and compare the "DECBENCH track" lines between builds. Like O3CHECK and
# HEAPCHECK it stays in CMakeCache.txt until `-DDECBENCH=0`.
if(DECBENCH)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DECBENCH=1)
    message(STATUS "DECBENCH: minimp3 decode cycles logged")
endif()

# 6113: the writer's Fx sheet and turntable speed in CPU cycles, logged
# every 30 s of output as "FXBENCH" lines: the average share of one core
# and the worst chunk's. Off by default. Build with
#   idf.py -DFXBENCH=1 build
# Like DECBENCH it stays in CMakeCache.txt until `-DFXBENCH=0`.
if(FXBENCH)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE FXBENCH=1)
    message(STATUS "FXBENCH: Fx and varispeed cycles logged")
endif()

# 6113: fx.c and varispeed.c at -O3, off by default, for FXBENCH's A/B:
#   idf.py -DFXBENCH=1 -DFXO3=1 build
# against the same with -DFXO3=0. Per source file and APPENDed, as
# decoder.c's -O3 is (5276), so it lands after IDF's -O2. Keep it only if
# the board says so (5280 is how that was decided for decoder.c). The
# proof it took: fx.c's entry in build/compile_commands.json has -O3.
if(FXO3)
    set_property(SOURCE fx.c varispeed.c APPEND PROPERTY COMPILE_OPTIONS -O3)
    message(STATUS "FXO3: fx.c and varispeed.c at -O3")
endif()

# 8110: check every APE frame against its own CRC while playing, so
# `ape timing`'s "bad frames" counts something. Off by default: it costs a
# few percent of the decode. Build with  idf.py -DAPECRC=1 build
if(APECRC)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE APE_CHECK_CRC=1)
    message(STATUS "APECRC: every APE frame checked against its CRC")
endif()

if(HEAPCHECK)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE HEAPCHECK=1)
    message(STATUS "heap integrity checkpoints ENABLED (slow)")
endif()

# minimp3 is a header-only library compiled into decoder.c, so its
# warnings land on our source. Upstream is clean under -Wall but trips
# -Wunused-function when MINIMP3_ONLY_SIMD-style paths are compiled out,
# which they are on RISC-V.
set_source_files_properties(decoder.c PROPERTIES COMPILE_FLAGS
    "-Wno-unused-function")

# 5276: decoder.c at -O3 -- minimp3, the one decoder compiled from source.
# Here and not in the top-level CMakeLists.txt: a source file property
# reaches only targets made in the same directory, and this component's
# target is made here, so from the top level it never arrived and the
# file built at -O2. -O3 trips -Wstringop-overflow on minimp3's iscf[40]
# (minimp3.h:696-697); a false positive -- the largest index the loop can
# reach is 38 -- so it is kept a warning rather than an error.
set_source_files_properties(decoder.c PROPERTIES COMPILE_OPTIONS
    "-O3;-Wno-error=stringop-overflow")
