# 小豆 · ESP32-S3 桌面机器人

小豆会眨眼、用中文问好、录音回放并提醒休息。v1.0 在本地运行，按住头顶键即可录音，松手后播放。侧键控制专注计时。

**硬件 B6 · 固件 v1.0.0**　[硬件标签 `hw-b6`](hardware/README.md#硬件版本) 对应本版设计。原理图与 PCB 已同步，固件已编译。尚未打样或上电验证。

[上手指南](docs/getting-started.md) · [嘉立创 EDA 工程](hardware/XiaoDou-B6/) · [首件检查表](docs/B6-Bring-up.md) · [固件构建](firmware/README.md)

![小豆离线模拟器](docs/images/preview.png)

## 从这里开始

| 要做的事 | 操作 |
| --- | --- |
| 先体验小豆 | 下载并解压仓库，用浏览器打开 [simulator/DeskBot.html](simulator/DeskBot.html)，点「开机试听」。 |
| 修改硬件 | 用嘉立创 EDA 专业版打开 [XiaoDou-B6.eprj3](hardware/XiaoDou-B6/XiaoDou-B6.eprj3)。保留旁边的 `sch/`、`pcb/` 和 `panel/`。 |
| 准备打样 | 查看 [B6 制板与装配资料](hardware/README.md)，核对 [BOM](hardware/assembly/BOM.csv)、[贴片坐标](hardware/assembly/Placement.csv) 和[盘中孔坐标](hardware/fabrication/Thermal-vias.csv)。 |
| 修改固件 | 在 ESP-IDF 中打开 [firmware/](firmware/)，引脚与屏幕参数在 [board.h](firmware/main/board.h)。 |
| 获取预编译固件 | [v1.0.0 合并镜像](releases/firmware/deskbot-s3-v1.0.0.bin) · [SHA-256](releases/firmware/deskbot-s3-v1.0.0.sha256) · [烧录说明](docs/getting-started.md#烧录) |

## 检查下载的工程

在仓库根目录使用 Python 3.10 或更高版本执行以下命令。两项检查都可离线运行，无需接入主板。

```powershell
python tools/check_hardware.py
python tools/deskbot.py check
```

第一条检查嘉立创工程索引、器件位号及制造表格。第二条检查随附固件的引导程序、分区表、应用镜像和 SHA-256。

## 仓库目录

| 目录 | 内容 |
| --- | --- |
| [hardware/](hardware/) | 可编辑的主板工程、装配数据和制板工艺表 |
| [firmware/](firmware/) | ESP-IDF 项目、提示音和主机测试 |
| [simulator/](simulator/) | 离线成品页面和生成页面的源码 |
| [docs/](docs/) | 使用指南、首件检查和[产品路线](docs/roadmap.md) |
| [tools/](tools/) | 硬件核对、固件构建与烧录、提示音和模拟器生成脚本 |
| [releases/firmware/](releases/firmware/) | 预编译镜像及其校验文件 |

本地编译写入 `firmware/build/`，主机测试和模拟器中间文件写入 `out/`。这两个目录以及本地制造包不提交到 Git。
