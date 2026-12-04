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
  - microSD カードが優先。消費電力が少ない。
  - ただし USB インジケータが緑なら USB も自動マウントする。緑でなければ設定で USB 給電をオンに戻す。
- exFAT 対応
  - SDHC と SDXC はテスト済み（後者は 1 週間で死んだが、ソフトのせいではない）。SDUC は未テスト。ブルーレイ級の大きさの音声ファイルは再生できる？さあね。
- 抜き差しでヘッドセットと内蔵スピーカーを自動切替
  - 音量スライダー横のアイコンが、実際に鳴っている出力を示す——スピーカー、ヘッドホン、または USB オーディオ機器が出力を握っているときは `UAC`。タップでミュート／解除。
- （把握している限り）あらゆる MP3 フォーマット変種に対応。このプレーヤーはフォールバックライブラリの上にフォールバックライブラリを重ねている。Flac、ogg、wav といった定番も入っている。さらに WAV、G.711 WAV、IMA ADPCM、AIFF/AIFC、MP2、MP4 に入った Opus と MP3 も……
- アルバムアート表示：ファイルに埋め込まれた画像でも、隣に置かれた cover.jpg / folder.jpg / front.jpg でも。
- バッテリー状態を、ステータス行の末尾に文字で表示：`BATT 73%`、`CHRG 73%`、`CHARGED`、`NO BATT`。
- ステータス行の Wi-Fi：緑は接続済み、黄は接続中、グレーはオフ。
- 音量調整
- 再生／一時停止
- 曲の先頭へ／前の曲（ダブルタップ、さらに続けてタップ）
- 次の曲
- 画面スリープ
- ドラッグでシーク。上記のどのフォーマットでも。
- 再生順ボタンは ONE / ALL / RPT / EAT / RND / RPT1 を循環——各々の意味と、画面上の他のすべての短いラベルは [ABBREVIATIONS.ja.md](ABBREVIATIONS.ja.md) に。
- シークバー上の音量波形。かっこいいと思って。
- USB オーディオクラス（UAC）対応——「PS5 に Bluetooth ヘッドホンを足す」あのドングルもここで使える。USB-A ポートのみ。
- 一時停止でアンプの電源を切る。
- SDRAM キャッシュ。曲の切り替わりの 20 秒ほど前に挙動がおかしくなったら、issue を立ててほしい。
- ReplayGain 対応。曲を最後まで初めて聴くとき、Defeatist も一緒に聴く——以後の再生では、小さい曲は上げ、大きい曲は下げる（常識の範囲で）。根拠は [BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en)。
  - シークバーの波形は同じ聴取から得られる。曲を最後まで一度聴き終えるまでは、波形は無地のグレー。
  - この初回聴取中にスキップやシークをするとキャンセルされる——次回また試みる。
  - このメタデータは隠しファイル `.songname.rgcache` に入る。計算は止められないが、音量調整は設定でオフにできる。
- ARK 12 は Unicode の相当部分をカバーするが、完全ではない。
- 起動時に前回再生した曲を開き直す。自動再生ではない。
- メディアを抜いたとき 3 秒フェード。
- 設定可能なクロスフェード。
- ギャップレス再生データをちゃんと見ている。
- <https://www.radio-browser.info> API、または手動リスト入力によるインターネットラジオ。これは「電源につなぐ」領域。
  - MP3・AAC・Ogg ストリーム、および平文または MPEG-TS セグメントで AAC か MP3 を含む HLS（`.m3u8`）に対応。未対応：暗号化または fMP4 の HLS、および放送局が配る `.pls`/`.m3u` リンク。
- アラビア語のタイトルと局名を、右から左へ連結して右端揃えで配置。
- スリープタイマー（最長 2 時間、15 分刻み）。
- アイドル自動電源オフ：再生・録音・操作のいずれもない状態が 15 分〜2 時間続くと電源を切る——スリープタイマーとは別物。カウントダウン中はステータス行の `IDLE` が緑、何かが電源オフを押しとどめているときは黄。サイドボタンで復帰。
- 低バッテリー保護：バッテリー電圧が 6.3 V を 30 秒下回ると、進行中の録音を終えて自ら電源を切る。パックを傷めるほど放電しきる前に。実際の放電では未検証。
- 明るさ調整。
- Network Time Protocol（Wi-Fi 設定済みのとき）。
- バッテリーバックアップ時計が電源オフをまたいで時刻を保持するので、Wi-Fi がなくても録音ファイルに正しい名前が付く。可能なときは NTP が補正する。
- キャプティブポータル方式の Wi-Fi 設定（複数ルーター対応）。
- Wi-Fi ポータルのウェブ画面からインターネットラジオ局を手動入力。
- お気に入り（Starred Favorites）。
- USB イーサネットドングル：CDC-ECM（Realtek RTL8152 テスト済み。RTL8153 は同じ経路、未テスト）と [ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix) 移植。いずれも実機で確認済み。
- Cue シート。
  - キャッシュまでする。
