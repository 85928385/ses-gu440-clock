"""Windows erase-and-install entry point. --dry-run never opens USB."""
import argparse
import cc_install
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
EFR = ROOT / "firmware/efr32fg22"
IMAGES = {
    "CC2510": {"AUTO": "auto.bin", "FS": "canvas.bin", "JS": "auto.bin", "JS0C1": "canvas-js0c1.bin"},
    "EFR32FG22": {"AUTO": "auto.bin", "FS": "fs.bin", "JS": "clean.bin"},
}


def checked_image(board, panel, helper=False):
    folder = ROOT / "releases" / board.lower()
    path = folder / ("refurbish.bin" if helper else IMAGES[board][panel])
    data = path.read_bytes()
    sums = (folder / "SHA256SUMS.txt").read_text(encoding="ascii").splitlines()
    if f"{hashlib.sha256(data).hexdigest()}  {path.name}" not in sums:
        raise ValueError("固件 SHA256 不匹配，已停止")
    if board == "CC2510":
        valid = 3 <= len(data) <= 31744 and data[0] == 2
    else:
        valid = 320 <= len(data) <= 0x3c000 and data[:4] == bytes.fromhex("00700020")
    if not valid:
        raise ValueError("固件类型或大小错误")
    if path.name == "auto.bin":
        print("AUTO 仅识别 JS 波形，FS 屏请使用 FS 专版。")
    print(f"{board} / {panel}   {path.name}   {len(data)} bytes   SHA256 OK")
    return path, data


def cherry_tool():
    override = os.getenv("CC2510_TOOL")
    paths = [Path(override)] if override else [
        base / "CherryDAP/tools/cc2510.py" for base in (ROOT.parent, ROOT.parent.parent)]
    for path in paths:
        if path.is_file():
            return path.resolve()
    raise FileNotFoundError("找不到 CherryDAP/tools/cc2510.py，请设置 CC2510_TOOL 指向脚本")


def flash_cc(tool, cc, helper, image):
    def run(action, *args, capture=False):
        return subprocess.run([sys.executable, "-u", tool, action, "--drive-reset", *args],
                              check=True, stdout=subprocess.PIPE if capture else None, text=True)

    result = run("id", capture=True).stdout.strip()
    print(result)
    # CherryDAP also prints its pin map on stdout.
    states = [line.strip() for line in result.splitlines() if line.strip().startswith("CC2510 ")]
    if len(states) != 1:
        raise RuntimeError("未找到唯一的 CC2510 状态行，停止")
    locked = states[0] == "CC2510 0x81 rev 0x04 status 0xb6 locked=True"
    if not locked and states[0] != "CC2510 0x81 rev 0x04 status 0xb2 locked=False":
        raise RuntimeError("CC2510 型号或状态异常，停止")
    cc_install.install(cc, locked, helper, image)


def flash_efr(data):
    import device
    import unlock
    probe = unlock.select_probe()
    if not probe or not probe.unique_id:
        raise RuntimeError("请接入一支有序列号的 DAPLink 探针")
    serial = probe.unique_id
    os.environ["PROBE_ID"] = serial
    print("检测锁状态。若无法连接，请拔插同一支探针 USB，等待自动连接。")
    rc = subprocess.run([sys.executable, "-u", EFR / "unlock.py", "--erase", "--yes",
                         "--factory-only", "--serial", serial, "--timeout", "90"]).returncode
    if rc not in (0, 10):
        raise RuntimeError(f"锁状态检查或擦除失败 ({rc})，未继续写入")
    if rc == 0:
        print("如无法连接，请拔插探针 USB 一次，保持原板连接，90 秒内自动继续。")
    deadline = time.monotonic() + 90
    while True:
        try:
            with device.connect() as session:
                device.check(session.target)
            break
        except Exception as exc:
            if rc != 0 or time.monotonic() >= deadline:
                raise RuntimeError(f"无法确认 EFR32FG22，检查供电及连接。{exc}") from exc
            time.sleep(1)
    # Never repeat erase/program after a USB error.
    with device.connect() as session:
        t = session.target
        device.check(t)
        if rc == 0 and t.read32(0) != 0xffffffff:
            raise RuntimeError("原厂擦除后首字不为空，停止")
        if t.read32(0) == 0x20007000:
            if t.read8(0x20007001) in (3, 5, 7) or not t.read32(0x4003c070) & 64:
                raise RuntimeError("屏幕正在刷新，等待停止后重试")
        device.program(t, data, erase_main=True)
        device.sync(t)
        time.sleep(1)
        device.status(t)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("board", choices=IMAGES)
    parser.add_argument("panel", choices=["AUTO", "FS", "JS", "JS0C1"])
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    if args.panel not in IMAGES[args.board]:
        parser.error("不支持该主控与屏幕组合")
    path, data = checked_image(args.board, args.panel)
    cc = args.board == "CC2510"
    if cc:
        import usb.core, libusb_package
        tool = cherry_tool()
        print(tool)
        driver = cc_install.driver(tool)
        _, helper = checked_image(args.board, args.panel, helper=True)
        print("将清空 W25X10 全部 128 KiB 并预装历法，初始化 NFC 写权限，清除旧 NDEF 和校时数据。")
    else:
        sys.path.insert(0, str(EFR))
        import device, unlock
        print("将清除主控 Flash，包括两份片内画布。")
    if args.dry_run:
        print("DRY RUN OK - 未连接 USB")
        return
    if cc:
        flash_cc(tool, driver, helper, data)
    else:
        flash_efr(data)
    print("完成，固件回读校验通过，已发送电脑本地时间。")


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        sys.exit(f"停止：{exc}")
