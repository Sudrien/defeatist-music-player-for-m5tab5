# Defeatist Music Player *para M5Tab5*

[English](README.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [Español](README.es.md) · **Português** · [Français](README.fr.md) · [Italiano](README.it.md)

A maioria dos players de mídia para o M5Stack Tab5 manda você *converter* seus arquivos primeiro. Este não.

O objetivo deste projeto é tirar o máximo deste hardware sem modificá-lo. Sem solda, sem acessório que não possa ser removido depois. Todo formato que um ESP32-P4 v1.3 consiga tratar razoavelmente sem conhecer segredos.

> Esta é uma tradução automática, em português do Brasil; a versão de referência é a inglesa, [README.md](README.md). Para as etiquetas curtas da tela, veja [ABBREVIATIONS.pt.md](ABBREVIATIONS.pt.md).

![](screenshots/IMG_20261001_151110_126.jpg)

## O M5Stack Tab5 não é um player de música ideal.

- Você acha que ele tem Bluetooth.
  - Tem Bluetooth de baixa energia (BLE), o que significa que aparelhos mais antigos com Bluetooth clássico nunca vão enxergá-lo.
  - LE Audio / Auracast exige outra fiação e outros perfis. Talvez funcione regravando o C6, mas isso exige [equipamento especial](https://docs.m5stack.com/en/guide/restore_factory/m5tab5_c6_wifi).
- Tem uma entrada de headset.
  - Ótimo para um headset. Ou um cabo AUX. Ou, em teoria, para gravar.
  - Mas nada escuta os botões do controle no fio. Dá para ligá-los, dizem. O que, de novo, significa equipamento especial (mas nem tanto).
- A tela e o toque são controlados pelo mesmo chip. Dá para apagar a luz de fundo para economizar energia, mas não dá para desligar a tela por completo.
- E toda a bagunça dos controladores de tela.
  - Lançamento inicial (2025.5.9): controlador de tela ILI9881C separado + controlador de toque GT911
  - 2025.10.14: passou para o controlador integrado tela-toque (TDDI) ST7123
  - 2026.4.28: o CI do controlador mudou de ST7123 para ST7121 (foi o que me mandaram)

## Os três cenários

1. Não tenho armazenamento, mas tenho Wi-Fi (ou um adaptador Ethernet): dá para ouvir rádio pela internet.
2. Tenho armazenamento, mas não tenho música: dá para gravar arquivos FLAC para ouvir depois.
3. Tenho armazenamento e música: este é o seu player de música — com ou sem fones, com suporte a adaptadores USB Audio Class (UAC).

## Isto é o que consegui fazer funcionar no ESP-IDF ~~5.5.5~~ 6.1

- Hotplug de cartão microSD e pendrive USB
  - O microSD é o preferido. Gasta menos energia.
  - Mesmo assim ele monta o USB automaticamente se houver, desde que o indicador USB esteja verde. Se não estiver, ligue de novo a alimentação USB nos ajustes.
- Suporte a exFAT
  - Cartões SDHC e SDXC foram testados (mesmo que o último tenha morrido depois de uma semana — não foi culpa do software). SDUC não. Arquivos de áudio do tamanho de um Blu-ray tocam? Sei lá.
- Troca automática do headset para o alto-falante interno ao desconectar, e vice-versa
  - O ícone ao lado do controle de volume mostra qual saída está tocando de verdade — um alto-falante, fones, ou `UAC` quando um dispositivo de áudio USB está com a saída. Tocar nele muta e desmuta.
- Suporte a todas (até onde sei) as variantes de MP3. Esta coisa tem biblioteca de reserva atrás de biblioteca de reserva. Flac, ogg, wav, os padrões estão aqui. E WAV, WAV G.711, IMA ADPCM, AIFF/AIFC, MP2, e Opus e MP3 dentro de MP4... e DSD: DSF e DFF em DSD64, DSD128 e DSD256, filtrados para PCM de 44,1 kHz, a 3x o tempo real ou mais mesmo em DSD256 (DFF comprimido com DST é recusado, pelo nome).
- Exibição de capa: seja a imagem dentro do arquivo, seja o cover.jpg / folder.jpg / front.jpg do álbum ao lado dele.
- Estado da bateria, por extenso no fim da linha de status: `BATT 73%`, `CHRG 73%`, `CHARGED`, `NO BATT`.
- Wi-Fi na linha de status: verde conectado, amarelo conectando, cinza desligado.
- Controle de volume
- Tocar/pausar
- Início da faixa / faixa anterior (toque duplo e continue tocando)
- Próxima faixa
- Desligar a tela
- Arrastar para avançar/voltar. Em todos os formatos da lista acima.
- O botão de ordem de reprodução alterna ONE / ALL / RPT / EAT / RND / RPT1 — o que cada um faz, e todas as outras etiquetas curtas da tela, está em [ABBREVIATIONS.pt.md](ABBREVIATIONS.pt.md).
- Forma de onda do volume na barra de progresso. Achei legal.
- Suporte a USB Audio Class (UAC) — aquele adaptador de "colocar fone Bluetooth no meu PS5" funciona aqui também. Só na porta USB-A.
- Pausar corta a alimentação do amplificador.
- Cache em SDRAM. Se notar coisas estranhas uns 20 segundos antes de uma troca de música, abra uma issue.
- Suporte a ReplayGain. Na primeira vez que você ouve uma música inteira, o Defeatist ouve junto — assim, nas próximas vezes, ele aumenta as músicas mais baixas e abaixa as mais altas, dentro do razoável. Razoável segundo a [BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en).
  - A forma de onda da barra de progresso vem dessa mesma escuta. Até a música ser ouvida inteira uma vez, a barra fica cinza.
  - Pular ou avançar durante essa primeira escuta a cancela — ele tenta de novo na próxima.
  - Esses metadados ficam num `.songname.rgcache` oculto. Não dá para desligar o cálculo; dá para desligar os ajustes de volume nos ajustes.
- A ARK 12 cobre boa parte do Unicode, mas não é perfeita.
- Reabre a última música tocada ao iniciar. Sem tocar sozinho.
- Fade de 3 segundos ao remover a mídia.
- Crossfade configurável.
- Respeita de verdade os dados de reprodução sem intervalo (gapless).
- Rádio pela internet via API do <https://www.radio-browser.info>, ou lista manual. Isso é território de "preso na tomada".
  - Streams MP3, AAC e Ogg, e HLS (`.m3u8`) com AAC ou MP3 em segmentos puros ou MPEG-TS. Ainda não: HLS criptografado ou fMP4, e links `.pls`/`.m3u` que uma estação serve.
- Títulos e nomes de estação em árabe, ligados e dispostos da direita para a esquerda, contra a margem direita.
- Timer de desligamento (até 2 horas, em intervalos de 15 minutos).
- Desliga depois de 15 min a 2 h sem tocar, gravar ou ser tocado — separado do timer. `IDLE` na linha de status fica verde enquanto conta e amarelo enquanto algo o segura; o botão lateral liga de novo.
- Proteção de bateria fraca: abaixo de 6,3 V por 30 s na bateria, termina qualquer gravação e se desliga, antes de descarregar o pack a ponto de danificá-lo. Ainda não testado numa descarga real.
- Controle de brilho.
- Network Time Protocol (se o Wi-Fi estiver configurado).
- O relógio com bateria mantém a hora depois de desligar, então as gravações recebem o nome certo sem Wi-Fi; o NTP corrige quando pode.
- Cadastro manual de rádios pela internet no portal web do Wi-Fi.
- Favoritos com estrela.
- Adaptadores Ethernet USB: CDC-ECM (Realtek RTL8152 testado; RTL8153 mesmo caminho, não testado) e uma adaptação do [ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix), ambos confirmados na placa.
- Cue sheets.
  - Com cache, inclusive.
- m3u/m3u8 — pelo menos via MPD.
- Ah, é, suporte a [Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) — sim, isso deve significar controle pelo Home Assistant também.
- Interface web em HTTPS (o certificado é autoassinado, você vai ter que aceitá-lo).
- Gravação de áudio, já que o hardware está ali mesmo, em FLAC.
  - com um medidor de nível enquanto grava.
- uma linha de status sob o volume: alimentação USB, MPD, HTTPS e os minutos restantes do timer. Verde é ligado.
- Meu Deus, olhei a lista de apps do M5Launcher, vamos corrigir essa ordem do título agora mesmo.
- Idiomas da interface (English, 简体中文, 日本語, Español, Português, Français, Italiano), escolha na engrenagem de Ajustes >> aba BUILD.
- Suporte ao [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher)
  - voltar ao launcher
  - importar credenciais de Wi-Fi
- Suporte ao [Avoidant](https://github.com/Sudrien/avoidant-launcher-for-m5tab5): rode o `.elf` direto do cartão
- Separei bibliotecas para https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 ... um erro? talvez
- Alguns filtros
  - ajuste de graves
  - ajuste de agudos
  - cancelamento de voz pelo estéreo
  - eco configurável
  - passa-altas
  - passa-baixas
  - ajuste de largura
  - poeira (chiado de vinil)
  - filtro de flutter
  - filtro de wow
- velocidade de reprodução (para arquivos)
  - São números de toca-discos, você vai entender.
- Integração com https://podcastindex.org/
  - você vai precisar de um e-mail e criar uma conta para ter uma chave de API
- Arquivos APE, pelo menos algumas variantes.
- Arquivos DSD
- A adaptação para a caixa em espaço de usuário (Userspace Box)
- Controles estilo hotspot para quando você não tem uma rede Wi-Fi de verdade
- Aprovação na tela do Tab5 para conectar controles remotos
- Redes Wi-Fi adicionadas na própria tela do Tab5, com o teclado na tela
- Coreano, com Galmuri11. Só o latino vem embutido; as fontes dos outros alfabetos ficam no cartão, em `/.feckless/fonts`, e ele oferece baixá-las na primeira vez que uma for necessária
- Controles inline de headsets USB e teclas de mídia de teclados

## O que pode acontecer

- Mais tratamento de falhas e desastres; ei, você sempre pode ligar no `idf.py monitor` e ver o que sai.

## O que não pode acontecer com o código publicado atual

- Qualquer coisa além de carregar pela porta USB Type-C — ela não está ligada para isso.
- Suporte a adaptadores Bluetooth clássico (UAC é estável; Bluetooth genérico precisa de uma pilha não suportada).
- Retomar por arquivo.
- Hubs USB.
  - Ele percebe que você plugou um? Sim.
  - Ele consegue usar dispositivos de velocidades diferentes? NÃO. Não com as bibliotecas atuais da Espressif.
- Arquivos com DRM, nem pensar.

## Problemas possíveis

- O Feckless agora cuida do Wi-Fi e da Ethernet fora do espaço de usuário. Pode dar problema se os dois estiverem conectados.
- Carregar por um USB-C fraco + bateria colocada + tela ligada pode dar o que parece um chiado no alto-falante, mas não é. Arrume um cabo USB melhor, um hub melhor, uma ligação direta no carregador. Está faltando ampere.
- Cabos AUX não são necessariamente blindados o bastante contra tudo o que pode estar por perto. Vale o "afasta o celular" do eletromagnetismo.

## Licenças

- Este código é MIT, assim como os componentes do feckless-libs-for-m5tab5 que ele puxa por git (22, acompanhando a branch `main` do feckless-libs; o `dependencies.lock` registra o commit) — exceto `usb_host_msc`, `usb_host_uac`, a parte do IDF no `fatfs` e as fontes, abaixo.
- minimp3 é CC0-1.0 (dedicação ao domínio público). Sem obrigação de atribuição. Não fica no repositório: `m5tab5/cmake/vendored.cmake` baixa num commit fixo e confere um SHA256, então o código-fonte continua auditável.
- esp_audio_codec vem como **arquivos pré-compilados** sob a licença ESPRESSIF MIT. Gratuita, mas a concessão se limita ao silício da Espressif. Aqui tudo bem; vale saber antes que este código seja copiado para outro lugar.
- pngle (kikuchan) e miniz (Rich Geldreich et al.) são MIT, baixados do mesmo jeito que o minimp3, pelo feckless_image_handler. A única condição da MIT é que o aviso de copyright e de permissão acompanhe "todas as cópias ou partes substanciais", e uma imagem de firmware é uma cópia: uma redistribuição binária leva os avisos deles (os cabeçalhos de `pngle.c` e `miniz.c` baixados) junto com o `LICENSE` deste projeto.
- stb_image (JPEG e GIF; o decodificador JPEG de último recurso, no feckless_image_handler) é de Sean Barrett, à escolha entre MIT ou Unlicense (domínio público). Este projeto o usa sob a Unlicense, então não acrescenta aviso nenhum. O wrapper é MIT.
- J40 (Kang Seonghoon), o decodificador JPEG XL do feckless_image_handler, é domínio público, baixado do mesmo jeito. Nenhum aviso a levar.
- **`feckless-libs-for-m5tab5/components/usb_host_msc` e `feckless-libs-for-m5tab5/components/usb_host_uac` são da Espressif, Apache-2.0, não MIT.** São cópias incluídas e corrigidas dos drivers de classe do esp-usb; cada uma mantém seu arquivo de licença, e os arquivos alterados mantêm os cabeçalhos SPDX da Espressif com uma linha "Modified by" logo abaixo (seção 4(b) da Apache-2.0); os manifestos incluídos dizem `license: "Apache-2.0"`. Uma redistribuição leva esses arquivos de licença.
- O fatfs com exFAT que `feckless-libs-for-m5tab5/components/fatfs` inclui na configuração é o componente do IDF (Apache-2.0) em torno do FatFs do ChaN (licença FatFs, um aviso estilo BSD de uma cláusula que precisa ser mantido).
- **TJpgDec é do ChaN, sob licença própria**, e chega como o componente `espressif/esp_jpeg`. Permissiva — livre para uso pessoal e comercial, redistribuição do código permitida — mas o aviso de copyright precisa ser mantido, então vai junto numa redistribuição, assim como a OFL da fonte. Usado só como reserva, para capas que o decodificador JPEG por hardware não consegue alocar: o decodificador do P4 não tem escalonador, então uma capa de 3000 px pede 17 MB de PSRAM num bloco só e não consegue.
- **As fontes não são MIT, e a maioria nem está no firmware.** O firmware leva só o `ark12_min`, uma pequena tabela latina tirada da Ark Pixel. Todo o resto — o restante da Ark Pixel, o hangul da Galmuri11, a Arabixel Basic e um suplemento IPA desenhado com traços da Ark — são seis arquivos PSF2 no cartão, em `/.feckless/fonts`, baixados sob pedido do release do feckless-libs que esta build fixa. Cada arquivo de licença é baixado ao lado das fontes que cobre, então a cópia no cartão leva a sua.
- **A Ark Pixel Font é SIL OFL-1.1, e também tudo feito a partir dela**: o `ark12_min` no firmware, as tabelas `ark12` em feckless-libs-for-m5tab5/components/feckless_graphics_handler (`fonts/ark12`), e `ark12-half.psfu`, `ark12-full.psfu` e os dois arquivos `supplement-*.psfu`. Converter os PNGs dos glifos torna esses arquivos uma Versão Modificada segundo a seção 5 da OFL, que precisa continuar sob a OFL. Isso não é problema — a OFL permite explicitamente empacotar com software sob qualquer licença, e só os arquivos de fonte ficam vinculados — mas `fonts/ark12/LICENSE-OFL` precisa acompanhar qualquer redistribuição, inclusive uma imagem de firmware, e as fontes não podem ser vendidas sozinhas. A Ark não declara Nome de Fonte Reservado (Reserved Font Name), então a derivada não precisou ser renomeada; chama-se `ark12` mesmo assim, porque não é a Versão Original.
- **Galmuri11 é SIL OFL-1.1** (Lee Minseo, <https://github.com/quiple/galmuri>). O hangul dela é `galmuri11-full.psfu`, e a licença, `LICENSE-OFL-galmuri`, vai junto nos mesmos termos da Ark.
- **Arabixel Basic é CC BY 4.0** (ArabianDev, <https://arabiandev.itch.io/arabixel-basic-font>), assim como `arabixel.psfu` e o arquivo de fonte e a tabela gerada em `fonts/arabixel` de feckless-libs-for-m5tab5/components/feckless_graphics_handler; o código de shaping é MIT. CC BY (<https://creativecommons.org/licenses/by/4.0/>) pede crédito, um link para a licença e uma nota das alterações — o README do componente e o cabeçalho da tabela trazem isso, e uma redistribuição mantém `fonts/arabixel/LICENSE.txt` junto (`LICENSE-CC-BY` no cartão).
- MurmurHash2 é domínio público.

## Como contribuir

Se quiser comentar as traduções ou os recursos, abra uma issue no GitHub, em https://github.com/Sudrien/defeatist-music-player-for-m5tab5

Se quiser contribuir com código, leia o CONTRIBUTING.md e o CLAUDE.md para os padrões de formatação.

## "Aurora Player — BT Mode"

- eles usam Codex, eu uso Opus, sem problema aí
- Sim, instalar um módulo ESP32-PICO-D4 dá acesso ao Bluetooth clássico
- Escrevo partindo do princípio de que a maioria das pessoas não quer modificar o hardware de forma permanente
- Ainda não consigo recomendá-los até que
  - ~~tenham um repositório público de código-fonte de verdade (não precisa ser git)~~ https://github.com/UNIZERSION/aurora-player
  - ~~publiquem as informações de licença (porque as bibliotecas que usam exigem isso)~~
  - tenham uma URL melhor que https://frolicking-bonbon-c32cfa.netlify.app/
  - 'feedback welcome' DE FATO LEVE A ALGUM LUGAR PARA DAR FEEDBACK
  - tenham notas de versão que sejam de fato notas de versão

## Uma última alfinetada

- waveflow for tab5 music player
  - dá até para gerar por IA um logo para o aparelho certo
  - vocês mandam o pessoal baixar o ffmpeg e DEPOIS um script de conversão????????? Quando eles podem nem ter Python para começo de conversa???? shmusica, faça-me o favor
  - aliás, isso se chama "transcodificação"
  - A sua falta de trabalho me garantiu que existem camadas no vibe coding
