# Defeatist Music Player *para M5Tab5*

[English](README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · **Español** · [Português](README.pt.md) · [Français](README.fr.md) · [Italiano](README.it.md)

La mayoría de los reproductores multimedia para M5Tab5 te dicen que primero *conviertas* tus archivos. Este no.

El objetivo de este proyecto es exprimir al máximo el potencial de este hardware sin modificarlo. Sin soldaduras, sin accesorios que no se puedan quitar después. Todo formato que un ESP32-P4 v1.3 pueda manejar razonablemente sin conocer trucos secretos.

> Esta es una traducción automática; la versión canónica es la inglesa [README.md](README.md). Para las etiquetas cortas de pantalla, consulta [ABBREVIATIONS.es.md](ABBREVIATIONS.es.md).

![](screenshots/IMG_20261001_151110_126.jpg)

## El M5Stack Tab5 no es un reproductor de música ideal.

- Crees que tiene Bluetooth.
  - Tiene Bluetooth de baja energía (BLE), lo que significa que los dispositivos antiguos con Bluetooth clásico nunca lo verán.
  - LE Audio / Auracast requiere otro cableado y otros perfiles. Podría funcionar si reflasheas el C6, pero eso exige [equipo especial](https://docs.m5stack.com/en/guide/restore_factory/m5tab5_c6_wifi).
- Tiene un puerto de auriculares (headset).
  - Genial para un headset. O para un cable AUX. O, en teoría, para grabar.
  - Pero no hay nada escuchando los botones en línea del cable. Se pueden cablear, dicen. Lo cual, otra vez, implica equipo especial (aunque no demasiado).
- La pantalla y el táctil los controla el mismo chip. Puedes apagar la retroiluminación para ahorrar energía, pero no puedes apagar la pantalla por completo.
- Y todo el lío de los controladores de pantalla.
  - Lanzamiento inicial (2025.5.9): controlador de pantalla ILI9881C independiente + controlador táctil GT911
  - 2025.10.14: se cambió al controlador integrado pantalla-táctil ST7123 (TDDI)
  - 2026.4.28: el IC del controlador pasó de ST7123 a ST7121 (es el que me enviaron)

## Los tres escenarios

1. No tengo almacenamiento, pero sí Wi-Fi (o un adaptador Ethernet): puedes escuchar radio por Internet.
2. Tengo almacenamiento, pero no música: puedes grabar archivos FLAC para reproducirlos después.
3. Tengo almacenamiento y música: este es tu reproductor de música — con auriculares o sin ellos, con adaptadores USB Audio Class (UAC) admitidos.

## Esto es lo que logré hacer funcionar en ESP-IDF ~~5.5.5~~ 6.1

- Conexión en caliente de tarjeta microSD y memoria USB
  - Se prefiere la microSD. Consume menos energía.
  - Aun así montará el USB automáticamente si está disponible, siempre que el indicador USB esté en verde. Si no lo está, vuelve a activar la alimentación USB en ajustes.
- Compatibilidad con exFAT
  - Se han probado tarjetas SDHC y SDXC (aunque esta última murió tras una semana; no es culpa del software). SDUC no se ha probado. ¿Reproducirá archivos de audio del tamaño de un Blu-ray? Ni idea.
- Conmutación automática entre headset y altavoz interno al desconectar y viceversa
  - El icono junto al control de volumen muestra qué salida está sonando realmente — un altavoz, auriculares, o `UAC` cuando un dispositivo de audio USB tiene la salida. Al tocarlo se silencia y se reactiva.
- Compatibilidad con (hasta donde sé) todas las variantes del formato MP3. Esta cosa tiene biblioteca de reserva tras biblioteca de reserva. Flac, ogg, wav, los estándares están aquí. Y WAV, WAV G.711, IMA ADPCM, AIFF/AIFC, MP2, y Opus y MP3 dentro de MP4... y DSD: DSF y DFF en DSD64, DSD128 y DSD256, filtrados a PCM de 44,1 kHz, a 3 veces tiempo real o más incluso en DSD256 (los DFF comprimidos con DST se rechazan, por su nombre).
- Visualización de carátula: ya sea la imagen incrustada en el archivo, o el cover.jpg / folder.jpg / front.jpg del álbum junto a él.
- Estado de la batería, en palabras al final de la línea de estado: `BATT 73%`, `CHRG 73%`, `CHARGED`, `NO BATT`.
- Wi-Fi en la línea de estado: verde conectado, amarillo conectando, gris apagado.
- Control de volumen
- Reproducir/pausar
- Inicio de la pista / pista anterior (doble toque, y sigue tocando)
- Pista siguiente
- Apagado de pantalla
- Arrastrar para buscar posición. En todos los formatos de la lista anterior.
- El botón de orden de reproducción recorre ONE / ALL / RPT / EAT / RND / RPT1 — qué hace cada uno, y cualquier otra etiqueta corta de la pantalla, está en [ABBREVIATIONS.es.md](ABBREVIATIONS.es.md).
- Forma de onda del volumen sobre la barra de búsqueda. Me pareció genial.
- Compatibilidad con USB Audio Class (UAC) — ese adaptador de "añadir auriculares Bluetooth a mi PS5" también funciona aquí. Solo por el puerto USB-A.
- La pausa corta la alimentación al amplificador.
- Caché en SDRAM. Si notas rarezas unos 20 segundos antes de un cambio de canción, abre un issue.
- Compatibilidad con ReplayGain. La primera vez que escuchas una canción entera, Defeatist la escucha contigo — así, en reproducciones posteriores, sube las canciones más bajas y baja las más altas, dentro de lo razonable. Razonable según [BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en).
  - La forma de onda de la barra de búsqueda viene de esa misma escucha. Hasta que una canción se ha oído entera una vez, su barra es gris lisa.
  - Saltar o buscar durante esa primera escucha la cancela — lo volverá a intentar la próxima vez.
  - Estos metadatos están en un `.songname.rgcache` oculto. No puedes desactivar el cálculo; sí puedes desactivar los ajustes de volumen en ajustes.
- ARK 12 cubre una buena parte de Unicode, pero no es perfecta.
- Reabrir la última canción reproducida al arrancar. No es reproducción automática.
- Fundido de 3 segundos al retirar el medio.
- Crossfade configurable.
- De verdad hace caso a los datos de reproducción sin huecos (gapless).
- Radio por Internet vía la API de <https://www.radio-browser.info>, o por lista manual. Esto es territorio de "atado a la corriente".
  - Flujos MP3, AAC y Ogg, y HLS (`.m3u8`) con AAC o MP3 en segmentos en claro o MPEG-TS. Todavía no: HLS cifrado o fMP4, ni los enlaces `.pls`/`.m3u` que sirve una emisora.
- Títulos y nombres de emisora en árabe, unidos y dispuestos de derecha a izquierda, contra el margen derecho.
- Temporizador de apagado (hasta 2 horas, en pasos de 15 minutos).
- Apagado por inactividad: tras 15 min a 2 h sin reproducir, grabar ni tocar — independiente del temporizador. `IDLE` en la línea de estado está en verde mientras cuenta atrás, y en amarillo mientras algo lo retiene; el botón lateral vuelve a encenderlo.
- Protección de batería baja: por debajo de 6,3 V durante 30 s con la batería, termina cualquier grabación y se apaga solo, antes de dejar el pack tan vacío como para dañarlo. Aún no probado con una descarga real.
- Control de brillo.
- Protocolo de Tiempo de Red (NTP) (si el Wi-Fi está configurado).
- El reloj con respaldo de batería mantiene la hora tras un apagado, así las grabaciones se nombran bien sin Wi-Fi; NTP la corrige cuando puede.
- Alta manual de emisoras de radio por Internet desde el portal web de Wi-Fi.
- Favoritos (Starred Favorites).
- Adaptadores Ethernet por USB: CDC-ECM (Realtek RTL8152 probado; RTL8153 misma ruta, sin probar) y la adaptación de [ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix), ambos confirmados en la placa.
- Hojas Cue.
  - Incluso se guardan en caché.
- m3u/m3u8 — al menos a través de MPD.
- Ah, sí, compatibilidad con [Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) — sí, esto debería significar también control desde Home Assistant.
- Interfaz web por HTTPS (el certificado es autofirmado, así que tendrás que aceptarlo).
- Grabación de audio, ya que el hardware está ahí mismo, en FLAC.
  - con un medidor de nivel mientras graba.
- una línea de estado bajo el volumen: alimentación USB, MPD, HTTPS y los minutos que quedan del temporizador. Verde es encendido.
- Ay, Dios, miré la lista de apps de M5Launcher; arreglemos ya el orden del título.
- Idiomas de la interfaz (English, 简体中文, 日本語, Español, Português, Français, Italiano), se eligen en el engranaje de Ajustes >> pestaña BUILD.
- Compatibilidad con [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher)
  - salir de vuelta al launcher
  - importación de credenciales Wi-Fi
- Compatibilidad con [Avoidant](https://github.com/Sudrien/avoidant-launcher-for-m5tab5): ejecuta el `.elf` directamente desde la tarjeta
- Separé las bibliotecas para https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 ... ¿un error? quizá
- Algunos filtros
  - ajuste de graves
  - ajuste de agudos
  - cancelación de voz basada en el estéreo
  - eco configurable
  - paso alto
  - paso bajo
  - ajuste de anchura
  - polvo (crepitar de vinilo)
  - filtro de flutter
  - filtro de wow
- velocidad de reproducción (para archivos)
  - Son números de tocadiscos, ya lo entenderás.
- Integración con https://podcastindex.org/
  - necesitarás un correo y crear una cuenta para obtener una clave de API
- Archivos APE, al menos algunas variantes.
- Archivos DSD
- La adaptación a la caja en espacio de usuario (Userspace Box)
- Controles tipo punto de acceso para cuando no tienes una red Wi-Fi como es debido
- Aprobación en la pantalla del Tab5 para conectar controles remotos
- Redes Wi-Fi añadidas en la propia pantalla del Tab5, con el teclado en pantalla
- Coreano, con Galmuri11. Solo el latín va incorporado; las fuentes de los demás alfabetos van en la tarjeta, en `/.feckless/fonts`, y ofrece descargarlas la primera vez que hace falta una
- Controles en línea de headsets USB y teclas multimedia de teclados

## Lo que podría pasar

- Más manejo de fallos y catástrofes; oye, siempre puedes conectar `idf.py monitor` y ver qué sale.

## Lo que no puede pasar con el código publicado actual

- Nada que no sea cargar por el puerto USB Type-C — no está cableado para ello.
- Soporte de adaptadores Bluetooth clásico (UAC es estable; el Bluetooth genérico necesita una pila no soportada).
- Reanudación por archivo.
- Hubs USB.
  - ¿Puede saber que has enchufado uno? Sí.
  - ¿Puede usar dispositivos de varias velocidades? NO. No con las bibliotecas actuales de Espressif.
- Los archivos con DRM no son viables.

## Problemas potenciales

- Feckless gestiona ahora el Wi-Fi y el Ethernet fuera del espacio de usuario. Puede dar problemas si ambos están conectados.
- Cargar desde un USB-C con poca potencia + batería puesta + pantalla encendida puede producir lo que parece un zumbido del altavoz, pero no lo es. Consigue un mejor cable USB, un mejor hub, una conexión directa al cargador. Vas escaso de amperios.
- Los cables AUX no están necesariamente lo bastante apantallados contra todo lo que puedas tener alrededor. Aplica el "aleja más el móvil" del electromagnetismo.

## Licencias

- Este código es MIT, igual que los componentes de feckless-libs-for-m5tab5 que se traen por git (22, que siguen la rama `main` de feckless-libs; `dependencies.lock` registra el commit), salvo `usb_host_msc`, `usb_host_uac`, la parte de IDF de `fatfs` y las fuentes (abajo).
- minimp3 es CC0-1.0 (dedicación al dominio público). Sin obligación de atribución. No está en el repositorio: `m5tab5/cmake/vendored.cmake` lo descarga en un commit fijo y comprueba un SHA256, así que la fuente sigue siendo auditable.
- esp_audio_codec se distribuye como **archivos precompilados** bajo la licencia ESPRESSIF MIT. Gratis, pero la concesión se limita al silicio de Espressif. Aquí está bien; conviene saberlo antes de que este código se copie a otra parte.
- pngle (kikuchan) y miniz (Rich Geldreich et al.) son MIT, descargados igual que minimp3, por feckless_image_handler. La única condición de MIT es que el aviso de copyright y de permiso acompañe a «todas las copias o partes sustanciales», y una imagen de firmware es una copia: una redistribución binaria lleva sus avisos (las cabeceras de `pngle.c` y `miniz.c` descargados) junto al `LICENSE` de este proyecto.
- stb_image (JPEG y GIF; el decodificador JPEG de último recurso, en feckless_image_handler) es de Sean Barrett, a elegir entre MIT o la Unlicense (dominio público). Este proyecto lo toma bajo la Unlicense, así que no añade ningún aviso que llevar. El envoltorio es MIT.
- J40 (Kang Seonghoon), el decodificador JPEG XL de feckless_image_handler, es de dominio público y se descarga igual. Ningún aviso que llevar.
- **`feckless-libs-for-m5tab5/components/usb_host_msc` y `feckless-libs-for-m5tab5/components/usb_host_uac` son de Espressif, Apache-2.0, no MIT.** Son copias incluidas y parcheadas de los drivers de clase de esp-usb; cada una conserva su archivo de licencia y los archivos modificados conservan las cabeceras SPDX de Espressif con una línea «Modified by» añadida debajo (sección 4(b) de Apache-2.0); los manifiestos incluidos dicen `license: "Apache-2.0"`. Una redistribución lleva esos archivos de licencia.
- El fatfs con exFAT que `feckless-libs-for-m5tab5/components/fatfs` incluye al configurar es el componente de IDF (Apache-2.0) sobre FatFs de ChaN (licencia FatFs, un aviso tipo BSD de una cláusula que debe conservarse).
- **TJpgDec es de ChaN, bajo su propia licencia**, y llega como el componente `espressif/esp_jpeg`. Permisiva — gratis para uso personal y comercial, se permite redistribuir la fuente — pero hay que conservar el aviso de copyright, así que viaja con una redistribución igual que lo hace la OFL de la fuente. Se usa solo como reserva, para las carátulas que el decodificador JPEG por hardware no puede reservar en memoria: el decodificador del P4 no tiene escalador, así que una carátula de 3000 px quiere 17 MB de PSRAM en un solo bloque y no los consigue.
- **Las fuentes no son MIT, y la mayoría no está en el firmware.** El firmware solo lleva `ark12_min`, una pequeña tabla latina sacada de Ark Pixel. Todo lo demás — el resto de Ark Pixel, el hangul de Galmuri11, Arabixel Basic y un suplemento IPA dibujado con trazos de Ark — son seis archivos PSF2 en la tarjeta, en `/.feckless/fonts`, que se descargan a petición desde la versión de feckless-libs que fija esta compilación. Cada archivo de licencia se descarga junto a las fuentes que cubre, así que la copia de la tarjeta lleva la suya.
- **La fuente Ark Pixel es SIL OFL-1.1, y también todo lo hecho a partir de ella**: `ark12_min` en el firmware, las tablas `ark12` de feckless-libs-for-m5tab5/components/feckless_graphics_handler (`fonts/ark12`), y `ark12-half.psfu`, `ark12-full.psfu` y los dos archivos `supplement-*.psfu`. Convertir los PNG de glifos hace que esos archivos sean una Versión Modificada según la sección 5 de la OFL, que debe seguir bajo la OFL. Esto no es un problema — la OFL permite explícitamente empaquetar con software bajo cualquier licencia, y solo los archivos de fuente quedan sujetos — pero `fonts/ark12/LICENSE-OFL` debe acompañar cualquier redistribución, incluida una imagen de firmware, y las fuentes no deben venderse por separado. Ark no declara Nombre de Fuente Reservado (Reserved Font Name), así que la derivada no tuvo que renombrarse; se llama `ark12` de todos modos, porque no es la Versión Original.
- **Galmuri11 es SIL OFL-1.1** (Lee Minseo, <https://github.com/quiple/galmuri>). Su hangul es `galmuri11-full.psfu`, y su licencia, `LICENSE-OFL-galmuri`, va con él en los mismos términos que la de Ark.
- **Arabixel Basic es CC BY 4.0** (ArabianDev, <https://arabiandev.itch.io/arabixel-basic-font>), y también lo son `arabixel.psfu` y el archivo de fuente y la tabla generada de `fonts/arabixel` en feckless-libs-for-m5tab5/components/feckless_graphics_handler; su código de shaping es MIT. CC BY (<https://creativecommons.org/licenses/by/4.0/>) pide crédito, un enlace a la licencia y una nota de los cambios — el README del componente y la cabecera de la tabla los llevan, y una redistribución conserva `fonts/arabixel/LICENSE.txt` (`LICENSE-CC-BY` en la tarjeta).
- MurmurHash2 es de dominio público.

## Contribuir

Si quieres comentar las traducciones o las funciones, abre un issue en GitHub, en https://github.com/Sudrien/defeatist-music-player-for-m5tab5

Si quieres contribuir código, lee CONTRIBUTING.md y CLAUDE.md para las normas de formato.

## «Aurora Player — BT Mode»

- ellos usan Codex, yo uso Opus, sin problema por ahí
- Sí, instalar un módulo ESP32-PICO-D4 te da acceso al Bluetooth clásico
- Escribo pensando en que la mayoría de la gente no quiere modificar su hardware de forma permanente
- Sigo sin poder recomendarlos hasta que
  - ~~tengan un repositorio público de código fuente de verdad (no tiene que ser git)~~ https://github.com/UNIZERSION/aurora-player
  - ~~publiquen la información de licencias (porque las bibliotecas que usan lo exigen)~~
  - tengan una URL mejor que https://frolicking-bonbon-c32cfa.netlify.app/
  - 'feedback welcome' ENLACE DE VERDAD A ALGÚN SITIO DONDE DAR TU OPINIÓN
  - tengan notas de versión que sean de verdad notas de versión

## Un último insulto

- waveflow for tab5 music player
  - hasta puedes generar con IA un logo para el dispositivo correcto
  - ¿le dices a la gente que descargue ffmpeg y LUEGO un script de conversión????????? ¿cuando puede que ni siquiera tengan Python para empezar???? shmusica, por Dios
  - por cierto, eso se llama "transcodificar"
  - Tu falta de trabajo me aseguró que hay capas en el vibe coding
