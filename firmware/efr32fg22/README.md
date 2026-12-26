# GU440（RFRTx023L）五行时钟 · EFR32FG22

**选屏提示** 本文的 clock、quick、clean 均用于 JS 屏。FS091 / FS093 请使用实验版 [fs.bin](../../releases/efr32fg22/fs.bin)，在本目录运行 `wsl sh build.sh fs` 和 `python device.py flash --image fs`。该组合仅通过编译，未上板验证。

实测板为 256 KiB Flash、32 KiB SRAM，屏幕 SE2213JS0E1，212×104 黑白红。使用 [原版网页](../../web/GU440.html) 通过 Android Chrome HTTPS 写入。断电后请重新校时。每 2 秒轮询 NTAG，分包时按网页提示移开再碰。画布整包校验通过才提交，传输中断电需要从头发送。

保底版 clock.bin 使用 PDI 三色全刷，约 19 至 22°C 的样板实测约 25 秒。每分钟都会闪动，切换到整月无时钟模板可减少刷新。整点和跨日也会全刷。CC2510 版 C2 在这块样板上触发长波形，不在新屏上启用。温度来自片内 EMU，可能高于室温。走时使用 LFRCO 和 RTCC，连续供电并间隔 6 小时至 90 天再次 NFC 校时可估算频差。补偿保存在 NTAG。手机端 NFC 实传已确认正常；长期误差及电池寿命待测。

| 功能 | 接线 |
| --- | --- |
| DAPLink（SWD） | PA01 CLK、PA02 DIO、共地，目标板需供电 |
| 屏幕 | PC00 MOSI、PC01 SCK、PC02 CS、PC03 DC、PC04 RST、PC06 低电平供电、PA07 BUSY 低有效 |
| NT3H2111 | PC05 高电平供电、PD02 SDA、PD03 SCL、地址 0x55 |

## 构建和烧录

在此目录运行。主机需安装 Python 和 pyOCD，WSL 内安装 gcc-arm-none-eabi 和 binutils-arm-none-eabi。存在多只 DAPLink 探针时，按 `probe.py` 的环境变量指定目标探针序列号。程序检查 DEVINFO 和容量，适用于本次实测芯片。仅在屏幕空闲时刷写或复位。

~~~powershell
wsl sh build.sh
python device.py flash
python device.py status
~~~

使用 [预编译镜像](../../releases/efr32fg22/README.md)（如 `clean.bin` / `fs.bin` / `clock.bin`）时可将其复制到 `build/` 代替构建。完整接线、SWD 防偷电与免 `nRST` DCI 解锁步骤见 [../../docs/FLASHING.zh-CN.md](../../docs/FLASHING.zh-CN.md)。flash 写入并校验程序页后复位校时。sync 只复位并校时。status 读取运行状态，不触发复位。调试器挂接时允许 EM2 调试，独立供电后若难以连接，请在上电窗口连接。状态 4 表示空闲，slot=40 或 60 是已挂载画布，timeout=0 表示本次未超时。

画布使用片内最后两页（0x3C000、0x3E000，各 8192 字节）。上传期间用 RAM 暂存，校验通过后才写非活动页，最后写提交标记。正常刷写保留画布。不要使用全片擦除来升级。首次运行在两页均空白时写入默认五行模板。

## 新板一次性设置

本次样板已初始化，日常更新请跳过。以下 RAM 工具只在程序区起始字为空时运行。probe 只读检查 NTAG、屏幕复位和候选外置存储。prepare 仅适用于相同出厂配置且需要开放手机写入的自有标签，会修改 NTAG 写权限并比对用户区 CRC。已可写的标签无需执行。

~~~powershell
wsl sh probe.sh
python probe.py probe
wsl sh probe.sh prepare
python probe.py prepare
~~~

参考 [georgestephanis 的 FG22 实测](https://github.com/georgestephanis/hacking-imagotags)、[TenOfNine 的接线记录](https://github.com/TenOfNine/imagotag-vusion-esl-reverse-engineering)、[PDI 小屏全刷驱动](https://github.com/PervasiveDisplays/EPD_Driver_GU_small) 和 [Silicon Labs FG22 寄存器定义](https://github.com/SiliconLabs/gecko_sdk/tree/gsdk_4.4/platform/Device/SiliconLabs/EFR32FG22/Include)。其他板型的屏幕和引脚并不完全相同。

## SE2213JS0E1 局刷对照记录

2026-12-26，样板实测。以下测试只记录 BUSY 时长和观察结果，无法据此确定控制器型号。

| 方案 | 实测 |
| --- | --- |
| PDI 三色全刷 CF 8D | 约 25 秒，五行时钟显示正常 |
| FF 8F 加 C2 黑白差分表 | 计时到 5000 ms 后仍忙，再等待 90 秒超时 |
| DF 8F 加 PDI 快刷温度标记及新旧帧 | 约 15 秒，未验证画面是否正确 |
| FF 8D 加连续写入的 60 字节表 | 5 秒后仍忙，追加等待 90 秒超时 |
| FF 8F 加 C2，5 秒后停止演示 | 11:31:27，旧分钟 30，目标 31；肉眼仍是 30，发关升压指令后 100 ms 内 BUSY 未释放 |

演示代码由 DEMO5 宏隔离，正式构建未启用。屏幕处于忙状态时中断驱动可能留下残影，不作为日常刷新方式。已恢复并校验全刷版。


## JS0E1 和 JS072 差分局刷

同一块 RFRTx023L 通过 PC00 切换输入，用 0xA2 读取屏幕 OTP。两次均读到首字节 A5，偏移 0x0B1B 的参数为 CF 8D。观察到数据每 56 字节重复，按 8 组、每组 7 字节的形式试验。寄存器和波形解释来自本板实验，尚未确认控制器型号。OTP 数据与下表计时均来自 SE2213JS0E1。同板换装 SE2213JS072 后用户确认显示正常，沿用 clean.bin（JS0C2 尚未实测）。尚未独立测量 JS072 的 OTP、耗时或长期残影。

| 固件 | 换分策略 | 30 → 31 实测 BUSY |
|---|---|---|
| quick.bin | 36 帧目标驱动，残影明显 | 784 ms |
| clean.bin | 2 帧与 4 帧反向和正向脉冲，随后 50 帧目标驱动 | 1546 ms |
| clock.bin | 保留三色全刷 | 约 25 秒 |

两种差分固件均以 FF 8F 和 0x50=07 初始化。每个 LUT 寄存器单独写入 56 字节，旧、新分钟分别写入 0x10、0x13，未变化像素用中性波形。属于差分更新，未验证物理扫描窗口。BUSY 时长不含复位、装载和关升压。开机、校时、整点、跨日、模板更新走全刷。超时回退到全刷。长期褪色、功耗和温度范围仍待测试。

~~~powershell
wsl sh build.sh clean
python device.py flash --image clean
python device.py status
~~~

构建和烧录另一版本时同步替换两处 clean 为 quick。无参数构建与烧录仍使用 clock。trial 为台架诊断版，运行时暂停自动换分，不供日常使用。对照测试中 DF 8F 约 14.1 秒后整屏黑，残留 30。44/42 字节短表在 FF 8F 和 FF 8D 下均约 18 秒，FF 8F 未成功换分。
