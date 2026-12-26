# EFR32FG22 预编译固件

本目录存放面向已解锁 **SES-imagotag Vusion 2.2（`GU440`，板号 `RFRTx023L` / `EDG3-0220-B`，Silicon Labs EFR32FG22，256 KiB Flash / 32 KiB SRAM）** 的通用预编译画布时钟固件镜像，校验和见 [SHA256SUMS.txt](SHA256SUMS.txt)。

全部镜像均为完整画布版（16 种预设表盘、自由画布、2000～2099 离线农历、片内温度、走时自补偿、片内双槽 `0x3C000 / 0x3E000`），共用 [`../../web/GU440.html`](../../web/GU440.html)。

| 文件 | 适用屏幕 | 刷新策略与实测 BUSY | 状态 |
| :--- | :--- | :--- | :--- |
| `auto.bin` | JS 系列实验版 | 双读匹配 56 或 80 字节表，未知时仅全刷 | 已编译，待上板 |
| `clean.bin` | `SE2213JS0E1` / `JS072` / `JS0C2` | **推荐**：JS 7 字节波形减残影黑白差分局刷（**1,546 ms**）+ 整点/跨日/开机/改画布三色全刷（~25 s） | ✅ `JS0E1` 与 `JS072` 已实测（`JS0C2` 未实测） |
| `quick.bin` | `SE2213JS0E1` / `JS0C2` / `JS072` | JS 36 帧极速黑白差分局刷（**784 ms**，残影较明显） | ✅ `JS0E1` 已实测 |
| `clock.bin` | `SE2213JS0E1` / `JS0C2` / `JS072` | 保底版：每分钟 PDI 三色全刷（~25 s） | ✅ 已实测 |
| `fs.bin` | `SE2213FS091` / `SE2213FS093` | FS 家族波形版 | 🧪 已编译，待上板验证 |

> **注意**：`FS` 与 `JS` 不可混刷；不可与 `CC2510` 固件互刷。升级时请使用 `firmware/efr32fg22/device.py flash --image <名称>`，**不要执行全片擦除**（避免清空片内画布双槽）。完整接线与免 `nRST` 解锁步骤见 [../../docs/FLASHING.zh-CN.md](../../docs/FLASHING.zh-CN.md)。

校验命令示例：

```sh
# Linux / macOS / WSL
cd releases/efr32fg22 && sha256sum -c SHA256SUMS.txt
```

```powershell
# Windows PowerShell
Get-FileHash .\releases\efr32fg22\*.bin -Algorithm SHA256
```

本次画布更新增加四款离线历法和四款海报，月历今天改为红底白字。请配套使用新版 [网页](../../web/GU440.html)。本次通过编译和主机渲染测试，尚未上板复测，表中实测状态指已有驱动。
