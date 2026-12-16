# 小豆 · ESP32-S3 桌面机器人

小豆可以离线显示表情、录音回放、用中文问好和提醒休息。固件已经为 ESP32-S3 编译，尚未接实物测试。网络对话、识别提问和长期记忆留到后续版本。

**[B6 主板工程](hardware/B6/XiaoDou-B6/)** · [物料表](hardware/B6/BOM.csv) · [首件检查表](docs/B6-Bring-up.md) · [上手指南](START.md) · [离线试用](DeskBot.html) · [合并固件](firmware/deskbot-s3-v1.0.0.bin) · [固件引脚](main/board.h)

![小豆电脑试用版录音界面](preview.png)

## 用嘉立创 EDA 专业版打开主板

1. 克隆仓库，或从 GitHub 下载 ZIP 并完整解压。
2. 在嘉立创 EDA 专业版中打开 [XiaoDou-B6.eprj3](hardware/B6/XiaoDou-B6/XiaoDou-B6.eprj3)。
3. 在工程树中查看原理图 `Schematic1 / P1` 和电路板 `PCB1`。

`.eprj3` 保存工程索引。复制或提交修改时，请保留整个 [XiaoDou-B6 文件夹](hardware/B6/XiaoDou-B6/)，包括 `sch/`、`pcb/`、`panel/` 及其配置文件。其他版本使用相同的[目录格式](hardware/B6/XiaoDou-B6/eprj3-intro.md)。

B6 采用 TPS259630 电子保险丝和 4 MB 旺宏 Flash，调整了 USB 输入阻尼、射频接地和散热铜面。原理图与 PCB 已同步，尚未打样。仓库保留可编辑工程、物料表和坐标表。需要 STEP 模型、装配图或制板文件时，请从对应版本的工程重新导出。

## 历史主板

**B4 和 B4-S1 请勿投板。** 两版的 TPS22917 定时电容接错。B5 已修正。B6 更换了芯片，请按 B6 的器件和接线整套使用。

| 版本 | 设计说明 |
| --- | --- |
| [B5](hardware/B5/XiaoDou-B5/) | 修正 TPS22917 的 C24 接法，增加 UART0 发送端串联电阻和 GPIO3 上拉。 |
| [B4-S1](hardware/B4-S1/XiaoDou-B4-S1/) | 使用 29 对网络端口标注跨区信号，沿用 B4 的器件、网络和布局。 |
| [B4](hardware/B4/XiaoDou-B4/) | 改用 TPS62162 同步降压和 TPS22917 缓启动开关。 |
| [B3](hardware/B3/XiaoDou-B3/) | 裸芯片与外置 4 MB Flash，调整馈线、USB、供电和散热布局，增加 Flash 串阻 R17。 |
| [B2](hardware/B2/XiaoDou-B2/) / [B1](hardware/B1/XiaoDou-B1/) | 早期裸芯片主板，供布局对照。 |
| [A1](hardware/XiaoDou-S3/) | 开发板底板。拼板使用编辑器的默认画布。 |

## 产品设计与后续路线

**第一台样机的目标**　桌上放一个会眨眼的小伙伴。按住头顶键问问题，松手后它开口回答，随时按一下就能让它停下。按侧键开始 25 分钟专注，电脑关机也能按时提醒，前提是机器人自身仍有电。

