# 小豆 B6 主板

40 × 40 mm 四层板，采用 ESP32-S3、4 MB 旺宏 Flash 和 TPS259630 电子保险丝。当前为首板候选，尚未上电。装配和测量步骤见[首件检查表](../docs/B6-Bring-up.md)。

## 设计与交付

| 用途 | 文件 | 如何维护 |
| --- | --- | --- |
| 设计 | [XiaoDou.eprj3](XiaoDou/XiaoDou.eprj3) | 在嘉立创 EDA 专业版打开。原理图为 `Schematic1 / P1`，电路板为 `PCB1`。 |
| 采购 | [assembly/BOM.csv](assembly/BOM.csv) | 按位号分组，核对数量、型号、封装和立创编号。 |
| 贴片 | [assembly/Placement.csv](assembly/Placement.csv) | EDA 导出的 UTF-16 制表符分隔文件。检查元件面、坐标原点和旋转角度。 |
| 制板 | [fabrication/Thermal-vias.csv](fabrication/Thermal-vias.csv) | 盘中孔位置及工艺要求。实际送板前与钻孔文件核对。 |
| 固件接口 | [board.h](../firmware/main/board.h) | 修改信号分配时同步检查固件中的 GPIO 定义。 |

整个 [XiaoDou 目录](XiaoDou/) 共同构成可编辑工程。单独复制索引会遗漏原理图、PCB 和拼板。详见[嘉立创文件夹工程格式](XiaoDou/eprj3-intro.md)。

## 硬件版本

嘉立创工程名固定为 `XiaoDou`，工程目录、入口文件名和索引中的 `name` 字段保持一致。硬件版次用带注释的 Git 标签标记，固件版本号单独管理。

B6 对应 `hw-b6`。该标签保留改名前的工程目录和文件名。在当前分支上请直接打开 [XiaoDou.eprj3](XiaoDou/XiaoDou.eprj3)。

从仓库根目录运行以下命令，可查看已有硬件版本，并比较当前提交与 B6 的差异。

```powershell
git fetch --tags origin
git tag --list "hw-*"
git diff --stat hw-b6 HEAD -- hardware/
```

确认新版硬件后，在对应提交上创建新的 `hw-<版次>` 标签，版次使用小写。保留已有标签，日常修改直接提交到当前目录。

## 修改后如何同步

1. 在嘉立创保存原理图和 PCB。按改动同步网络、重新铺铜，运行 ERC、DRC 并检查未布线网络。
2. 元件或布局变化后，从同一版工程更新 BOM 和贴片坐标。涉及盘中孔时一并复核工艺表。避免用表格软件重新保存原始导出文件。
3. 在仓库根目录执行以下检查，确认暂存文件与本次修改相符。

```powershell
python tools/check_hardware.py
git status --short
git add -A -- hardware/
git diff --cached --stat
```

检查通过后，用本次改动的说明提交并推送。如果一起修改了固件引脚，提交前还要暂存 `firmware/main/board.h`。

脚本核对工程索引、原理图与 PCB 位号、BOM 数量、贴片位号和盘中孔表的基本完整性。仅移动元件时，位号可能完全相同，仍需核对最新坐标。电气连接、布线规则和生产工艺还需在 EDA 和板厂流程中复核。

## 本地导出文件

下列文件按需导出，Git 克隆不包含这些内容。

| 目录 | 内容 |
| --- | --- |
| `fabrication/` | Gerber、钻孔压缩包和 IPC-D-356A 测试网表 |
| `assembly/` | 装配图、位号图和交互式焊接图 |
| `mechanical/` | STEP 三维模型 |
| `drawings/` | 原理图、PCB 正反面图片、查线页和网表快照 |
| `analysis/`、`review/` | 复算脚本、输入快照及详细复核记录 |

本地交付压缩包放在仓库的 `releases/hardware/`。修改工程后应重新导出并核对再打包，避免混用不同时间的设计与制造文件。
