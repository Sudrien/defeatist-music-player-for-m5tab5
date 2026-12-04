# Defeatist ミュージックプレーヤー *for M5Tab5*

[English](README.md) · [简体中文](README.zh-CN.md) · **日本語** · [Español](README.es.md) · [Português](README.pt.md) · [Français](README.fr.md) · [Italiano](README.it.md)

たいていの M5Tab5 用メディアプレーヤーは、まずファイルを*変換*しろと言ってくる。これは違う。

このプロジェクトの目標は、ハードウェアに手を加えずにこの端末の潜在能力を限界まで引き出すこと。はんだ付けなし、あとで取り外せないアクセサリもなし。ESP32-P4 v1.3 が裏技なしで無理なく扱えるフォーマットは、すべて対象。

> これは機械翻訳です。正典は英語版 [README.md](README.md)。画面上の短いラベルは [ABBREVIATIONS.ja.md](ABBREVIATIONS.ja.md) を参照。

![](screenshots/IMG_20261001_151110_126.jpg)

## M5Stack Tab5 は理想的な音楽プレーヤーではない。

- Bluetooth があると思っているだろう。
  - あるのは低消費電力 Bluetooth（BLE）だけ。つまりクラシック Bluetooth の古い機器からは永遠に見えない。
  - LE Audio / Auracast には別の配線とプロファイルが要る。C6 を焼き直せば動くかもしれないが、それには[専用機材](https://docs.m5stack.com/en/guide/restore_factory/m5tab5_c6_wifi)が必要。
- ヘッドセット端子がある。
  - ヘッドセットには最適。AUX ケーブルにも。理論上は録音にも。
  - だがインラインのボタンを拾うものは何もない。配線すればできるらしいが、これもまた（そこまで特殊ではない）専用機材が要る。
- ディスプレイとタッチは同じチップが制御している。バックライトは消して節電できるが、ディスプレイを完全に切ることはできない。
- そしてディスプレイドライバの混沌。
  - 初回リリース（2025.5.9）：独立した ILI9881C ディスプレイドライバ + GT911 タッチコントローラ
  - 2025.10.14：ST7123 ディスプレイ・タッチ一体（TDDI）ドライバに変更
  - 2026.4.28：ドライバ IC が ST7123 から ST7121 に変更（手元に届いたのはこれ）

## 3 つのシナリオ

1. ストレージはないが Wi-Fi（またはイーサネットドングル）はある：インターネットラジオを聴ける。
2. ストレージはあるが音楽がない：あとで再生するために FLAC を録音できる。
3. ストレージも音楽もある：これがあなたの音楽プレーヤー。ヘッドホンあり・なし、USB オーディオクラス（UAC）ドングル対応。

## ESP-IDF ~~5.5.5~~ 6.1 で動かせたもの

- microSD カードと USB メモリのホットプラグ
  - microSD がおすすめ。消費電力が少ない。
  - それでも USB インジケータが緑なら、USB があれば自動でマウントする。緑でなければ、設定で USB 給電をオンに戻すこと。
- exFAT 対応
  - SDHC と SDXC カードはテスト済み（後者は 1 週間で死んだが、ソフトのせいではない）。SDUC は未テスト。Blu-ray サイズの音声ファイルは再生できるか？知らん。
- 抜き差しに応じてヘッドセットと内蔵スピーカーを自動で切り替え
  - 音量スライダー横のアイコンが実際に鳴っている出力を示す——スピーカー、ヘッドホン、または USB オーディオ機器が出力を持っているときは `UAC`。タップでミュート／解除。
- （知る限り）すべての MP3 バリエーションに対応。フォールバックのライブラリが何段も控えている。Flac、ogg、wav といった定番はもちろん。さらに WAV、G.711 WAV、IMA ADPCM、AIFF/AIFC、MP2、MP4 に入った Opus と MP3……そして DSD：DSD64・DSD128・DSD256 の DSF と DFF を 44.1 kHz PCM にフィルタして、DSD256 でも実時間の 3 倍以上（DST 圧縮の DFF は名指しで拒否）。
- アルバムアート表示：ファイル内の画像でも、横にあるアルバムの cover.jpg / folder.jpg / front.jpg でも。
- バッテリー状態をステータス行の末尾に文字で：`BATT 73%`、`CHRG 73%`、`CHARGED`、`NO BATT`。
- ステータス行の Wi-Fi：緑は接続済み、黄は接続中、灰はオフ。
- 音量調整
- 再生／一時停止
- 曲の先頭へ／前の曲（ダブルタップして、さらにタップ）
- 次の曲
- 画面スリープ
- ドラッグでシーク。上の一覧のすべてのフォーマットで。
- 再生順ボタンは ONE / ALL / RPT / EAT / RND / RPT1 を切り替える——それぞれの意味と、画面上の他の短いラベルはすべて [ABBREVIATIONS.ja.md](ABBREVIATIONS.ja.md) に。
- シークバーに音量の波形。かっこいいと思った。
- USB Audio Class（UAC）対応——「PS5 に Bluetooth ヘッドホンを足す」あのドングルもここで使える。USB-A ポートのみ。
- 一時停止でアンプの電源を切る。
- SDRAM キャッシュ。曲が変わる 20 秒前あたりで挙動がおかしければ issue を。
- ReplayGain 対応。最初に曲を通しで聴くとき、Defeatist も一緒に聴く——だから次からは、小さい曲は上げ、大きい曲は下げる、常識の範囲で。[BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en) の常識で。
  - シークバーの波形も同じ聴取から作る。一度通しで聴くまで、バーは灰色のまま。
  - 最初の聴取中にスキップやシークすると取り消し——次回またやり直す。
  - このメタデータは隠しファイル `.songname.rgcache` にある。計算は止められないが、音量の補正は設定でオフにできる。
- ARK 12 は Unicode の相当部分をカバーするが、完全ではない。
- 起動時に最後に再生した曲を開き直す。自動再生はしない。
- メディアを抜くと 3 秒でフェード。
- クロスフェードは設定可能。
- ギャップレス再生のデータをちゃんと見る。
- <https://www.radio-browser.info> の API か手動リストによるインターネットラジオ。ここは「電源につなぎっぱなし」の領域。
  - MP3、AAC、Ogg のストリームと、平文または MPEG-TS セグメントに AAC か MP3 を入れた HLS（`.m3u8`）。未対応：暗号化 HLS や fMP4 の HLS、局が配る `.pls`/`.m3u` リンク。
- アラビア語の曲名・局名を連結し、右から左へ、右マージンに寄せて表示。
- スリープタイマー（最大 2 時間、15 分刻み）。
- 再生・録音・タッチがないまま 15 分〜2 時間で電源オフ——スリープタイマーとは別。ステータス行の `IDLE` はカウントダウン中は緑、何かが止めているあいだは黄。サイドボタンで再び電源オン。
- 低電圧ガード：バッテリー駆動で 30 秒間 6.3 V を下回ると、録音を終えて自ら電源を切る。パックを傷めるほど放電する前に。実際の放電ではまだ試していない。
- 明るさ調整。
- Network Time Protocol（Wi-Fi 設定済みなら）。
- バッテリーで保持される時計が電源オフ後も時刻を保つので、Wi-Fi なしでも録音に正しい名前が付く。NTP が使えるときに補正する。
- Wi-Fi ポータルのウェブ画面からインターネットラジオ局を手動入力。
- お気に入り（Starred Favorites）。
- USB イーサネットドングル：CDC-ECM（Realtek RTL8152 テスト済み。RTL8153 は同じ経路、未テスト）と [ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix) 移植。いずれも実機で確認済み。
- キューシート。
  - キャッシュまでする。
- m3u/m3u8——少なくとも MPD 経由で。
- そうそう、[Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) 対応——つまり Home Assistant からも操作できるはず。
- HTTPS のウェブ UI（自己署名証明書なので、受け入れる必要がある）。
- ハードウェアがそこにあるので、FLAC での録音。
  - 録音中はレベルメーター付き。
- 音量の下のステータス行：USB 給電、MPD、HTTPS、スリープタイマーの残り分数。緑がオン。
- うわ、M5Launcher のアプリ一覧を見てしまった。そのタイトル順、今すぐ直そう。
- UI 言語（English、简体中文、日本語、Español、Português、Français、Italiano）、設定の歯車 >> BUILD タブで選択。
- [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher) 対応
  - Launcher へ戻る
  - Wi-Fi 認証情報のインポート
- [Avoidant](https://github.com/Sudrien/avoidant-launcher-for-m5tab5) 対応：`.elf` をカードから直接実行
- https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 のためにライブラリを切り出した……失敗？かもね
- いくつかのフィルタ
  - 低音調整
  - 高音調整
  - ステレオを使ったボーカルキャンセル
  - 設定可能なエコー
  - ハイパス
  - ローパス
  - 幅の調整
  - ダスト（レコードのパチパチ音）
  - フラッターフィルタ
  - ワウフィルタ
- 再生速度（ファイルのみ）
  - ターンテーブルの数字だ、わかるだろう。
- https://podcastindex.org/ との連携
  - API キーを得るにはメールアドレスとアカウント作成が必要
- APE ファイル、少なくとも一部のバリエーション。
- DSD ファイル
- ユーザー空間の箱（Userspace Box）への移植
- ちゃんとした Wi-Fi ネットワークがないとき用の、ホットスポット式の操作
- リモコン接続を Tab5 の画面で承認
- Tab5 自身の画面で、画面キーボードを使って Wi-Fi ネットワークを追加
- Galmuri11 による韓国語。内蔵はラテン文字だけで、他の文字のフォントはカードの `/.feckless/fonts` に置き、初めて必要になったときにダウンロードを提案する
- USB ヘッドセットのインラインリモコンとキーボードのメディアキー

## 実現するかもしれないこと

- クラッシュや惨事への対処をもっと。まあ、いつでも `idf.py monitor` につないで何が出るか見られる。

## 現在公開中のコードでは実現しないこと

- USB Type-C ポートでの充電以外のこと——そういう配線になっていない。
- クラシック Bluetooth ドングル対応（UAC は安定、汎用 Bluetooth にはサポート外のスタックが必要）。
- ファイル単位のレジューム。
- USB ハブ。
  - 挿したことはわかるか？わかる。
  - 速度の違う機器を使えるか？無理。今の Espressif のライブラリでは。
- DRM 付きファイルは無理。

## 潜在的な問題

- Wi-Fi とイーサネットは今では Feckless がユーザー空間の外で管理している。両方つながっていると問題が起きるかもしれない。
- 非力な USB-C で充電 + バッテリー装着 + 画面オンだと、スピーカーの鳴きのような音がするが、そうではない。もっといい USB ケーブル、もっといいハブ、充電器への直結を。アンペアが足りていない。
- AUX ケーブルは、周りにあるあらゆるものに対して十分にシールドされているとは限らない。電磁気学の「スマホをもっと離せ」が当てはまる。

## ライセンス

- このコードは MIT。git で取り込む feckless-libs-for-m5tab5 のコンポーネント（22 個、feckless-libs の `main` に追従。コミットは `dependencies.lock` に記録）も MIT。ただし `usb_host_msc`、`usb_host_uac`、`fatfs` の IDF 部分、フォント（下記）を除く。
- minimp3 は CC0-1.0（パブリックドメイン献呈）。帰属表示の義務なし。リポジトリには含まれない：`m5tab5/cmake/vendored.cmake` が固定コミットで取得し SHA256 を検証するので、ソースは監査可能なまま。
- esp_audio_codec は ESPRESSIF MIT ライセンスの**プリコンパイル済みアーカイブ**で配布される。無償だが、許諾は Espressif のシリコンに限られる。ここでは問題ないが、このコードを他所へ流用する前に知っておく価値はある。
- pngle（kikuchan）と miniz（Rich Geldreich ほか）は MIT で、minimp3 と同じ方法で feckless_image_handler が取得する。MIT の唯一の条件は、著作権表示と許諾表示を「すべての複製または重要な部分」に付けることで、ファームウェアイメージは複製にあたる：バイナリ再配布では、本プロジェクトの `LICENSE` と一緒にそれらの表示（取得した `pngle.c` と `miniz.c` のヘッダ）を同梱する。
- stb_image（JPEG と GIF。最後の手段の JPEG デコーダ、feckless_image_handler 内）は Sean Barrett 作で、MIT と Unlicense（パブリックドメイン）の選択制。本プロジェクトは Unlicense で採用するので、追加で同梱する表示はない。ラッパーは MIT。
- J40（Kang Seonghoon）は feckless_image_handler の JPEG XL デコーダで、パブリックドメイン。同じ方法で取得する。同梱する表示はない。
- **`feckless-libs-for-m5tab5/components/usb_host_msc` と `feckless-libs-for-m5tab5/components/usb_host_uac` は Espressif のもので、MIT ではなく Apache-2.0。** esp-usb のクラスドライバを取り込みパッチを当てたコピーで、それぞれ独自のライセンスファイルを保持し、変更したファイルは Espressif の SPDX ヘッダの下に「Modified by」行を加えて残している（Apache-2.0 第 4 条 (b)）。取り込んだマニフェストは `license: "Apache-2.0"`。再配布ではそれらのライセンスファイルを同梱する。
- `feckless-libs-for-m5tab5/components/fatfs` が構成時に取り込む exFAT 対応 fatfs は、IDF のコンポーネント（Apache-2.0）で ChaN の FatFs（FatFs ライセンス、保持が必要な 1 条項の BSD 風表示）を包んだもの。
- **TJpgDec は ChaN 作で独自ライセンス**、`espressif/esp_jpeg` コンポーネントとして入ってくる。寛容なライセンス（個人・商用とも無償、ソース再配布可）だが、著作権表示は保持が必要なので、フォントの OFL と同様に再配布に同梱する。ハードウェア JPEG デコーダがメモリを確保できないカバーアートのためのフォールバックとしてのみ使う：P4 のデコーダにはスケーラがないので、3000 px のカバーは 1 ブロックで 17 MB の PSRAM を要求し、確保できない。
- **フォントは MIT ではなく、その大半はファームウェアに入っていない。** ファームウェアが持つのは Ark Pixel から切り出した小さなラテン文字表 `ark12_min` だけ。それ以外——Ark Pixel の残り、Galmuri11 のハングル、Arabixel Basic、Ark の字画から描いた IPA 補助——は、カードの `/.feckless/fonts` にある 6 つの PSF2 ファイルで、求めに応じてこのビルドが固定している feckless-libs のリリースからダウンロードされる。各ライセンスファイルは対象フォントの隣にダウンロードされるので、カード上のコピーは自分のライセンスを伴う。
- **Ark Pixel Font は SIL OFL-1.1 で、そこから作られたものもすべて同じ**：ファームウェアの `ark12_min`、feckless-libs-for-m5tab5/components/feckless_graphics_handler の `ark12` テーブル（`fonts/ark12`）、そして `ark12-half.psfu`、`ark12-full.psfu`、2 つの `supplement-*.psfu`。グリフ PNG を変換するとそれらは OFL 第 5 条の改変版（Modified Version）となり、OFL のままでなければならない。これは問題ではない——OFL は任意のライセンスのソフトウェアとの同梱を明示的に認めており、縛られるのはフォントファイルだけだ——が、`fonts/ark12/LICENSE-OFL` はファームウェアイメージを含むあらゆる再配布に同梱しなければならず、フォント単体で販売してはならない。Ark は予約フォント名（Reserved Font Name）を宣言していないので派生物の改名は不要だったが、オリジナル版ではないので、それでも `ark12` と呼んでいる。
- **Galmuri11 は SIL OFL-1.1**（Lee Minseo、<https://github.com/quiple/galmuri>）。そのハングルが `galmuri11-full.psfu` で、ライセンス `LICENSE-OFL-galmuri` は Ark と同じ条件で一緒に付く。
- **Arabixel Basic は CC BY 4.0**（ArabianDev、<https://arabiandev.itch.io/arabixel-basic-font>）で、`arabixel.psfu` と、feckless-libs-for-m5tab5/components/feckless_graphics_handler の `fonts/arabixel` にあるフォントファイルと生成テーブルも同様。シェーピングのコードは MIT。CC BY（<https://creativecommons.org/licenses/by/4.0/>）はクレジット、ライセンスへのリンク、変更点の注記を求める——コンポーネントの README とテーブルのヘッダにそれがあり、再配布では `fonts/arabixel/LICENSE.txt`（カード上では `LICENSE-CC-BY`）を同梱する。
- MurmurHash2 はパブリックドメイン。

## 貢献

翻訳や機能についてのご意見は、GitHub の issue でお寄せください：https://github.com/Sudrien/defeatist-music-player-for-m5tab5

コードで貢献したい場合は、書式の基準について CONTRIBUTING.md と CLAUDE.md をお読みください。

## 「Aurora Player — BT Mode」

- 向こうは Codex、こっちは Opus、そこは問題なし
- はい、ESP32-PICO-D4 モジュールを載せればクラシック Bluetooth が使える
- ほとんどの人はハードウェアを恒久的に改造したくない、という前提で書いている
- 次のことがそろうまでは、まだ勧められない
  - ~~ちゃんとした公開ソースコードのリポジトリがある（git でなくてもいい）~~ https://github.com/UNIZERSION/aurora-player
  - ~~ライセンス情報を公開している（使っているライブラリがそれを求めている）~~
  - https://frolicking-bonbon-c32cfa.netlify.app/ よりましな URL がある
  - 「feedback welcome」が本当にフィードバックできる場所へリンクしている
  - リリースノートが本当にリリースノートになっている

## 最後にもう一刺し

- waveflow for tab5 music player
  - 正しい端末向けに AI でロゴを生成することすらできる
  - ffmpeg を落とさせて、*その上で*変換スクリプトまで？？？？？そもそも Python があるかどうかも分からないのに？？？？shmusica 何なんだ
  - ちなみにそれは「トランスコード」と言う
  - 君の手抜きのおかげで確信した——vibe coding にも層がある
