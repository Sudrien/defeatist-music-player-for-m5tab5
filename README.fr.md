# Defeatist Music Player *pour M5Tab5*

[English](README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Español](README.es.md) · [Português](README.pt.md) · **Français** · [Italiano](README.it.md)

La plupart des lecteurs multimédias pour le M5Stack Tab5 vous demandent d'abord de *convertir* vos fichiers. Pas celui-ci.

Le but de ce projet est de tirer tout le potentiel de ce matériel sans le modifier. Pas de soudure, pas d'accessoire qu'on ne puisse retirer ensuite. Tous les formats qu'un ESP32-P4 v1.3 peut raisonnablement gérer sans connaître de secrets.

> Ceci est une traduction automatique ; la version de référence est l'anglaise, [README.md](README.md). Pour les étiquettes courtes de l'écran, voir [ABBREVIATIONS.fr.md](ABBREVIATIONS.fr.md).

![](screenshots/IMG_20261001_151110_126.jpg)

## Le M5Stack Tab5 n'est pas un lecteur de musique idéal.

- Vous croyez qu'il a du Bluetooth.
  - Il a du Bluetooth basse consommation (BLE), ce qui veut dire que les appareils plus anciens en Bluetooth classique ne le verront jamais.
  - LE Audio / Auracast demande un autre câblage et d'autres profils. Ça pourrait marcher en reflashant le C6, mais il faut pour cela du [matériel spécial](https://docs.m5stack.com/en/guide/restore_factory/m5tab5_c6_wifi).
- Il a une prise casque.
  - Parfait pour un casque-micro. Ou un câble AUX. Ou, en théorie, pour enregistrer.
  - Mais rien n'écoute les boutons de télécommande du câble. On peut les câbler, paraît-il. Ce qui, là encore, veut dire du matériel spécial (mais pas trop).
- L'écran et le tactile sont pilotés par la même puce. On peut éteindre le rétroéclairage pour économiser l'énergie, mais pas éteindre complètement l'écran.
- Et tout le bazar des contrôleurs d'écran.
  - Première version (2025.5.9) : contrôleur d'écran ILI9881C séparé + contrôleur tactile GT911
  - 2025.10.14 : passage au contrôleur intégré écran-tactile (TDDI) ST7123
  - 2026.4.28 : le circuit est passé du ST7123 au ST7121 (c'est celui que j'ai reçu)

## Les trois cas de figure

1. Je n'ai pas de stockage, mais j'ai du Wi-Fi (ou un adaptateur Ethernet) : vous pouvez écouter la radio sur Internet.
2. J'ai du stockage, mais pas de musique : vous pouvez enregistrer des fichiers FLAC pour les écouter plus tard.
3. J'ai du stockage et de la musique : voici votre lecteur de musique — avec ou sans écouteurs, adaptateurs USB Audio Class (UAC) pris en charge.

## Voici ce que j'ai réussi à faire marcher sous ESP-IDF ~~5.5.5~~ 6.1

- Branchement à chaud de la carte microSD et de la clé USB
  - La microSD est préférable. Elle consomme moins.
  - Il monte quand même l'USB automatiquement s'il est là, tant que l'indicateur USB est vert. S'il ne l'est pas, rallumez l'alimentation USB dans les réglages.