- m3u/m3u8——少なくとも MPD 経由で。
- そうだ、[Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) 対応——つまり Home Assistant からの制御もできるはず。
- HTTPS のウェブ UI（証明書は自己署名なので、ブラウザで受け入れる必要があります）。
- 音声録音。ハードがそこにあるので、FLAC で。
  - 録音中はレベルメーター付き。
- 音量の下の 1 行のステータス：USB 給電、MPD、HTTPS、そしてスリープタイマーの残り分。緑がオン。
- ああ、M5Launcher のアプリ一覧を見てしまった。今すぐタイトルの並びを直そう。
- 画面の言語（English、简体中文、日本語、Español、Português、Français、Italiano）、設定の歯車 >> BUILD タブで選択。
- [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher) 対応
  - Launcher へ戻る
  - Wi-Fi 認証情報のインポート
- https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 用にライブラリを切り出した……失敗？かもね
- いくつかのフィルター
  - 低音の調整
  - 高音の調整
  - ステレオを使ったボーカル除去
  - 設定できるエコー
  - ハイパス
  - ローパス
  - 幅の調整
  - パチパチ（レコードのノイズ）
  - フラッターフィルター
  - ワウフィルター
- 再生速度（ファイルのみ）
  - ターンテーブルの数字です。わかるでしょう。

## 実現するかもしれないこと

- もっと手厚いクラッシュ対応。まあ、いつでも `idf.py monitor` につないで出力を見られる。
- Wi-Fi 経由のポッドキャストダウンローダー？あり得る。チャプター対応が欲しくなる。
  - やることは山ほどある。本当に山ほど。

## 現在公開中のコードでは実現しないこと

- クラシック Bluetooth ドングル対応。
- ファイル単位のレジューム。
- USB ハブ。
  - 挿したことは分かる？うん。
  - ハブに挿したものを使える？たぶん無理。
  - 端末の消費電力が大きくて Tab5 をブラウンアウトさせる場合、ハブが救ってくれる？うーん。「救う」の定義による。
  - 複数のデバイス速度の混在がライブラリ側で非対応で、任意の機器の速度も当方からは分からない。
- DRM 付きファイルは不可。
- DSD と APE は処理が重すぎる。

## 潜在的な問題

- 保存した Wi-Fi ネットワークとリモートの証明書は、ボードの NVS、名前空間 `defeatist` にある。SD カード launcher の下では、ボード上の各ファームウェアが同じパーティションを共有する：他のアプリがそれらを読めてしまい（ここでは NVS は暗号化されていない）、NVS を消去するアプリはそれらも一緒に持っていく。設定はカードから戻るが、ネットワークと証明書は戻らない。

- 給電不足の USB-C + バッテリー装着 + 画面オンでの充電は、スピーカーのうなりに聞こえるが実はそうではない音を生むことがある。より良い USB ケーブル、より良いハブ、充電器への直結を。あなたは「アンペア不足」だ。
- ファイル選択が望みよりやや遅いのは、「親指の真下の最初の曲を選ぶ」のが求める挙動ではないから。
- AUX ケーブルは、周囲のあらゆるものを遮蔽できるとは限らない。電磁気学的な「スマホをもっと離せ」がここでも当てはまる。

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
  - ちゃんとした公開ソースコードのリポジトリがある（git でなくてもいい）
  - ライセンス情報を公開している（使っているライブラリがそれを求めている）
  - https://frolicking-bonbon-c32cfa.netlify.app/ よりましな URL がある
  - 「feedback welcome」が本当にフィードバックできる場所へリンクしている
  - リリースノートが本当にリリースノートになっている

## 最後にもう一刺し

- waveflow for tab5 music player
  - 正しい端末向けに AI でロゴを生成することすらできる
  - ffmpeg を落とさせて、*その上で*変換スクリプトまで？？？？？そもそも Python があるかどうかも分からないのに？？？？shmusica 何なんだ
  - ちなみにそれは「トランスコード」と言う
  - 君の手抜きのおかげで確信した——vibe coding にも層がある
