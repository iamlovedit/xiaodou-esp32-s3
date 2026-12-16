# 小豆 1.0 · 上手指南

这是 ESP32-S3 的离线固件。开机会说「你好，我是小豆」，按住头顶按键录音，松开后原声回放。屏幕跟随声音变化，侧键独立计时。**本版不做语音识别或大模型问答。**

## 手边没有硬件时

双击 [DeskBot.html](DeskBot.html)，用 Chrome 或 Edge 打开。点「开机试听」，等问候结束后，按住橙色键约两秒再松开。默认输入是内置样音，点「启用麦克风」并允许访问后才能录自己的声音。再次点「关闭麦克风」、切到其他标签页或关机即停止使用麦克风。

试用页将固件的 C 语言逻辑编译成 WebAssembly。按键消抖、语音片段、压缩回放、计时和表情都与板端共用代码。声卡、屏幕和麦克风由浏览器提供。整个页面可以离线打开，页面关闭后计时会停止。

## 准备模块

**B4 与 B4-S1 暂停使用。** 两版的缓启动电容 C24 接错，已在 [B5 工程](hardware/B5/XiaoDou-B5/) 中修正。

**[B6 裸芯片主板](hardware/B6/XiaoDou-B6/)** 已加入电子保险丝和入口阻尼，使用 4 MB 旺宏 Flash。首板按[上电检查表](docs/B6-Bring-up.md)操作，先测 C25 的 VBUS、C16 的 SYS5、C18 的 3V3 和 C6 的 VFLASH。C23 位于串联阻尼电阻之后。B6 的 U6、C24 与 B5 不可混用，烧录前核对 C2 28 16 和当前 2 MB 镜像配置。使用主板时跳过下方的开发板模块接线步骤。

使用 **[B5 同步降压主板](hardware/B5/XiaoDou-B5/)** 或 [B3 线性稳压主板](hardware/B3/XiaoDou-B3/) 时，板上已有麦克风、功放和 USB-C 供电。请按丝印选择对应说明接线和上电，跳过下方的开发板模块接线步骤。B5 上电时依次检查 C23、C16 和 C18，确认 3.3 V 输出稳定。确认芯片型号、Flash 容量及 R17 已焊接后再进入烧录步骤。早期板参照 [B2 工程](hardware/B2/XiaoDou-B2/) 或 [B1 工程](hardware/B1/XiaoDou-B1/)。