- Prise en charge d'exFAT
  - Des cartes SDHC et SDXC ont été testées (même si la seconde est morte au bout d'une semaine — pas la faute du logiciel). SDUC, non. Des fichiers audio de la taille d'un Blu-ray passeront-ils ? Aucune idée.
- Bascule automatique du casque vers le haut-parleur intégré au débranchement, et inversement
  - L'icône à côté du curseur de volume montre ce qui joue vraiment — un haut-parleur, un casque, ou `UAC` quand un périphérique audio USB a la sortie. Un appui coupe et rétablit le son.
- Prise en charge de toutes (à ma connaissance) les variantes de MP3. Ce truc a bibliothèque de secours sur bibliothèque de secours. Flac, ogg, wav, les classiques sont là. Et WAV, WAV G.711, IMA ADPCM, AIFF/AIFC, MP2, et Opus et MP3 dans du MP4... et le DSD : DSF et DFF en DSD64, DSD128 et DSD256, filtrés en PCM 44,1 kHz, à 3 fois le temps réel ou mieux même en DSD256 (le DFF compressé en DST est refusé, en le nommant).
- Affichage de la pochette : l'image dans le fichier, ou le cover.jpg / folder.jpg / front.jpg de l'album à côté.
- État de la batterie, en toutes lettres au bout de la ligne d'état : `BATT 73%`, `CHRG 73%`, `CHARGED`, `NO BATT`.
- Wi-Fi sur la ligne d'état : vert connecté, jaune en connexion, gris éteint.
- Réglage du volume
- Lecture/pause
- Début du morceau / morceau précédent (double appui, et continuez d'appuyer)
- Morceau suivant
- Mise en veille de l'écran
- Glisser pour se déplacer dans le morceau. Dans tous les formats de la liste ci-dessus.
- Le bouton d'ordre de lecture fait défiler ONE / ALL / RPT / EAT / RND / RPT1 — ce que fait chacun, et toutes les autres étiquettes courtes de l'écran, est dans [ABBREVIATIONS.fr.md](ABBREVIATIONS.fr.md).
- Forme d'onde du volume sur la barre de progression. Je trouvais ça cool.
- Prise en charge de l'USB Audio Class (UAC) — ce dongle « ajouter un casque Bluetooth à ma PS5 » marche ici aussi. Port USB-A uniquement.
- La pause coupe l'alimentation de l'ampli.
- Cache en SDRAM. Si des choses bizarres arrivent 20 secondes avant un changement de morceau, ouvrez une issue.
- Prise en charge de ReplayGain. La première fois que vous écoutez un morceau en entier, Defeatist l'écoute avec vous — ensuite il monte les morceaux plus faibles et baisse les plus forts, dans la limite du raisonnable. Raisonnable au sens de [BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en).
  - La forme d'onde de la barre de progression vient de la même écoute. Tant qu'un morceau n'a pas été entendu en entier une fois, sa barre est grise.
  - Sauter ou se déplacer pendant cette première écoute l'annule — il réessaiera la prochaine fois.
  - Ces métadonnées sont dans un `.songname.rgcache` caché. On ne peut pas désactiver le calcul, mais on peut désactiver les ajustements de volume dans les réglages.
- ARK 12 couvre une bonne partie d'Unicode, mais pas tout.
- Rouvre le dernier morceau joué au démarrage. Sans le lancer.
- Fondu de 3 secondes au retrait du support.
- Fondu enchaîné réglable.
- Respecte vraiment les données de lecture sans blanc (gapless).
- Radio internet via l'API de <https://www.radio-browser.info>, ou une liste saisie à la main. C'est le territoire « branché sur secteur ».
  - Flux MP3, AAC et Ogg, et HLS (`.m3u8`) avec de l'AAC ou du MP3 en segments bruts ou MPEG-TS. Pas encore : le HLS chiffré ou fMP4, ni les liens `.pls`/`.m3u` que sert une station.
- Titres et noms de station en arabe, liés et disposés de droite à gauche, contre la marge droite.
- Minuterie de sommeil (jusqu'à 2 heures, par pas de 15 minutes).
- Extinction après 15 min à 2 h sans lecture, enregistrement ni toucher — distincte de la minuterie. `IDLE` sur la ligne d'état est vert pendant le compte à rebours et jaune quand quelque chose le retient ; le bouton latéral le rallume.
- Garde batterie faible : sous 6,3 V pendant 30 s sur batterie, il termine tout enregistrement et s'éteint, avant de vider la batterie au point de l'abîmer. Pas encore testé lors d'une vraie décharge.
- Réglage de la luminosité.
- Network Time Protocol (si le Wi-Fi est configuré).
- L'horloge sauvegardée par pile garde l'heure après extinction, donc les enregistrements sont bien nommés sans Wi-Fi ; NTP la corrige quand il peut.
- Ajout manuel de radios Internet depuis le portail web Wi-Fi.
- Favoris étoilés.
- Adaptateurs Ethernet USB : CDC-ECM (Realtek RTL8152 testé ; RTL8153 même chemin, non testé) et un portage de l'[ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix), tous deux confirmés sur la carte.
- Fichiers cue.
  - Même mis en cache.
- m3u/m3u8 — au moins via MPD.
- Ah oui, prise en charge de [Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) — oui, ça devrait vouloir dire contrôle par Home Assistant aussi.
- Interface web en HTTPS (le certificat est auto-signé, il faudra l'accepter).
- Enregistrement audio, puisque le matériel est là, en FLAC.
  - avec un vumètre pendant l'enregistrement.
- une ligne d'état sous le volume : alimentation USB, MPD, HTTPS et les minutes restantes de la minuterie. Vert, c'est allumé.
- Mon Dieu, j'ai regardé la liste d'apps de M5Launcher, corrigeons cet ordre du titre tout de suite.
- Langues de l'interface (English, 简体中文, 日本語, Español, Português, Français, Italiano), à choisir dans l'engrenage Réglages >> onglet BUILD.
- Prise en charge de [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher)
  - retour au launcher
  - import des identifiants Wi-Fi
- Prise en charge d'[Avoidant](https://github.com/Sudrien/avoidant-launcher-for-m5tab5) : lancez le `.elf` directement depuis la carte
- J'ai séparé des bibliothèques pour https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 ... une erreur ? peut-être
- Quelques filtres
  - réglage des basses
  - réglage des aigus
  - suppression de voix basée sur la stéréo
  - écho réglable
  - passe-haut
  - passe-bas
  - réglage de la largeur
  - poussière (craquements de vinyle)
  - filtre de flutter
  - filtre de wow
- vitesse de lecture (pour les fichiers)
  - Ce sont des chiffres de platine, vous comprendrez.
- Intégration de https://podcastindex.org/
  - il vous faudra une adresse e-mail et créer un compte pour obtenir une clé d'API
- Fichiers APE, au moins certaines variantes.
- Fichiers DSD
- Le portage dans la boîte en espace utilisateur (Userspace Box)
- Des commandes façon point d'accès pour quand vous n'avez pas de vrai réseau Wi-Fi
- Approbation sur l'écran du Tab5 pour connecter des télécommandes
- Réseaux Wi-Fi ajoutés sur l'écran même du Tab5, avec le clavier à l'écran
- Le coréen, avec Galmuri11. Seul le latin est intégré ; les polices des autres écritures vont sur la carte, dans `/.feckless/fonts`, et il propose de les télécharger la première fois qu'il en faut une
- Télécommandes filaires de casques USB et touches multimédia de claviers

## Ce qui pourrait arriver

- Plus de gestion des plantages et des catastrophes ; hé, vous pouvez toujours brancher `idf.py monitor` et voir ce qui sort.

## Ce qui ne peut pas arriver avec le code publié actuel

- Autre chose que la charge par le port USB Type-C — il n'est pas câblé pour ça.
- Les dongles Bluetooth classique (l'UAC est stable ; le Bluetooth générique demande une pile non prise en charge).
- La reprise par fichier.
- Les hubs USB.
  - Peut-il voir que vous en avez branché un ? Oui.
  - Peut-il utiliser des périphériques de vitesses différentes ? NON. Pas avec les bibliothèques actuelles d'Espressif.
- Les fichiers avec DRM, c'est non.

## Problèmes possibles

- Feckless gère désormais le Wi-Fi et l'Ethernet hors de l'espace utilisateur. Cela peut poser problème si les deux sont connectés.
- Charger depuis un USB-C trop faible + batterie en place + écran allumé peut donner ce qui ressemble à un sifflement du haut-parleur, mais n'en est pas un. Prenez un meilleur câble USB, un meilleur hub, une connexion directe au chargeur. Vous manquez d'ampères.
- Les câbles AUX ne sont pas forcément assez blindés contre tout ce que vous pouvez avoir autour. Le « éloignez votre téléphone » de l'électromagnétisme s'applique.

## Licences

- Ce code est sous MIT, comme les composants de feckless-libs-for-m5tab5 qu'il tire par git (22, qui suivent la branche `main` de feckless-libs ; `dependencies.lock` note le commit) — sauf `usb_host_msc`, `usb_host_uac`, la partie IDF de `fatfs` et les polices, ci-dessous.
- minimp3 est sous CC0-1.0 (dédicace au domaine public). Aucune obligation d'attribution. Pas dans le dépôt : `m5tab5/cmake/vendored.cmake` le télécharge à un commit fixé et vérifie un SHA256, donc la source reste auditable.
- esp_audio_codec est livré en **archives précompilées** sous la licence ESPRESSIF MIT. Gratuit, mais la concession se limite au silicium Espressif. Pas de souci ici ; bon à savoir avant de copier ce code ailleurs.
- pngle (kikuchan) et miniz (Rich Geldreich et al.) sont sous MIT, téléchargés comme minimp3, par feckless_image_handler. La seule condition de la MIT est que l'avis de copyright et de permission accompagne « toutes les copies ou parties substantielles », et une image de firmware est une copie : une redistribution binaire emporte leurs avis (les en-têtes de `pngle.c` et `miniz.c` téléchargés) avec le `LICENSE` de ce projet.
- stb_image (JPEG et GIF ; le décodeur JPEG de dernier recours, dans feckless_image_handler) est de Sean Barrett, au choix sous MIT ou sous l'Unlicense (domaine public). Ce projet le prend sous l'Unlicense, il n'ajoute donc aucun avis à emporter. L'enveloppe est sous MIT.
- J40 (Kang Seonghoon), le décodeur JPEG XL de feckless_image_handler, est dans le domaine public, téléchargé de la même façon. Aucun avis à emporter.
- **`feckless-libs-for-m5tab5/components/usb_host_msc` et `feckless-libs-for-m5tab5/components/usb_host_uac` sont d'Espressif, sous Apache-2.0, pas MIT.** Ce sont des copies intégrées et corrigées des pilotes de classe d'esp-usb ; chacune garde son fichier de licence, et les fichiers modifiés gardent les en-têtes SPDX d'Espressif avec une ligne « Modified by » en dessous (section 4(b) d'Apache-2.0) ; les manifestes intégrés indiquent `license: "Apache-2.0"`. Une redistribution emporte ces fichiers de licence.
- Le fatfs avec exFAT que `feckless-libs-for-m5tab5/components/fatfs` intègre à la configuration est le composant d'IDF (Apache-2.0) autour de FatFs de ChaN (licence FatFs, un avis de type BSD à une clause qu'il faut conserver).
- **TJpgDec est de ChaN, sous sa propre licence**, et arrive comme composant `espressif/esp_jpeg`. Permissive — libre pour un usage personnel et commercial, redistribution des sources autorisée — mais l'avis de copyright doit être conservé, il voyage donc avec une redistribution comme l'OFL de la police. Utilisé seulement en secours, pour les pochettes que le décodeur JPEG matériel ne peut pas allouer : le décodeur du P4 n'a pas de mise à l'échelle, donc une pochette de 3000 px réclame 17 Mo de PSRAM d'un seul bloc et ne les obtient pas.
- **Les polices ne sont pas sous MIT, et la plupart ne sont pas dans le firmware.** Le firmware n'embarque que `ark12_min`, une petite table latine tirée d'Ark Pixel. Tout le reste — le reste d'Ark Pixel, le hangul de Galmuri11, Arabixel Basic et un supplément API dessiné avec les traits d'Ark — ce sont six fichiers PSF2 sur la carte, dans `/.feckless/fonts`, téléchargés à la demande depuis la version de feckless-libs que fixe ce build. Chaque fichier de licence est téléchargé à côté des polices qu'il couvre, donc la copie sur la carte emporte la sienne.
- **La police Ark Pixel est sous SIL OFL-1.1, et tout ce qui en est tiré aussi** : `ark12_min` dans le firmware, les tables `ark12` de feckless-libs-for-m5tab5/components/feckless_graphics_handler (`fonts/ark12`), et `ark12-half.psfu`, `ark12-full.psfu` et les deux fichiers `supplement-*.psfu`. Convertir les PNG des glyphes fait de ces fichiers une Version Modifiée au sens de la section 5 de l'OFL, qui doit rester sous l'OFL. Ce n'est pas un problème — l'OFL autorise explicitement l'empaquetage avec un logiciel sous n'importe quelle licence, et seuls les fichiers de police sont liés — mais `fonts/ark12/LICENSE-OFL` doit accompagner toute redistribution, y compris une image de firmware, et les polices ne doivent pas être vendues seules. Ark ne déclare aucun Nom de Police Réservé (Reserved Font Name), la dérivée n'avait donc pas à être renommée ; elle s'appelle `ark12` quand même, parce que ce n'est pas la Version Originale.
- **Galmuri11 est sous SIL OFL-1.1** (Lee Minseo, <https://github.com/quiple/galmuri>). Son hangul est `galmuri11-full.psfu`, et sa licence, `LICENSE-OFL-galmuri`, l'accompagne aux mêmes conditions que celle d'Ark.
- **Arabixel Basic est sous CC BY 4.0** (ArabianDev, <https://arabiandev.itch.io/arabixel-basic-font>), tout comme `arabixel.psfu` et le fichier de police et la table générée de `fonts/arabixel` dans feckless-libs-for-m5tab5/components/feckless_graphics_handler ; son code de mise en forme (shaping) est sous MIT. La CC BY (<https://creativecommons.org/licenses/by/4.0/>) demande une mention, un lien vers la licence et une note des modifications — le README du composant et l'en-tête de la table les portent, et une redistribution garde `fonts/arabixel/LICENSE.txt` avec elle (`LICENSE-CC-BY` sur la carte).
- MurmurHash2 est dans le domaine public.

## Contribuer

Pour commenter les traductions ou les fonctionnalités, ouvrez une issue sur GitHub, à https://github.com/Sudrien/defeatist-music-player-for-m5tab5

Pour contribuer du code, lisez CONTRIBUTING.md et CLAUDE.md pour les règles de mise en forme.

## « Aurora Player — BT Mode »

- ils utilisent Codex, j'utilise Opus, aucun souci de ce côté
- Oui, installer un module ESP32-PICO-D4 donne accès au Bluetooth classique
- J'écris en partant du principe que la plupart des gens ne veulent pas modifier leur matériel de façon permanente
- Je ne peux toujours pas les recommander tant qu'ils
  - ~~n'ont pas un vrai dépôt public du code source (pas forcément git)~~ https://github.com/UNIZERSION/aurora-player
  - ~~ne publient pas les informations de licence (les bibliothèques qu'ils utilisent l'exigent)~~
  - n'ont pas une meilleure URL que https://frolicking-bonbon-c32cfa.netlify.app/
  - 'feedback welcome' NE MÈNE PAS VRAIMENT QUELQUE PART OÙ DONNER SON AVIS
  - n'ont pas des notes de version qui soient vraiment des notes de version

## Une dernière pique

- waveflow for tab5 music player
  - on peut même générer par IA un logo pour le bon appareil
  - vous dites aux gens de télécharger ffmpeg et ENSUITE un script de conversion ????????? Alors qu'ils n'ont peut-être même pas Python au départ ???? shmusica enfin
  - au fait, ça s'appelle du « transcodage »
  - Votre absence de travail m'a assuré qu'il y a des niveaux dans le vibe coding
