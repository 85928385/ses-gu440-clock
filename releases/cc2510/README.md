# CC2510F32 预编译固件

本目录存放面向已解锁 **SES-imagotag Vusion 2.2（`GU440`，板号 `RFRTx023B` / `EDG3-0220-A`，CC2510F32 / 8104）** 的通用预编译时钟固件镜像，校验和见 [SHA256SUMS.txt](SHA256SUMS.txt)。

| 文件 | 说明 | 推荐用途 |
| :--- | :--- | :--- |
| `canvas-js.bin` | JS0E1 / JS0C2 / JS072 画布版，采用 JS 差分波形 | 已编译，待上板 |
| `canvas.bin` | FS091 / FS093  **画布版（推荐）**：支持 Web NFC 自由画布、8 种预设表盘、2000～2099 离线农历日历、片内温度、C2 分钟快刷与本地午夜强制全刷 | 日常使用 |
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