按 [ESP32-S3-DevKitC-1 v1.1 引脚表](https://docs.espressif.com/projects/esp-dev-kits/zh_CN/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) 设计。固件使用 DIO、40 MHz、2 MB Flash 配置，不依赖外部 PSRAM。带八线 Flash 的板型、已占用下列 GPIO 的一体板、裸芯片以及未确认型号的模组，请先核对硬件。开发板的具体版本和容量尚未实物确认。

- 1 块 ESP32-S3 开发板和一根可传数据的 USB 线
- 1 块 ST7789 240 × 240 SPI 彩屏，带 CS 和支持 3.3 V 的逻辑背光控制端
- 1 块 INMP441 数字麦克风，1 块 MAX98357A I²S 功放，1 只 8 Ω / 2 W 扬声器
- 2 只常开按钮，连接线、面包板，功放用稳定的 5 V 电源

## 断电后按表接线

所有数字均为 **GPIO 号**。每一行的信号按从左到右的顺序一一对应。

| 模块 | 模块引脚 | 开发板或电源 |
|---|---|---|
| ST7789 | VCC · GND | 3V3 · GND |
| ST7789 | CS · DIN/MOSI · CLK | GPIO10 · GPIO11 · GPIO12 |
| ST7789 | DC · RST · BL | GPIO13 · GPIO14 · GPIO9 |
| INMP441 | VDD · GND · L/R | 3V3 · GND · GND，选择左声道 |
| INMP441 | WS · SCK · SD | GPIO4 · GPIO5 · GPIO6 |
| MAX98357A | VIN · GND | 独立稳压 5 V · 公共 GND |
| MAX98357A | DIN · BCLK · LRC | GPIO7 · GPIO15 · GPIO16 |
| 扬声器 | 两条线 | 功放的 SPK+ 和 SPK−，两端都不能接地 |
| 头顶对讲键 | 两个常开触点 | GPIO17 · GND |
| 侧面专注键 | 两个常开触点 | GPIO8 · GND |

先用 USB 给开发板供电，功放用外部 5 V。两者共地，保持两路 5 V 分开。5 V 不得接 3V3 或 GPIO。只在 BL 为逻辑输入时连接 GPIO9。背光直接引出 LED 电极的模块须另配驱动和限流。确认功放的 SD/MODE 默认使能。麦克风的 SD 是音频输出，勿接到功放的 SD/MODE。

## 烧录

先在设备管理器核对开发板串口。拔插开发板时，应该能看到对应的 COM 口消失并重新出现。关闭正占用该端口的串口监视器。**写入会覆盖原程序、分区表和镜像覆盖区内的数据。** 已启用安全启动、闪存加密或特殊分区的板子需要走原项目的更新流程。

在这个目录打开 PowerShell。以下示例中的 COM5 需要替换成开发板实际的端口。脚本不会自动挑选串口。

```powershell
python tools/deskbot.py check
python tools/deskbot.py flash COM5
```

第二条命令先用 esptool 将整片 Flash 读取到用户主目录的 `DeskBot-backups` 文件夹，然后才会写入。读取失败会停止，备份可能包含原设备的配置，请妥善保管。若连接停在 Connecting，可在按住 BOOT 时按一下 RESET，建立连接后松开 BOOT。写完按 RESET 启动。

本机已准备独立构建工具。若把项目复制到别的电脑，校验只需 Python 3.10+，烧录可使用 ESP-IDF 5.5 终端中的 esptool 4.x。也可以用烧录工具选择 ESP32-S3，把 [合并文件](firmware/deskbot-s3-v1.0.0.bin) 写到 **0x0000**，手动写入前需自行做好备份。这个文件包含引导程序、分区表和应用。

## 板上怎么用

| 操作 | 小豆的反应 |
|---|---|
| 上电或待机时轻点对讲键 | 播放中文问候，可单独检查扬声器 |
| 待机时按住对讲键至少 0.2 秒 | 眼睛放大，音量条跳动。松手后稍停，再播放录到的声音 |
| 一直按住 | 15 秒时自动结束录音并回放，松开再按才会开始下一次操作 |
| 回放、提示或等待期间按一次对讲键 | 打断当前声音 |
| 短按侧键 | 开始 25 分钟专注。再按取消 |
| 空闲时长按侧键，屏幕显示 00:10 后松开 | 启动 10 秒快速测试。到点会笑并说「时间到了，休息一下吧」 |
| 录音时计时结束 | 先显示提醒标记，当前语音结束后再播报 |

麦克风时钟保持运行，空闲时丢弃输入。按住时录制 16 kHz 单声道声音，采用 4 位 IMA ADPCM，15 秒占 120,000 字节。录音只进入 RAM，回放完或打断时清空。无 Wi-Fi、无云端请求、无录音落盘。

## 首次验收

1. 先接屏幕和两颗按键。确认出现薄荷绿眼睛，试一次 10 秒倒计时。只有屏幕时仍可看到表情。
2. 断电，接功放与喇叭。复位后检查问候语和跟随声音开合的嘴。
3. 断电，再接麦克风。在距离约 30 cm 处说「一二三」，松开后检查字头和字尾。回放时按一次对讲键，应很快停声。
4. 反复测试十轮，尝试在录音中触发到点提醒。可通过 USB 转串口以 115200 波特率看 `deskbot` 日志。

| 现象 | 排查位置 |
|---|---|
| 屏幕发光但没有图 | 检查 DIN 与 CLK、DC 与 CS、RST，核对屏幕的 ST7789 型号及 240 × 240 可视区 |
| 偏色、倒置或图像错位 | 在 [board.h](main/board.h) 调整 LCD_BGR、LCD_INVERT、LCD_MIRROR_X/Y 和 LCD_Y_OFFSET，部分屏需 80 行偏移 |
| 问候能听见，一直提示没听清 | 核对 L/R 接地、SD 到 GPIO6、MIC_SLOT 为 0，确认没有挡住模块背面的进声孔 |
| 回放声音很小或失真 | 先判断问候音是否也小。只影响录音时微调 MIC_GAIN，所有声音都受影响时调整 VOICE_PERCENT |
| 一出声就重启 | 检查 5 V 供电、公共地与扬声器接法，缩短功放电源线，先降低音量 |

## 重新构建

引脚、屏幕方向和音量都在 [main/board.h](main/board.h)。本机直接运行以下命令。也支持在已激活的 ESP-IDF v5.5.3 终端下构建。

```powershell
python tools/deskbot.py build
```

构建完成后会合并镜像并刷新 SHA-256 文件。单独编译应用可用 `idf.py build`。随附的三个提示音由本机 Windows 慧慧中文语音合成。固件编译直接使用归档的 PCM，只有修改提示语时才需要执行 [voice.ps1](tools/voice.ps1)。

用 Zig 0.14.1 可重建电脑试用版及运行本地测试。

```powershell
zig cc -std=c11 -O2 -Wall -Wextra -Werror -I main/core tests/test_robot.c main/core/robot.c main/core/face.c -o test-robot.exe
.\test-robot.exe
python tools/build_lab.py
```

本机若未将 Zig 加入 PATH，可以将 `zig` 替换成 `& "$env:USERPROFILE\.cache\deskbot-idf55\zig\ziglang\zig.exe"`，并把该可执行文件路径作为 build_lab.py 的首个参数。

已完成固件交叉编译、镜像检查、本机核心逻辑测试和浏览器模拟输入测试。尚未连接实物，真实屏幕色序、麦克风增益、音量、供电与烧录过程仍待验证。
