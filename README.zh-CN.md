# Defeatist 音乐播放器 *for M5Tab5*

[English](README.md) · **简体中文** · [日本語](README.ja.md) · [Español](README.es.md) · [Português](README.pt.md) · [Français](README.fr.md) · [Italiano](README.it.md)

大多数 M5Tab5 媒体播放器要求你先*转换*文件。这一个不用。

本项目的目标，是在不改动硬件的前提下榨干这台设备的潜力。不焊接，不加任何无法事后拆除的配件。凡是 ESP32-P4 v1.3 在不依赖秘技的情况下能合理处理的格式，都支持。

> 本译文为机器翻译，以英文版 [README.md](README.md) 为准。屏幕上的短标签请对照 [ABBREVIATIONS.zh-CN.md](ABBREVIATIONS.zh-CN.md)。

![](screenshots/IMG_20261001_151110_126.jpg)

## M5Stack Tab5 并不是一台理想的音乐播放器。

- 你以为它有蓝牙。
  - 它只有低功耗蓝牙（BLE），也就是说使用经典蓝牙的老设备永远看不到它。
  - LE Audio / Auracast 需要不同的接线与配置文件。重刷 C6 或许能用，但那需要[专用设备](https://docs.m5stack.com/en/guide/restore_factory/m5tab5_c6_wifi)。
- 它有一个耳机口。
  - 接耳麦很好。接 AUX 线也行。理论上还能录音。
  - 但没有任何东西在监听线控按键。据说可以接出来，不过这又要（不算太特殊的）专用设备。
- 显示和触摸由同一颗芯片控制。你可以关掉背光省电，但没法把显示完全关掉。
- 还有显示驱动那一团乱。
  - 首发（2025.5.9）：独立的 ILI9881C 显示驱动 + GT911 触摸控制器
  - 2025.10.14：换成 ST7123 显示触摸一体（TDDI）驱动
  - 2026.4.28：驱动 IC 从 ST7123 改成 ST7121（我手上这台就是这款）

## 三种场景

1. 没有存储，但有 Wi-Fi（或以太网转接头）：可以收听网络电台。
2. 有存储，但没有音乐：可以录制 FLAC 文件以备回放。
3. 既有存储又有音乐：这就是你的音乐播放器——带不带耳机都行，支持 USB 音频类（UAC）转接头。

## 以下是我在 ESP-IDF ~~5.5.5~~ 6.1 上跑通的功能

- microSD 卡与 U 盘热插拔
  - 优先用 microSD，更省电。
  - 只要 USB 指示灯是绿色，有 U 盘时仍会自动挂载。如果不是绿色，到设置里把 USB 供电重新打开。
- exFAT 支持
  - 测过 SDHC 和 SDXC 卡（虽然后者一周后就挂了，不是软件的错）。SDUC 没测。蓝光大小的音频文件能播吗？鬼知道。
- 拔出时自动从耳机切换到内置扬声器，反之亦然
  - 音量滑块旁的图标显示实际在出声的设备——扬声器、耳机，或在 USB 音频设备接管输出时显示 `UAC`。点一下静音／取消静音。
- 支持（据我所知）所有 MP3 变体。这东西有一层又一层的后备库。Flac、ogg、wav 这些标准格式都有。还有 WAV、G.711 WAV、IMA ADPCM、AIFF/AIFC、MP2，以及 MP4 里的 Opus 和 MP3……还有 DSD：DSD64、DSD128、DSD256 的 DSF 和 DFF，滤波成 44.1 kHz PCM，即使 DSD256 也有 3 倍实时以上（DST 压缩的 DFF 会被点名拒绝）。
- 封面显示：无论图片嵌在文件里，还是专辑旁边的 cover.jpg / folder.jpg / front.jpg。
- 电池状态，以文字显示在状态行末尾：`BATT 73%`、`CHRG 73%`、`CHARGED`、`NO BATT`。
- 状态行上的 Wi-Fi：绿色已连接，黄色连接中，灰色关闭。
- 音量控制
- 播放／暂停
- 回到曲首／上一曲（双击，并继续点）
- 下一曲
- 屏幕休眠
- 拖动定位。上面列表里的所有格式都行。
- 播放顺序按钮循环 ONE / ALL / RPT / EAT / RND / RPT1——每个的含义，以及屏幕上其他所有短标签，见 [ABBREVIATIONS.zh-CN.md](ABBREVIATIONS.zh-CN.md)。
- 进度条上的音量波形。我觉得挺酷。
- USB Audio Class（UAC）支持——那种"给我的 PS5 加蓝牙耳机"的转接头在这里也能用。仅限 USB-A 口。
- 暂停时切断功放供电。
- SDRAM 缓存。如果在切歌前 20 秒左右发现异常，请提 issue。
- ReplayGain 支持。你第一次完整听完一首歌时，Defeatist 会陪你一起听——之后再播放时，会在合理范围内把较轻的歌调大、较响的歌调小。[BS.1770](https://www.itu.int/rec/R-REC-BS.1770/en) 意义上的合理。
  - 进度条的波形也来自同一次聆听。一首歌完整听过一次之前，它的进度条是纯灰色。
  - 在第一次聆听时跳过或定位会取消它——下次再试。
  - 这些元数据存在隐藏的 `.songname.rgcache` 里。计算无法关闭，但可以在设置里关闭音量调整。
- ARK 12 字体覆盖了相当一部分 Unicode，但并不完美。
- 启动时重新打开上次播放的歌曲。不自动播放。
- 拔出媒体时 3 秒淡出。
- 可配置的交叉淡入淡出。
- 认真对待无缝播放（gapless）数据。
- 通过 <https://www.radio-browser.info> API 或手动列表收听网络电台。这属于"得插着电"的范畴。
  - MP3、AAC 与 Ogg 流，以及 HLS（`.m3u8`），其中为 AAC 或 MP3，分片为裸流或 MPEG-TS。暂不支持：加密或 fMP4 的 HLS，以及电台提供的 `.pls`/`.m3u` 链接。
- 阿拉伯文的曲名和电台名，连写并从右到左排版，靠右边距对齐。
- 睡眠定时（最长 2 小时，以 15 分钟为步长）。
- 15 分钟至 2 小时内无播放、录音或触摸时关机——与睡眠定时分开。状态行的 `IDLE` 倒计时时为绿色，被某事挡住时为黄色；侧键可重新开机。
- 低电量保护：使用电池时低于 6.3 V 持续 30 秒，会结束录音并自行关机，以免电池放电到受损的程度。尚未经过真实放电测试。
- 亮度控制。
- 网络时间协议 NTP（如果已设置 Wi-Fi）。
- 带电池的时钟在关机后仍保持时间，所以没有 Wi-Fi 时录音的文件名也正确；能用 NTP 时会校正。
- 在 Wi-Fi 门户网页中手动输入网络电台。
- 收藏（Starred Favorites）。
- USB 以太网转接头：CDC-ECM（已测 Realtek RTL8152；RTL8153 走同一路径，未测）与 [ASIX AX88772](https://github.com/Sudrien/esp_usbh_asix) 移植，两者都已在板上确认可用。
- Cue 表。
  - 甚至还会缓存。
- m3u/m3u8——至少可以通过 MPD。
- 哦对，[Music Player Daemon](https://mpd.readthedocs.io/en/stable/user.html) 支持——没错，这应该也意味着能用 Home Assistant 控制。
- HTTPS 网页界面（自签名证书，你得手动接受）。
- 既然硬件就在那里，支持录音，格式为 FLAC。
  - 录音时有电平表。
- 音量下方的状态行：USB 供电、MPD、HTTPS，以及睡眠定时的剩余分钟数。绿色表示开启。
- 天哪，我看了 M5Launcher 的应用列表，赶紧把标题顺序改了。
- 界面语言（English、简体中文、日本語、Español、Português、Français、Italiano），在设置齿轮 >> BUILD 标签页中选择。
- [bmorcelli/Launcher](https://github.com/bmorcelli/Launcher) 支持
  - 退回 Launcher
  - Wi-Fi 凭据导入
- [Avoidant](https://github.com/Sudrien/avoidant-launcher-for-m5tab5) 支持：直接从卡上运行 `.elf`
- 为 https://github.com/Sudrien/lothesome-audio-analyzer-for-m5tab5 拆分出了库……是个错误？也许吧
- 几个滤镜
  - 低音调节
  - 高音调节
  - 基于立体声的人声消除
  - 可配置的回声
  - 高通
  - 低通
  - 声场宽度调节
  - 灰尘（黑胶噼啪声）
  - 颤动（flutter）滤镜
  - 抖晃（wow）滤镜
- 播放速度（仅限文件）
  - 这些是唱机的数字，你会明白的。
- https://podcastindex.org/ 集成
  - 需要一个邮箱并注册账号来获取 API 密钥
- APE 文件，至少部分变体。
- DSD 文件
- 用户空间盒子（Userspace Box）移植
- 没有像样的 Wi-Fi 网络时可用的热点式控制
- 在 Tab5 屏幕上批准遥控连接
- 在 Tab5 自己的屏幕上用屏幕键盘添加 Wi-Fi 网络
- 韩文，使用 Galmuri11。内置的只有拉丁字母；其他文字的字体放在卡上的 `/.feckless/fonts`，第一次需要时会提示下载
- USB 耳机的线控和键盘的媒体键

## 可能会有

- 更多崩溃与灾难处理；嘿，你随时可以接上 `idf.py monitor` 看看会出什么。

## 现有已发布代码做不到的

- USB Type-C 口除了充电之外的任何用途——它没有接那些线。
- 经典蓝牙适配器支持（UAC 很稳定；通用蓝牙需要一个不受支持的协议栈）。
- 单文件断点续播。
- USB 集线器。
  - 它能知道你插了一个吗？能。
  - 它能用不同速度的设备吗？不能。现有的乐鑫库做不到。
- 带 DRM 的文件不行。

## 潜在问题

- Feckless 现在在用户空间之外管理 Wi-Fi 和以太网。两者同时连接可能会出问题。
- 用供电不足的 USB-C 充电 + 装着电池 + 屏幕亮着，可能出现像扬声器啸叫的声音，但其实不是。换根更好的 USB 线、更好的集线器，或直连充电器。你的电流不够。
- AUX 线不一定有足够的屏蔽来抵御周围的一切。电磁学里"把手机拿远点"同样适用。

## 许可

- 本项目代码为 MIT；通过 git 引入的 feckless-libs-for-m5tab5 组件（共 22 个，跟随 feckless-libs 的 `main` 分支，`dependencies.lock` 记录具体提交）同样为 MIT，但 `usb_host_msc`、`usb_host_uac`、`fatfs` 中 IDF 的部分以及字体除外（见下）。
- minimp3 为 CC0-1.0（公有领域贡献），无署名义务。未提交进仓库：`m5tab5/cmake/vendored.cmake` 在固定提交处拉取并校验 SHA256，所以源码依旧可审计。
- esp_audio_codec 以 ESPRESSIF MIT 许可的**预编译归档**形式提供。免费，但授权仅限于乐鑫芯片。在这里没问题；把这份代码拷到别处之前值得知道。
- pngle（kikuchan）与 miniz（Rich Geldreich 等）为 MIT，与 minimp3 一样拉取，由 feckless_image_handler 负责。MIT 的唯一条件是版权与许可声明要随"所有副本或重要部分"一起提供，而固件镜像就是一份副本：二进制再分发时，要把它们的声明（拉取下来的 `pngle.c` 和 `miniz.c` 的文件头）与本项目的 `LICENSE` 一起附上。
- stb_image（JPEG 与 GIF；最后兜底的 JPEG 解码器，在 feckless_image_handler 中）出自 Sean Barrett，可任选 MIT 或 Unlicense（公有领域）。本项目按 Unlicense 采用，因此不需要额外附带声明。外层封装为 MIT。
- J40（Kang Seonghoon）是 feckless_image_handler 中的 JPEG XL 解码器，属公有领域，拉取方式相同。无需附带声明。
- **`feckless-libs-for-m5tab5/components/usb_host_msc` 与 `feckless-libs-for-m5tab5/components/usb_host_uac` 属于乐鑫，为 Apache-2.0，不是 MIT。** 它们是 esp-usb 类驱动的内置并打过补丁的副本；各自保留许可文件，改动过的文件保留乐鑫的 SPDX 文件头，并在其下加一行 "Modified by"（Apache-2.0 第 4(b) 条）；内置的清单写明 `license: "Apache-2.0"`。再分发时要附上这些许可文件。
- `feckless-libs-for-m5tab5/components/fatfs` 在配置时引入的支持 exFAT 的 fatfs，是 IDF 的组件（Apache-2.0）包着 ChaN 的 FatFs（FatFs 许可，一条必须保留的单条款 BSD 式声明）。
- **TJpgDec 出自 ChaN，使用其自有许可**，以 `espressif/esp_jpeg` 组件的形式引入。宽松许可——个人与商业使用均免费，允许再分发源码——但必须保留版权声明，所以它和字体的 OFL 一样随再分发一起附带。仅作为后备，用于硬件 JPEG 解码器分配不到内存的封面：P4 的解码器没有缩放器，3000 px 的封面需要一整块 17 MB 的 PSRAM，拿不到。
- **字体不是 MIT，而且大多数不在固件里。** 固件只带 `ark12_min`，一张从 Ark Pixel 截取的小型拉丁字表。其余的——Ark Pixel 的其他部分、Galmuri11 的韩文、Arabixel Basic，以及用 Ark 笔画绘制的 IPA 补充——是卡上 `/.feckless/fonts` 中的六个 PSF2 文件，按需从本次构建固定的 feckless-libs 版本下载。每个许可文件都下载到它所覆盖的字体旁边，所以卡上的副本自带许可。
- **Ark Pixel Font 为 SIL OFL-1.1，由它制作的一切也是如此**：固件中的 `ark12_min`、feckless-libs-for-m5tab5/components/feckless_graphics_handler 里的 `ark12` 字表（`fonts/ark12`），以及 `ark12-half.psfu`、`ark12-full.psfu` 和两个 `supplement-*.psfu` 文件。把字形 PNG 转换后，这些文件构成 OFL 第 5 条所说的修改版（Modified Version），必须继续采用 OFL。这不成问题——OFL 明确允许与任何许可的软件捆绑，受约束的只有字体文件——但任何再分发（包括固件镜像）都必须附带 `fonts/ark12/LICENSE-OFL`，且字体不得单独出售。Ark 未声明保留字体名称（Reserved Font Name），所以派生版本无需改名；但它仍叫 `ark12`，因为它不是原始版本。
- **Galmuri11 为 SIL OFL-1.1**（Lee Minseo，<https://github.com/quiple/galmuri>）。它的韩文是 `galmuri11-full.psfu`，其许可 `LICENSE-OFL-galmuri` 按与 Ark 相同的条件随附。
- **Arabixel Basic 为 CC BY 4.0**（ArabianDev，<https://arabiandev.itch.io/arabixel-basic-font>），`arabixel.psfu` 以及 feckless-libs-for-m5tab5/components/feckless_graphics_handler 中 `fonts/arabixel` 的字体文件和生成的字表也是如此；其字形整形代码为 MIT。CC BY（<https://creativecommons.org/licenses/by/4.0/>）要求署名、附许可链接并注明改动——组件的 README 和字表的文件头都写了，再分发时附带 `fonts/arabixel/LICENSE.txt`（卡上为 `LICENSE-CC-BY`）。
- MurmurHash2 属公有领域。

## 参与贡献

如果想对翻译或功能提出意见，请在 GitHub 上创建 issue：https://github.com/Sudrien/defeatist-music-player-for-m5tab5

如果想贡献代码，请阅读 CONTRIBUTING.md 和 CLAUDE.md 了解格式规范。

## “Aurora Player — BT Mode”

- 他们用 Codex，我用 Opus，这点没问题
- 是的，装一块 ESP32-PICO-D4 模块就能用上经典蓝牙
- 我写的时候假设大多数人不想永久改动自己的硬件
- 在以下几点做到之前，我仍然无法推荐他们
  - ~~有一个真正公开的源代码仓库——不一定是 git~~ https://github.com/UNIZERSION/aurora-player
  - ~~公布许可信息（因为他们用的库要求这样做）~~
  - 有一个比 https://frolicking-bonbon-c32cfa.netlify.app/ 更好的网址
  - “feedback welcome” 真的链接到某个可以反馈的地方
  - 有真正称得上发布说明的发布说明

## 最后补一刀

- waveflow for tab5 music player
  - 你甚至可以为对的设备 AI 生成一个 logo
  - 你居然让人先下载 ffmpeg、*然后*再下一个转换脚本？？？？？他们连有没有 Python 都不一定？？？？shmusica 搞什么鬼
  - 顺便说一句，那叫“转码（transcoding）”
  - 你这份偷懒让我确信：原来 vibe coding 也是分层次的
