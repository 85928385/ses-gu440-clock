# 固件刷入教程（待补充）

> **状态**：**详细图文刷入教程后续会补上。**

CC2510F32 **只能通过 TI CC-Debug 接口**进行调试与烧录（不是标准 CMSIS-DAP / SWD / cJTAG）。

- **通用方案**：可使用支持 CC-Debug 的烧录器（例如 CC Debugger）配合对应上位机刷入 [../releases/cc2510/](../releases/cc2510/README.md) 中的固件。
- **ESP32-S3 探针方案（待开源）**：本项目实测使用作者自用的 ESP32-S3 探针（CC-Debug 功能）完成烧录，但新版 CC-Debug 支持尚未整理开源，后续会随详细刷入教程一起发布。

本文档后续将补充：

- 硬件拆解、CC-Debug 焊盘/引脚定义（DD / DC / RESET_N / GND）与接线图
- 使用 CC Debugger / 开源后的 ESP32-S3 CC-Debug 探针烧录与解锁说明
- 首次初始化 NTAG1K（`releases/cc2510/prepare.bin`）与核对板型
- 升级覆盖、三色校准（`calibration.bin`）与恢复默认五行布局
- 常见报错与排错指南

## 当前已附带的辅助脚本说明

仓库中已保留作者自用的辅助脚本，**供后续工具开源后配合使用 / 参考**：

- 预编译固件与校验和：[../releases/cc2510/](../releases/cc2510/README.md)
- PowerShell 刷写封装脚本：[../tools/install.ps1](../tools/install.ps1)（调用外部 `cc2510.py`，该脚本对应的 ESP32-S3 CC-Debug 功能尚未随本仓库开源；默认刷入 `canvas.bin`，加 `-Classic` 刷入 `clock.bin`，加 `-PrepareNfc` 先执行 `prepare.bin`）
- 恢复默认五行布局脚本：[../tools/restore_face.py](../tools/restore_face.py)（同样依赖上述未开源的上位机脚本）

> 注意：仅适用于已解锁的 CC2510F32，辅助脚本不会自动擦除锁定的原厂芯片。
