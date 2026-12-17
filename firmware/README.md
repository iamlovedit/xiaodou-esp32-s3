# 小豆 ESP32-S3 固件

本目录是 ESP-IDF 工程根目录，包含 `CMakeLists.txt`、`sdkconfig.defaults` 和 `main/`。在 ESP-IDF 插件中打开本目录。下文命令统一从 **Git 仓库根目录** 执行。

| 位置 | 内容 |
| --- | --- |
| [main/board.h](main/board.h) | 引脚、屏幕方向、增益和音量 |
| [main/main.c](main/main.c)、[display.c](main/display.c)、[sound.c](main/sound.c) | 任务入口、显示与音频驱动 |
| [main/core/](main/core/) | 固件与浏览器共用的状态机和表情渲染 |
| [main/voice/](main/voice/) | 编译时嵌入的 PCM 提示音 |
| [tests/test_robot.c](tests/test_robot.c) | 不依赖开发板的 C 测试 |

## 构建和选择镜像

在已激活的 ESP-IDF v5.5.3 终端运行。项目脚本也能识别本机已有的独立 SDK 缓存。

```powershell
python tools/deskbot.py build
python tools/deskbot.py check --built
```

构建生成 `firmware/build/merged.bin` 和 `merged.sha256`，保留仓库内的 v1.0.0 原始镜像。仅使用 ESP-IDF 编译应用时可执行 `idf.py -C firmware build`。生成供下表使用的本地合并镜像需执行上面的 Python 构建命令。

| 要使用的镜像 | 仅校验 | 备份后烧录 |
| --- | --- | --- |
| [随附 v1.0.0](../releases/firmware/deskbot-s3-v1.0.0.bin) | `python tools/deskbot.py check` | `python tools/deskbot.py flash COM5` |
| 刚构建的合并镜像 | `python tools/deskbot.py check --built` | `python tools/deskbot.py flash COM5 --built` |

**省略 `--built` 始终选择随附镜像。** 两条烧录命令只选一条，将 COM5 换成实际串口。写入会覆盖设备上的原程序。先阅读[上手指南](../docs/getting-started.md#烧录)和 [B6 首件检查表](../docs/B6-Bring-up.md)。

## 主机测试

使用 Zig 0.14.1 在 PowerShell 中执行。脚本未访问串口。

```powershell
$zig = if (Get-Command zig -ErrorAction SilentlyContinue) { "zig" } else {
    "$env:USERPROFILE\.cache\deskbot-idf55\zig\ziglang\zig.exe"
}
New-Item -ItemType Directory -Force -Path out | Out-Null
& $zig cc -std=c11 -O2 -Wall -Wextra -Werror -I firmware/main/core firmware/tests/test_robot.c firmware/main/core/robot.c firmware/main/core/face.c -o out/test-robot.exe
if ($LASTEXITCODE -eq 0) { & .\out\test-robot.exe }
```

## 提示音和模拟器

固件直接使用仓库中的 PCM 文件。只有修改提示语时才需要在安装中文 SAPI 语音的 Windows 上执行 [tools/voice.ps1](../tools/voice.ps1)。原提示音由 Windows 慧慧合成。

更新核心代码或提示音后运行 `python tools/build_lab.py`。也可把 Zig 可执行文件路径作为首个参数。脚本将 [模拟器源码](../simulator/src/) 与固件核心编译、打包为 [DeskBot.html](../simulator/DeskBot.html)。中间文件存放在 `out/simulator/`。
