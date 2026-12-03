# 有道 USB 矩阵键盘

这是一个基于 PlatformIO 的 40 键矩阵键盘固件，可将 ATmega32U4 开发板（已在 Arduboy 上测试）作为 USB HID 键盘使用。原矩阵校准程序保留在 `calibration/main.cpp`。

## 功能

- 支持 26 个字母及已映射的功能键。
- 支持 Caps Lock、Backspace、Shift、空格、Esc、回车和方向键。
- 单独按中英键发送 Ctrl+Space 切换输入法。
- 原“音量+”键改为 Ctrl 修饰键；“音量-”仍发送媒体音量控制。
- 矩阵正反两个方向扫描，并对按键状态进行消抖。
- 字母、Backspace、方向键等按住时保持按下，松开后释放；Caps Lock 为单次触发。
- 支持 Shift 符号层和中英键功能键层。
- 通过 115200 波特率串口输出检测到的行列事件。

## 编译与烧录

在 VS Code 中打开项目，并安装 PlatformIO。编译和烧录命令：

```sh
pio run
pio run -t upload
```

如果连接了多个串口设备，请指定开发板的端口，例如：

```sh
pio run -t upload --upload-port COM20
```

`platformio.ini` 使用 Arduino Leonardo 板卡定义，以配置 ATmega32U4 和 USB HID。

查看按键扫描日志：

```sh
pio device monitor -b 115200
```

测试 USB 键盘输入时，请先在电脑上将焦点放到文本框或其他目标应用中。

## 组合键

先按住修饰键，再按对应的按键。组合键会保持按下状态直到松开；支持按住重复的按键由操作系统控制重复速度。

| 组合 | 输出 |
|---|---|
| Shift + Q/W/E/R/T/Y/U/I/O/P | 1/2/3/4/5/6/7/8/9/0 |
| Shift + A/S/D/F/G/H/J/K/L | `~` / `@` / `#` / `$` / `%` / `&` / `*` / `(` / `)` |
| Shift + Z/X/C/V/B/N/M/逗号 | `` ` `` / `/` / `-` / `_` / `:` / `;` / `?` / `.` |
| 中英 + Q/W/E/R/T/Y/U/I/O/P | F1/F2/F3/F4/F5/F6/F7/F8/F9/F10 |

单独按中英键会发送 Ctrl+Space。固件会在中英键松开时判断它是单独按下还是用于组合键。上表列出的 Shift 组合会输出自定义符号，而不是大写字母。

“音量+”键现作为 Ctrl 修饰键使用：按住该键，再按其他按键即可使用 Ctrl 组合；它不再调高音量。

## 矩阵引脚

固件按以下顺序使用两组逻辑引脚：

| 序号 | 驱动/行引脚 | 读取/列引脚 |
|---:|---|---|
| 0 | PB0 | PB4 |
| 1 | PB1 | PB5 |
| 2 | PB2 | PB6 |
| 3 | PB3 | PD3 |
| 4 | PB7 | PD5 |
| 5 | PD0 | PD7 |
| 6 | PD1 | PC6 |
| 7 | PD2 | PC7 |

这是扫描程序采用的逻辑分组，不一定是键盘上标注的行列。例如，`a` 键连接 PB2 和 PC6（第 2 行、第 6 列）。

当前键位与接线对应如下：

| 按键 | 引脚对 | 按键 | 引脚对 |
|---|---|---|---|
| a | PB2–PC6 | n | PB0–PB5 |
| b | PB3–PB5 | o | PD1–PD3 |
| c | PB2–PB6 | p | PD2–PD3 |
| d | PB2–PC7 | q | PB2–PD7 |
| e | PB2–PB4 | r | PB3–PB4 |
| f | PB3–PC7 | s | PB1–PC7 |
| g | PB3–PC6 | t | PB3–PD7 |
| h | PB0–PC6 | u | PB0–PB4 |
| i | PD0–PD3 | v | PB3–PB6 |
| j | PB0–PC7 | w | PB1–PB4 |
| k | PD0–PC7 | x | PB1–PB6 |
| l | PD1–PC7 | y | PB0–PD7 |
| m | PB0–PB6 | z | PB2–PB5 |
| Caps Lock | PB1–PD7 | Backspace | PB4–PD0 |
| 中英 | PD2–PC7 | Shift | PB7–PC6 |
| Ctrl（原音量+） | PB6–PD2 | 音量- | PD2–PC6 |
| 空格 | PD2–PD7 | Esc | PD1–PD5 |
| 回车 | PB6–PD1 | 上 | PD1–PC6 |
| 下 | PB5–PD0 | 左 | PB5–PD1 |
| 右 | PB5–PD2 | 逗号 | PB6–PD0 |

## 硬件

固件使用 ATmega32U4 内部上拉电阻作为矩阵输入，并逐根拉低扫描线。由于校准报告只记录每个按键对应的引脚对，没有记录导通方向，固件会正反方向扫描。(可以再优化)
![1](image/README/零件1.PNG)
![2](image/README/1796292719060.png)

[下载完整硬件原理图（PDF）](hardware/SCH_Schematic1_2026-12-03.pdf)

## 项目文件

- `src/main.cpp`：USB 键盘固件与键位映射。
- `calibration/main.cpp`：独立的矩阵校准程序；默认 PlatformIO 环境不会编译此文件。
- `keyboard_test/main.cpp`：保留的 USB Keyboard 示例。
# Todo
1,使用第三方固件,https://qmk.fm/,QMK支持atmega32u4
2,添加无线功能,二/三模,换主控
3.......