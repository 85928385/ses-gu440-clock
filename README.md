# ses-gu440-clock — SES-imagotag Vusion 2.2 (GU440) 时钟固件

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)
[![MCU: CC2510F32](https://img.shields.io/badge/CC2510F32-Ready-brightgreen.svg)](#硬件支持)
[![MCU: EFR32FG22](https://img.shields.io/badge/EFR32FG22-Planned-lightgrey.svg)](firmware/efr32fg22/README.md)
[![Display](https://img.shields.io/badge/Display-2.2%22%20212%C3%97104%20BWR-red.svg)](#硬件支持)
[![Web NFC](https://img.shields.io/badge/Config-Web%20NFC-orange.svg)](web/GU440.html)

面向 **SES-imagotag Vusion 2.2（GU440）** 212×104 黑白红三色墨水屏的开源 **NFC 时钟固件**（附带配套网页校时与表盘编辑工具）。因为这款价签本身没有蓝牙，所以通过板载 NFC 碰一碰来完成校时、切换表盘与修改底图。

> **项目简介（English）**：Open-source NFC clock firmware for SES-imagotag Vusion 2.2 (GU440, CC2510; EFR32FG22 planned). Licensed under GPL-3.0.

> **待补充说明**
> - **详细刷入教程**：CC2510 仅支持 **CC-Debug** 调试/烧录；作者自用的 ESP32-S3 探针新版 CC-Debug 功能尚未整理开源，后续将与详细刷入教程一并补上，详见 [docs/FLASHING.zh-CN.md](docs/FLASHING.zh-CN.md)。
> - **EFR32FG22 版本**：后续补充，详见 [firmware/efr32fg22/README.md](firmware/efr32fg22/README.md)。

---

## 效果预览

### 8 种内置表盘模板

通过单文件网页编辑器 [web/GU440.html](web/GU440.html) 一键切换布局、编辑文字或自由绘制底图，无需重刷固件：

![ses-gu440-clock 8 种布局预览](docs/images/templates.png)

包含：**经典 · 时间居左**、**留白 · 时间居右**、**自由画布 · 底图**、**细线 · 轻笔画**、**原版 · 无温度**、**右侧细体 · 全黑 12 小时**、**整月日历** 与 **日历 + 时间**。

### 整月农历日历与经典样式

| 整月农历日历（含干支生肖、ISO 周次与芯片温度） | 经典 M3 风格默认样式 |
| :---: | :---: |
| ![整月日历预览](docs/images/calendar-preview.png) | ![经典样式预览](docs/images/preview.png) |

---

## 核心特性

- **NFC 校时与配盘**：硬件本身没有蓝牙，因此直接利用板载 NFC（1K NTAG）配合本机 Sleep Timer 实现校时、表盘切换与底图更新。
- **配套单文件 Web NFC 校时与表盘页**：托管 [web/GU440.html](web/GU440.html) 到 HTTPS 后即可用安卓 Chrome 直接校时、选表盘、改文字或绘制底图（支持缝合像素 12 / 正格点黑 16 点阵与本机草稿）。
- **混合刷新策略**：
  - 上电、整点、每天本地 `00:00` 跨日以及 NFC 提交画面时执行三色全刷；
  - 同小时换分采用 **C2 黑白差分局刷**（窗口 `52×48`），缩短换分耗时并减少整屏闪烁；
  - 纯月历模式无分钟刷新，整点更新温度。
- **2000～2099 离线农历日历**：固件与网页共用同一份压缩月首表，支持周末红字、当日红圈、干支生肖年（按正月初一切换）与 ISO 周次。
- **片内温度显示**：读取 CC2510 12 位 ADC 通道 14（未做单点校准，仅供参考），随全刷更新；可选「原版 · 无温度」布局隐藏，自由画布时钟置于右上角时优先显示时钟。
- **自动走时与漂移补偿**：使用 26 MHz 晶振校准低频 RC；首次 NFC 校时建立基准，6 小时～90 天内再次校时自动估算频偏并以 `1/16` 低频周期为单位做分数累积补偿，结果连同 CRC 持久化于 NTAG 用户块 `0x36`。
- **双槽外置 Flash 安全存储**：画布版仅使用板载 W25X10 的 `0x4000～0x7FFF`（双 8 KiB 槽），写入后按页回读校验 CRC 与解码长度再提交，重启自动选择较新有效槽；全空时自动载入出厂默认五行模板。

---

## 硬件支持

| 型号 | 主控 | 屏幕 | NFC / 存储 | 当前状态 |
| :--- | :--- | :--- | :--- | :--- |
| SES-imagotag Vusion 2.2（GU440） | TI **CC2510F32**（8104） | 212×104 黑白红（标签 `SE2213FS091`） | 1K NTAG（I²C `0x55`）、W25X10 | **已支持**（画布版 + 经典版） |
| SES-imagotag Vusion 2.2（GU440） | Silicon Labs **EFR32FG22** | 212×104 黑白红 | — | **计划中，后续补充** |

---

## 快速导航

- **使用教程（推荐先看）**：[USAGE.zh-CN.md](USAGE.zh-CN.md)
- **刷入教程（待补充）**：[docs/FLASHING.zh-CN.md](docs/FLASHING.zh-CN.md)
- **预编译固件**：[releases/cc2510/](releases/cc2510/README.md)（含 SHA-256 校验）
- **网页画布编辑器**：[web/GU440.html](web/GU440.html)
- **技术文档**：
  - [协议、Flash 布局与架构说明](docs/protocol-and-architecture.zh-CN.md)
  - [刷新实验记录与 C2 波形](docs/refresh-notes.zh-CN.md)
  - [面板极性与红色平面分析](docs/display-polarity-analysis.zh-CN.md)

---

## 仓库结构

```text
.
├── firmware/
│   ├── cc2510/          # CC2510F32 固件源码与 build.sh
│   └── efr32fg22/       # EFR32FG22 移植占位（后续补充）
├── releases/
│   └── cc2510/          # 预编译通用固件（canvas.bin / clock.bin / prepare.bin / calibration.bin）
├── web/                 # Web NFC 画布编辑器与单文件打包脚本（含 legacy/ 旧版入口）
├── android/             # Android 配套应用源码（调试签名 APK 不入库）
├── tools/               # 资源生成与辅助脚本（字库/农历表/刷写封装）
├── tests/               # 主机端协议、渲染、画布与浏览器自动化测试
├── docs/                # 技术文档、刷入教程占位与预览图片
├── LICENSES/            # 第三方许可证（SIL OFL 1.1）
├── USAGE.zh-CN.md       # 完整使用教程
├── NOTICE               # 第三方致谢与字库声明
└── LICENSE              # GNU GPL v3.0
```

---

## 从源码构建与测试

依赖：`sdcc`（实测 4.5.0）、`makebin`、`gcc`、`node`、`python3`（可选 `Pillow` 与 Chrome 用于浏览器/预览校验）。

```sh
# 1. 构建 CC2510 固件（产物输出至 build/，已被 .gitignore 忽略）
sh firmware/cc2510/build.sh canvas       # 画布版（推荐）：C2 快刷 + 农历 + 温度 + 午夜全刷
sh firmware/cc2510/build.sh              # 经典版：每分钟全刷基线
sh firmware/cc2510/build.sh prepare      # 一次性 NTAG1K 出厂配置初始化程序
sh firmware/cc2510/build.sh calibration  # 三色极性校准图

# 2. 重新打包单文件网页编辑器 web/GU440.html
node web/bundle.js

# 3. 运行主机端单元测试与渲染测试
node tests/test.js
gcc -Wall -Wextra -Werror -iquote firmware/cc2510 tests/test.c -o build/test && ./build/test < build/test.ndef
gcc -O2 -Wall -Wextra -Werror -iquote firmware/cc2510 tests/test_render.c -o build/test_render && ./build/test_render
node tests/test_canvas.js
gcc -O2 -Wall -Wextra -Werror -iquote firmware/cc2510 tests/test_canvas.c -o build/test_canvas && ./build/test_canvas
gcc -O2 -Wall -Wextra -Werror -iquote firmware/cc2510 -DFAST_C2 tests/test_fast.c -o build/test_fast && ./build/test_fast
python3 tests/test_schedule.py
```

可选的浏览器端 8 模板一致性校验（默认使用 Windows Chrome 与微软雅黑标签字体，可通过环境变量 `CHROME_BIN` / `LABEL_FONT` 覆盖）：

```sh
python tests/test_browser.py
```

Android 配套应用构建需要 JDK 11、Android SDK Platform 32 与 Build Tools 33.0.2（设置 `ANDROID_HOME` 后运行 `android/build.ps1`，产物与签名密钥均不会提交至 git）。

---

## 路线图

- [x] CC2510F32 离线时钟固件（经典版 / 画布版）
- [x] C2 黑白差分分钟快刷与本地午夜强制全刷
- [x] 8 种预设表盘、自由画布、2000～2099 离线农历日历与片内温度
- [x] 单文件 Web NFC 画布编辑器与漂移补偿持久化
- [ ] **详细硬件接线与固件刷入教程**（后续补充）
- [ ] **EFR32FG22 版本时钟固件与对应文档**（后续补充）
- [ ] 同步更新 Android 配套应用并完善长期功耗与走时实测数据

---

## 许可证与致谢

- 本项目源代码与文档采用 **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)** 开源。
- 内置点阵字模衍生自 **正格点黑 16**、**DotGothic16** 与 **缝合像素字体 12 简体等宽版**，遵循 **[SIL OFL 1.1](LICENSES/SIL-OFL-1.1.txt)**。详见 [NOTICE](NOTICE)。
- 引脚与屏幕驱动参考 [andrei-tatar/imagotag-hack](https://github.com/andrei-tatar/imagotag-hack) 与 [ZinggJM/GxEPD2](https://github.com/ZinggJM/GxEPD2)，并查阅 TI SWRS055G / SWRA124、NXP NT3H2111/2211、Good Display GDEW0213Z16 及 Pervasive Displays 公开资料。