这是设计方案，尚未在实物上验证。已知主控是 ESP32-S3，开发板型号、Flash 和 PSRAM 容量仍待确认。引脚按 [ESP32-S3-DevKitC-1 v1.1](https://docs.espressif.com/projects/esp-dev-kits/zh_CN/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) 分配。带屏、相机或音频芯片的集成板要先查该板原理图。只有模组或裸芯片时，需要匹配的底板或最小系统，不能照本表直接接 USB 电源。

## 先体验一轮对话

用工作区里的「按键小灯」做第一道测试题。按住头顶键说「电源 3 伏，红灯压降 2 伏，串 220 欧，电流多大？」松手后，小豆看向右上方。等第一段音频到达，它看回你，说「大约 4.55 毫安。电阻两端有 1 伏，除以 220 欧就行。」

第二轮问「换成 470 欧呢？」服务端只沿用这次对话里确认过的电源电压和压降，重新计算得 2.13 mA。识别到的阻值或单位不清楚时先确认。计算采用固定压降近似，实际压降会随电流改变。

### 两个按键与一张脸

| 触发 | 表情与声音 | 实际行为 |
|---|---|---|
| 空闲 | 每隔几秒随机眨眼，偶尔侧看 | 关闭语音上传，保留按键响应 |
| 按住头顶键 | 睁大眼睛，嘴部显示跟随音量的短线 | 音频就绪后开始一轮，最长 15 秒 |
| 松开 | 眼睛斜向上看，三个点轮流亮 | 发出本轮结束标志，等待服务器 |
| 收到声音 | 嘴巴跟随实际播放音量开合 | 播放期间不向识别器发送话筒数据 |
| 等待或说话时按头顶键 | 马上闭嘴，回到待机或专注 | 本地先停播并丢弃旧音频，再通知服务器取消 |
| 按侧键 | 显示 25:00，眼睛安静下来 | 本地开始计时，再按结束。到点播放本地短音 |
| 连接中断 | 显示断线符号，保留倒计时 | 撤销当前对话，自动重连，不补发旧录音 |

倒计时与语音会话分别维护。聊天时让倒计时缩到屏幕底部，到点先亮图标，若正在收音，等这轮结束再响。静音提醒可只闪屏。专注期间不主动插话。

## 原型用料

建议先给整套桌面原型预留 **160 元**。以下是分配给各部分的采购额度，未查询实时报价。已有合适开发板时可省去 50 元。预算不含外壳、制板、电脑和模型调用费。

| 部件 | 数量 | 预算分配 | 选型要点 |
|---|---:|---:|---|
| ESP32-S3 开发板 | 1 | ¥50 | 优先复用手上的板。新购可选 N16R8，16 MB Flash、8 MB PSRAM |
| ST7789 彩屏 | 1 | ¥40 | 1.54 英寸，240 × 240，四线 SPI，带 CS、背光驱动和 3.3 V 逻辑的模块 |
| INMP441 | 1 | ¥15 | I²S 数字麦克风模块，确认进声孔方向和 L/R 选择脚 |
| MAX98357A 与扬声器 | 各 1 | ¥25 | 选 A 版 I²S 功放模块，配 8 Ω、2 W 小喇叭 |
| 常开按键、面包板、连接线、供电配件 | 1 组 | ¥30 | 两只按键，功放走短电源线，预留独立供电分支 |

若已有开发板、按钮和线材，先借用这些，只买缺少的屏幕和音频件。开发板启动时记录 Flash、PSRAM 初始化结果和空闲内部 RAM。内存较小时先做小块刷屏和语音流，推迟常驻唤醒模型。

## 接线参考

下表数字都是 **GPIO 号**。信号方向从 ESP32-S3 看。先断电接线，模块间共地。此处按自写固件规划，不能直接套用其他板型的预编译固件。

| 模块 | 模块标记 | S3 侧 | 说明 |
|---|---|---|---|
| INMP441 | VDD、GND、L/R | 3V3、GND、GND | 选择左声道。模块没有下拉时在 SD 与地之间补 100 kΩ |
| INMP441 | WS、SCK、SD | GPIO4、5、6 | I²S0，前两根输出时钟，SD 输入声音 |
| MAX98357A | VIN、GND | 5 V 分支、公共地 | 选支持 5 V 电源和 3.3 V 数字信号的模块，确认 SD/MODE 默认使能 |
| MAX98357A | DIN、BCLK、LRC | GPIO7、15、16 | I²S1，三根均为输出。LRC 也可能标成 LRCLK |
| 扬声器 | 两条引线 | 功放 SPK+、SPK− | 桥接输出，两端均不能接地 |
| ST7789 | VCC、GND | 3V3、GND | 只适用于支持 3.3 V 供电的屏幕模块 |
| ST7789 | CS、DIN、CLK | GPIO10、11、12 | SPI2，DIN 也会标作 SDA 或 MOSI |
| ST7789 | DC、RST | GPIO13、14 | 数据 / 命令选择，复位 |
| ST7789 | BL | GPIO9 预留 | 只接背光驱动的逻辑控制端。若引出裸 LED 端，按规格另配限流和开关电路 |
| 对讲键、专注键 | 常开触点 | GPIO17、8 | 各按键另一端接地，启用内部上拉，软件消抖 20 ms |

**供电安排**　先用 USB 给开发板供电，功放从外部稳压 5 V 取电，两者只共地并连接信号，保持两路 5 V 分开。装机时考虑用一只具备 5 V / 2 A 输出能力的电源分两支，分别接确认支持 5 V 输入的开发板和功放。此时断开开发板 USB 供电。5 V 不接到 3V3 或 GPIO。2 A 是选型余量，需实测峰值电流、线损和板载稳压器温升。

**外壳草案**　先做约 70 mm 宽的纸板样机。屏幕朝上仰约 12°，再按坐姿调整。把麦克风放在前上方，底部进声孔用软胶圈对准壳体开孔，避开按钮撞击。扬声器放下方，单独设后腔，别让喇叭背面的气流吹到麦克风。USB 口留出插头和线缆的弯曲空间。

## 数据流与程序

```text
ESP32-S3 麦克风 → 16 kHz 单声道 PCM → 局域网 ASP.NET Core
                                       ↓ 中文转写
                             计时 / 计算器 / 普通问答
                                       ↓ 文本分句、合成语音
ESP32-S3 屏幕和功放 ← 表情事件 + 24 kHz 单声道 PCM
```

1. **录音**　使用 ESP-IDF 的标准 I²S 驱动。INMP441 每个声道占 32 位时隙，有效数据为 24 位，左右时隙都接收。16 kHz × 64 得到 1.024 MHz 位时钟。取左声道，按实际位对齐有符号转换、调增益、限幅，输出 PCM16。首次上电先让时钟和音频稳定，再显示可说话提示。
2. **传输**　设备主动连到电脑的 WebSocket 服务。每 20 ms 传 320 个 16 位样本，即 640 字节音频。每秒 32,000 字节，按住 15 秒总共 480,000 字节，边录边发即可。正式使用时验证服务端证书并为设备单独配对。服务商密钥保留在电脑端。
3. **理解**　电脑先跑中文语音识别。优先解析本地指令，如「专注 25 分钟」和带单位的电流计算。模型负责开放问答和解释。动作仅支持预先定义的类型及参数范围，例如 1 至 120 分钟。设备确认计时成功后才播报「已开始」。用户没授权记忆时只保留最近几轮内存上下文。
4. **合成**　用完整短句送给合成器。音频重采样为 24 kHz、16 位、单声道后下发，每 20 ms 为 960 字节。板端先缓冲约 120 ms，即 5,760 字节，再将样本复制到左右时隙输出。语音与画面由本地播放进度同步。
5. **表情**　用圆角矩形、曲线画眼睛和嘴巴。按 20–30 帧每秒刷新有变化的区域。每 20 ms 取即将播放的音频均方根值，快速张嘴、缓慢合嘴，静音时归零。240 × 240 的 RGB565 全帧占 115,200 字节，两块 240 × 20 的条带缓冲合计只占 19,200 字节。

### 电脑端先跑最小程序

用 [ASP.NET Core WebSocket](https://learn.microsoft.com/zh-cn/aspnet/core/fundamentals/websockets?view=aspnetcore-10.0) 加一个后台服务即可。先返回固定录音，再分别接入中文转写、回答和语音合成。可试 [sherpa-onnx 的 C# 识别示例](https://github.com/k2-fsa/sherpa/blob/master/docs/source/onnx/csharp-api/index.rst) 和 [中文 VITS 合成模型](https://k2-fsa.github.io/sherpa/onnx/tts/pretrained_models/vits.html)，例如中文 Paraformer 识别和 vits-melo-tts-zh_en 合成。合成器原生采样率可能与板端不同，要转换真实样本，不能只改音频头。

采用上述本地转写和合成时，只有需要开放问答的文字及必要上下文发给配置的在线模型。若模型也放在电脑上，可在局域网内独立运行。默认不把原始语音和转写写入日志。电脑停止服务后，按键计时、眨眼和本地提示音仍能工作。

### 建议的第一版协议

控制消息用 JSON。二进制消息由 4 字节小端无符号轮次号和 PCM16LE 音频组成，WebSocket 分片先重组再解析。轮次号按连接递增，重连后清空旧队列。下面只列控制消息。

```json
[
  {"type":"listen.start","turn":12,"rate":16000},
  {"type":"listen.end","turn":12},
  {"type":"speak.start","turn":12,"rate":24000,"expression":"happy"},
  {"type":"speak.end","turn":12}
]
```

上行音频位于两个 listen 消息之间，下行音频位于两个 speak 消息之间。收到 speak.end 后等设备播完再回到待机。按键打断时清播放器队列和待播 DMA，发送 `{"type":"cancel","turn":12}`。所有旧轮次的音频及操作都丢弃。等待首段声音超过 8 秒可结束该轮并提示重试。超时不重放命令。

## 验收顺序

| 阶段 | 具体动作 | 建议通过条件 |
|---|---|---|
| 1. 先做脸 | 接屏和两只按键，用测试固件把专注时长缩短到 10 秒 | 断网也能眨眼、按键变脸，倒计时到点有画面提示 |
| 2. 验证声音 | 先小音量播放固定提示音，再录两秒、停止录音、原声回放 | 能听清开头和结尾，无明显变速或削波。两秒录音需要 64,000 字节 |
| 3. 验证联网 | 电脑先把收到的语音转换为约定采样率并原样回传 | 连续十轮不重启，拔网后本地计时不中断 |
| 4. 接入 AI | 先跑小灯计算和追问，再试自由对话 | 记录 20 次松键到首声的延迟，目标中位数低于 2.5 秒。按键打断后目标 150 ms 内停声 |
| 5. 装壳复测 | 在 30–60 cm 桌面距离测试人声、键盘声和功放音量 | 记录错听、漏字和重启次数，比较装壳前后，再决定是否打板 |

上述数字是验收目标。首次做 PCB 时可先画开发板和各模块的插接底板。板边为天线留出净空，功放输出与麦克风隔开，保留 5 V、3V3、GND、WS、BCLK 测试点。以实物尺寸和 [乐鑫硬件布局指南](https://docs.espressif.com/projects/esp-hardware-design-guidelines/zh_CN/latest/esp32s3/pcb-layout-design.html) 核对封装和天线区。

## 第二版再做的功能

- **免按键**　先选 [WakeNet 内置唤醒词](https://github.com/espressif/esp-sr/blob/master/wakeword_list.md)，用 [MultiNet](https://docs.espressif.com/projects/esp-sr/zh_CN/latest/esp32s3/speech_command_recognition/README.html) 加「开始专注」「停止计时」等本地固定口令。产品名「小豆」与可用的唤醒模型分别选择。
- **边播边听**　按 [ESP-SR 声学前端](https://docs.espressif.com/projects/esp-sr/zh_CN/latest/esp32s3/audio_front_end/README.html) 喂入麦克风声道和已对齐的播放参考声道，做回声消除。需处理采样率、延迟和长期时钟漂移。先在装壳后测自唤醒率。
- **动作**　加一个能左右转头的舵机，给电机留独立供电分支，先做回应时转向预设角度。单麦只承担收音，若要跟着说话人转头，另做多麦定位或视觉跟踪。

## 选型核对

- [ESP-IDF I²S](https://docs.espressif.com/projects/esp-idf/zh_CN/stable/esp32s3/api-reference/peripherals/i2s.html) 和 [TDK INMP441 数据手册，第 8、10、11 页](https://product.tdk.com/system/files/dam/doc/product/sw_piezo/mic/mems-mic/data_sheet/inmp441.pdf) 可核对时钟、声道和数据位。
- [MAX98357A 数据手册](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX98357A-MAX98357B.pdf) 和 [Adafruit 功放模块引脚说明](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts) 可核对供电、SD/MODE 与桥接输出。
- [微雪 1.54 英寸 SPI 屏示例](https://www.waveshare.com/product/displays/lcd-oled/1.54inch-lcd-module.htm) 和 [ESP-IDF LCD 驱动](https://docs.espressif.com/projects/esp-idf/zh_CN/stable/esp32s3/api-reference/peripherals/lcd/index.html) 可核对分辨率、引脚和控制器。不同屏幕小板的背光、偏移和色序可能不同。
- 也可先参考 [小智 ESP32](https://github.com/78/xiaozhi-esp32/blob/main/README_zh.md) 验证语音。其 [面包板 LCD 构建配置](https://github.com/78/xiaozhi-esp32/blob/main/main/boards/bread-compact-wifi-lcd/config.json) 默认选 240 × 320。[板级引脚文件](https://github.com/78/xiaozhi-esp32/blob/main/main/boards/bread-compact-wifi-lcd/config.h) 也有 240 × 240 选项。若采用本方案的屏幕和按键，应一并调整分辨率、显示引脚、按钮事件和音频协议，重新编译。现成固件和本文自定的 PCM 协议不直接互通。
