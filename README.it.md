# Defeatist Music Player *per M5Tab5*

[English](README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Español](README.es.md) · [Português](README.pt.md) · [Français](README.fr.md) · **Italiano**

La maggior parte dei lettori multimediali per l'M5Stack Tab5 ti dice di *convertire* prima i tuoi file. Questo no.

L'obiettivo di questo progetto è spremere tutto il potenziale di questo hardware senza modificarlo. Niente saldature, niente accessori che non si possano togliere dopo. Ogni formato che un ESP32-P4 v1.3 possa ragionevolmente gestire senza conoscere segreti.

> Questa è una traduzione automatica; la versione di riferimento è quella inglese, [README.md](README.md). Per le etichette brevi dello schermo, vedi [ABBREVIATIONS.it.md](ABBREVIATIONS.it.md).

![](screenshots/IMG_20261001_151110_126.jpg)

## L'M5Stack Tab5 non è un lettore musicale ideale.

- Pensi che abbia il Bluetooth.
  - Ha il Bluetooth a basso consumo (BLE), il che significa che i dispositivi più vecchi con Bluetooth classico non lo vedranno mai.
  - LE Audio / Auracast richiede un altro cablaggio e altri profili. Potrebbe funzionare riflashando il C6, ma serve [attrezzatura speciale](https://docs.m5stack.com/en/guide/restore_factory/m5tab5_c6_wifi).
- Ha una presa per cuffie con microfono.
  - Ottima per delle cuffie con microfono. O un cavo AUX. O, in teoria, per registrare.
  - Ma niente ascolta i tasti del telecomando sul cavo. Si possono collegare, a quanto pare. Il che, di nuovo, vuol dire attrezzatura speciale (ma non troppo).
- Schermo e touch sono gestiti dallo stesso chip. Si può spegnere la retroilluminazione per risparmiare energia, ma non si può spegnere del tutto lo schermo.
- E tutto il pasticcio dei controller dello schermo.
  - Prima uscita (2025.5.9): controller dello schermo ILI9881C separato + controller touch GT911
  - 2025.10.14: passato al controller integrato schermo-touch (TDDI) ST7123
  - 2026.4.28: il chip del controller è passato da ST7123 a ST7121 (è quello che mi è arrivato)

## I tre scenari

1. Non ho memoria, ma ho il Wi-Fi (o un adattatore Ethernet): puoi ascoltare la radio via internet.
2. Ho memoria, ma niente musica: puoi registrare file FLAC da ascoltare dopo.
3. Ho memoria e musica: questo è il tuo lettore musicale — con o senza cuffie, adattatori USB Audio Class (UAC) supportati.

## Ecco cosa sono riuscito a far funzionare su ESP-IDF ~~5.5.5~~ 6.1

- Inserimento a caldo di scheda microSD e chiavetta USB
  - La microSD è preferibile. Consuma meno.
  - Monta comunque l'USB in automatico se c'è, purché l'indicatore USB sia verde. Se non lo è, riaccendi l'alimentazione USB nelle impostazioni.
- Supporto exFAT
  - Provate schede SDHC e SDXC (anche se la seconda è morta dopo una settimana — non per colpa del software). SDUC no. File audio grandi come un Blu-ray suoneranno? Boh.
- Passaggio automatico dalle cuffie all'altoparlante interno quando si scollegano, e viceversa
  - L'icona accanto al cursore del volume mostra cosa sta suonando davvero — un altoparlante, le cuffie, o `UAC` quando un dispositivo audio USB ha l'uscita. Un tocco silenzia e riattiva.
- Supporto a tutte (per quanto ne so) le varianti di MP3. Questo coso ha libreria di riserva dopo libreria di riserva. Flac, ogg, wav, gli standard ci sono. E WAV, WAV G.711, IMA ADPCM, AIFF/AIFC, MP2, e Opus e MP3 dentro MP4... e DSD: DSF e DFF in DSD64, DSD128 e DSD256, filtrati a PCM 44,1 kHz, a 3 volte il tempo reale o più anche in DSD256 (il DFF compresso DST è rifiutato, dicendolo).
- Visualizzazione della copertina: che l'immagine sia nel file, o sia il cover.jpg / folder.jpg / front.jpg dell'album accanto.
- Stato della batteria, a parole in fondo alla riga di stato: `BATT 73%`, `CHRG 73%`, `CHARGED`, `NO BATT`.
- Wi-Fi sulla riga di stato: verde connesso, giallo in connessione, grigio spento.
- Controllo del volume
- Riproduci/pausa
- Inizio brano / brano precedente (doppio tocco, e continua a toccare)
- Brano successivo
- Spegnimento dello schermo
- Trascina per spostarti nel brano. In tutti i formati della lista sopra.
- Il pulsante dell'ordine di riproduzione scorre ONE / ALL / RPT / EAT / RND / RPT1 — cosa fa ciascuno, e ogni altra etichetta breve dello schermo, è in [ABBREVIATIONS.it.md](ABBREVIATIONS.it.md).
- Forma d'onda del volume sulla barra di avanzamento. Mi sembrava figo.
- Supporto USB Audio Class (UAC) — quel dongle "aggiungi le cuffie Bluetooth alla mia PS5" funziona anche qui. Solo porta USB-A.
- La pausa toglie l'alimentazione all'amplificatore.
- Cache in SDRAM. Se noti stranezze 20 secondi prima di un cambio brano, apri una issue.
- Supporto ReplayGain. La prima volta che ascolti un brano per intero, Defeatist lo ascolta con te — così nelle volte successive alza i brani più bassi e abbassa quelli più alti, entro limiti ragionevoli. Ragionevoli secondo [BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en).
  - La forma d'onda della barra viene dallo stesso ascolto. Finché un brano non è stato sentito tutto una volta, la sua barra è grigia.
  - Saltare o spostarsi durante quel primo ascolto lo annulla — riproverà la prossima volta.
  - Questi metadati stanno in un `.songname.rgcache` nascosto. Il calcolo non si può spegnere; le regolazioni del volume sì, nelle impostazioni.
- ARK 12 copre una buona parte di Unicode, ma non è perfetta.
- Riapre l'ultimo brano ascoltato all'avvio. Senza farlo partire.
- Dissolvenza di 3 secondi quando si toglie il supporto.
- Crossfade configurabile.
- Rispetta davvero i dati di riproduzione senza pause (gapless).
- Radio internet tramite l'API di <https://www.radio-browser.info>, o lista inserita a mano. Questo è territorio da "attaccato alla presa".
  - Stream MP3, AAC e Ogg, e HLS (`.m3u8`) con AAC o MP3 in segmenti semplici o MPEG-TS. Non ancora: HLS cifrato o fMP4, e i link `.pls`/`.m3u` che serve una stazione.
- Titoli e nomi di stazione in arabo, legati e disposti da destra a sinistra, contro il margine destro.
- Timer di spegnimento (fino a 2 ore, a passi di 15 minuti).
- Spegnimento dopo 15 min - 2 h senza riprodurre, registrare né toccare — separato dal timer. `IDLE` sulla riga di stato è verde mentre conta e giallo mentre qualcosa lo trattiene; il pulsante laterale lo riaccende.
- Protezione batteria scarica: sotto 6,3 V per 30 s a batteria, finisce qualsiasi registrazione e si spegne, prima di scaricare il pacco al punto di danneggiarlo. Non ancora provato con una scarica reale.
- Controllo della luminosità.
- Network Time Protocol (se il Wi-Fi è configurato).
- L'orologio con batteria tampone tiene l'ora anche da spento, così le registrazioni hanno il nome giusto senza Wi-Fi; l'NTP lo corregge quando può.
- Inserimento manuale di radio internet dal portale web del Wi-Fi.
- Preferiti con la stella.
- Adattatori Ethernet USB: CDC-ECM (Realtek RTL8152 provato; RTL8153 stessa strada, non provato) e un porting dell'[ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix), entrambi confermati sulla scheda.
- Cue sheet.
  - Perfino in cache.
- m3u/m3u8 — almeno tramite MPD.
- Ah già, supporto a [Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) — sì, dovrebbe voler dire anche controllo da Home Assistant.
- Interfaccia web HTTPS (il certificato è autofirmato, dovrai accettarlo).
- Registrazione audio, visto che l'hardware è lì, in FLAC.
  - con un indicatore di livello mentre registra.
- una riga di stato sotto il volume: alimentazione USB, MPD, HTTPS e i minuti rimasti del timer. Verde è acceso.
- Oddio, ho guardato l'elenco app di M5Launcher, sistemiamo subito l'ordine del titolo.
- Lingue dell'interfaccia (English, 简体中文, 日本語, Español, Português, Français, Italiano), da scegliere nell'ingranaggio Impostazioni >> scheda BUILD.
- Supporto a [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher)
  - uscita di ritorno al launcher
  - importazione delle credenziali Wi-Fi
- Supporto ad [Avoidant](https://github.com/Sudrien/avoidant-launcher-for-m5tab5): avvia il `.elf` direttamente dalla scheda
- Ho separato librerie per https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 ... un errore? forse
- Qualche filtro
  - regolazione dei bassi
  - regolazione degli acuti
  - cancellazione della voce basata sullo stereo
  - eco configurabile
  - passa-alto
  - passa-basso
  - regolazione dell'ampiezza
  - polvere (crepitio del vinile)
  - filtro flutter
  - filtro wow
- velocità di riproduzione (per i file)
  - Sono numeri da giradischi, ci arriverai.
- Integrazione con https://podcastindex.org/
  - ti servirà un'e-mail e dovrai creare un account per avere una chiave API
- File APE, almeno alcune varianti.
- File DSD
- Il porting nella scatola in spazio utente (Userspace Box)
- Controlli in stile hotspot per quando non hai una vera rete Wi-Fi
- Approvazione sullo schermo del Tab5 per collegare i telecomandi
- Reti Wi-Fi aggiunte sullo schermo stesso del Tab5, con la tastiera a schermo
- Coreano, con Galmuri11. Solo il latino è integrato; i font degli altri alfabeti vanno sulla scheda, in `/.feckless/fonts`, e propone di scaricarli la prima volta che ne serve uno
- Telecomandi in linea delle cuffie USB e tasti multimediali delle tastiere

## Cosa potrebbe succedere

- Più gestione di crash e disastri; ehi, puoi sempre collegarlo a `idf.py monitor` e vedere cosa esce.

## Cosa non può succedere con il codice pubblicato attuale

- Altro che la ricarica dalla porta USB Type-C — non è cablata per altro.
- Supporto ai dongle Bluetooth classico (UAC è stabile; il Bluetooth generico richiede uno stack non supportato).
- Ripresa per singolo file.
- Hub USB.
  - Si accorge che ne hai collegato uno? Sì.
  - Può usare dispositivi di velocità diverse? NO. Non con le attuali librerie Espressif.
- I file con DRM sono fuori discussione.

## Possibili problemi

- Feckless ora gestisce Wi-Fi ed Ethernet fuori dallo spazio utente. Potrebbe dare problemi se sono collegati entrambi.
- Ricaricare da un USB-C poco potente + batteria inserita + schermo acceso può dare quello che sembra un fischio dell'altoparlante, ma non lo è. Prendi un cavo USB migliore, un hub migliore, un collegamento diretto al caricatore. Sei a corto di ampere.
- I cavi AUX non sono per forza schermati abbastanza contro tutto quello che potresti avere intorno. Vale il "allontana il telefono" dell'elettromagnetismo.

## Licenze

- Questo codice è MIT, come i componenti di feckless-libs-for-m5tab5 che scarica via git (22, che seguono il branch `main` di feckless-libs; `dependencies.lock` registra il commit) — tranne `usb_host_msc`, `usb_host_uac`, la parte IDF di `fatfs` e i font, sotto.
- minimp3 è CC0-1.0 (dedica al pubblico dominio). Nessun obbligo di attribuzione. Non è nel repository: `m5tab5/cmake/vendored.cmake` lo scarica a un commit fissato e controlla uno SHA256, quindi il sorgente resta verificabile.
- esp_audio_codec è distribuito come **archivi precompilati** sotto la licenza ESPRESSIF MIT. Gratuito, ma la concessione è limitata al silicio Espressif. Qui va bene; da sapere prima di copiare questo codice altrove.
- pngle (kikuchan) e miniz (Rich Geldreich et al.) sono MIT, scaricati come minimp3, da feckless_image_handler. L'unica condizione della MIT è che l'avviso di copyright e di permesso accompagni «tutte le copie o porzioni sostanziali», e un'immagine firmware è una copia: una ridistribuzione binaria porta i loro avvisi (le intestazioni di `pngle.c` e `miniz.c` scaricati) insieme al `LICENSE` di questo progetto.
- stb_image (JPEG e GIF; il decoder JPEG di ultima istanza, in feckless_image_handler) è di Sean Barrett, a scelta sotto MIT o Unlicense (pubblico dominio). Questo progetto lo prende sotto Unlicense, quindi non aggiunge avvisi da portare. Il wrapper è MIT.
- J40 (Kang Seonghoon), il decoder JPEG XL di feckless_image_handler, è di pubblico dominio, scaricato allo stesso modo. Nessun avviso da portare.
- **`feckless-libs-for-m5tab5/components/usb_host_msc` e `feckless-libs-for-m5tab5/components/usb_host_uac` sono di Espressif, Apache-2.0, non MIT.** Sono copie incluse e modificate dei driver di classe di esp-usb; ognuna conserva il proprio file di licenza, e i file modificati conservano le intestazioni SPDX di Espressif con una riga «Modified by» sotto (sezione 4(b) di Apache-2.0); i manifest inclusi dicono `license: "Apache-2.0"`. Una ridistribuzione porta quei file di licenza.
- Il fatfs con exFAT che `feckless-libs-for-m5tab5/components/fatfs` include in fase di configurazione è il componente di IDF (Apache-2.0) attorno a FatFs di ChaN (licenza FatFs, un avviso in stile BSD a una clausola da conservare).
- **TJpgDec è di ChaN, con una licenza sua**, e arriva come componente `espressif/esp_jpeg`. Permissiva — libera per uso personale e commerciale, ridistribuzione del sorgente consentita — ma l'avviso di copyright va conservato, quindi viaggia con una ridistribuzione come la OFL del font. Usato solo come ripiego, per le copertine che il decoder JPEG hardware non riesce ad allocare: il decoder del P4 non ha scaler, quindi una copertina da 3000 px vuole 17 MB di PSRAM in un solo blocco e non li ottiene.
- **I font non sono MIT, e la maggior parte non è nel firmware.** Il firmware porta solo `ark12_min`, una piccola tabella latina ricavata da Ark Pixel. Tutto il resto — il resto di Ark Pixel, l'hangul di Galmuri11, Arabixel Basic e un supplemento IPA disegnato con i tratti di Ark — sono sei file PSF2 sulla scheda, in `/.feckless/fonts`, scaricati su richiesta dalla release di feckless-libs che questa build fissa. Ogni file di licenza è scaricato accanto ai font che copre, quindi la copia sulla scheda porta la sua.
- **Il font Ark Pixel è SIL OFL-1.1, e lo è tutto ciò che ne deriva**: `ark12_min` nel firmware, le tabelle `ark12` in feckless-libs-for-m5tab5/components/feckless_graphics_handler (`fonts/ark12`), e `ark12-half.psfu`, `ark12-full.psfu` e i due file `supplement-*.psfu`. Convertire i PNG dei glifi rende quei file una Versione Modificata secondo la sezione 5 della OFL, che deve restare sotto la OFL. Non è un problema — la OFL consente esplicitamente di includerli in software con qualsiasi licenza, e solo i file del font sono vincolati — ma `fonts/ark12/LICENSE-OFL` deve accompagnare qualsiasi ridistribuzione, compresa un'immagine firmware, e i font non devono essere venduti da soli. Ark non dichiara alcun Nome di Font Riservato (Reserved Font Name), quindi il derivato non doveva essere rinominato; si chiama `ark12` comunque, perché non è la Versione Originale.
- **Galmuri11 è SIL OFL-1.1** (Lee Minseo, <https://github.com/quiple/galmuri>). Il suo hangul è `galmuri11-full.psfu`, e la sua licenza, `LICENSE-OFL-galmuri`, lo accompagna alle stesse condizioni di quella di Ark.
- **Arabixel Basic è CC BY 4.0** (ArabianDev, <https://arabiandev.itch.io/arabixel-basic-font>), e lo sono anche `arabixel.psfu` e il file del font e la tabella generata in `fonts/arabixel` di feckless-libs-for-m5tab5/components/feckless_graphics_handler; il codice di shaping è MIT. La CC BY (<https://creativecommons.org/licenses/by/4.0/>) chiede attribuzione, un link alla licenza e una nota delle modifiche — il README del componente e l'intestazione della tabella li riportano, e una ridistribuzione conserva `fonts/arabixel/LICENSE.txt` (`LICENSE-CC-BY` sulla scheda).
- MurmurHash2 è di pubblico dominio.

## Contribuire

Se vuoi commentare le traduzioni o le funzionalità, apri una issue su GitHub, su https://github.com/Sudrien/defeatist-music-player-for-m5tab5

Se vuoi contribuire con del codice, leggi CONTRIBUTING.md e CLAUDE.md per le regole di formattazione.

## «Aurora Player — BT Mode»

- loro usano Codex, io uso Opus, nessun problema
- Sì, installare un modulo ESP32-PICO-D4 dà accesso al Bluetooth classico
- Scrivo partendo dal presupposto che la maggior parte delle persone non voglia modificare l'hardware in modo permanente
- Non posso ancora consigliarli finché
  - ~~non avranno un vero repository pubblico del codice sorgente (non deve per forza essere git)~~ https://github.com/UNIZERSION/aurora-player
  - ~~non pubblicheranno le informazioni sulle licenze (le librerie che usano lo richiedono)~~
  - non avranno un URL migliore di https://frolicking-bonbon-c32cfa.netlify.app/
  - 'feedback welcome' NON PORTERÀ DAVVERO DA QUALCHE PARTE DOVE LASCIARE UN PARERE
  - non avranno note di rilascio che siano davvero note di rilascio

## Un'ultima frecciata

- waveflow for tab5 music player
  - puoi persino generare con l'IA un logo per il dispositivo giusto
  - dite alla gente di scaricare ffmpeg e POI uno script di conversione????????? Quando magari non hanno nemmeno Python per cominciare???? shmusica, ma dai
  - comunque si chiama "transcodifica"
  - La vostra mancanza di lavoro mi ha assicurato che il vibe coding ha i suoi livelli
