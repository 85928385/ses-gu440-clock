# CC2510F32 预编译固件

本目录存放面向已解锁 **SES-imagotag Vusion 2.2（`GU440`，板号 `RFRTx023B` / `EDG3-0220-A`，CC2510F32 / 8104）** 的通用预编译时钟固件镜像，校验和见 [SHA256SUMS.txt](SHA256SUMS.txt)。

| 文件 | 说明 | 推荐用途 |
| :--- | :--- | :--- |
| `auto.bin` | JS 屏启动双读，按布局选 56 或 80 字节表，未知时仅全刷 | JS0C1 实测局刷 2.040 秒，JS0E1 实测 1.527 秒，PM0 续航待测。FS 请用 canvas.bin |
| `canvas-js0c1.bin` | CC2510 + SE2213JS0C1，8 字节组，正反预脉冲加 50 帧 | 样板局刷约 2.04 秒，残影明显减轻。重新编译的整包待复测 |
| `canvas-js0c1-quick.bin` | JS0C1，32 帧 | 样板换分成功，残影偏重 |
| `canvas-js0c1-full.bin` | JS0C1，仅三色全刷，每次换分约 24 秒 | 对照版 |
| `canvas-js.bin` | JS0E1 / JS0C2 / JS072 画布版，采用 JS 差分波形 | 已编译，待上板 |
| `canvas.bin` | FS091 / FS093  **画布版（推荐）**：支持 Web NFC 自由画布、16 种预设表盘、2000～2099 离线农历日历、片内温度、C2 分钟快刷与本地午夜强制全刷 | 日常使用 |
| `clock.bin` | **经典版（v1 基线）**：每分钟三色全刷，配合 `web/legacy/index.html` 便签入口 | 稳定性对比 / 回退 |
| `prepare.bin` | 一次性 NTAG1K 出厂配置初始化程序（仅对匹配的 1K 配置写块 `0` 与 `0x38`，保留 I²C 地址与原 NDEF） | 仅首次初始化时使用 |
| `calibration.bin` | 三色（黑白红）极性校准测试图 | 屏幕极性与朝向核对 |

详细接线与刷入教程见 [../../docs/FLASHING.zh-CN.md](../../docs/FLASHING.zh-CN.md)。

校验命令示例：

```sh
# Linux / macOS / WSL
cd releases/cc2510 && sha256sum -c SHA256SUMS.txt
```

```powershell
# Windows PowerShell
Get-FileHash .\releases\cc2510\*.bin -Algorithm SHA256
```

本次画布更新增加四款离线历法和四款海报，月历今天改为红底白字。请配套使用新版 [网页](../../web/GU440.html)。本次通过编译和主机渲染测试，尚未上板复测，表中实测状态指已有驱动。

`refurbish.bin` 仅供 ERASE 脚本临时运行，会清空 W25X10 整个 128 KiB 主存储区并预装历法资源，同时初始化 NFC 并清除旧 NDEF 和校时记录。不要当作时钟固件刷入。重新编译用 `sh firmware/cc2510/build.sh refurbish`。
