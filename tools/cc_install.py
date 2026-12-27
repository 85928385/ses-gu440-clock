"""CC2510 production path using the neighbouring CherryDAP's paced Probe API."""
from datetime import date
import importlib.util
import secrets
import time

PAGE = 1024
BLANK = b'\xff' * PAGE


def driver(path):
    spec = importlib.util.spec_from_file_location("cherry_cc2510", path)
    cc = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(cc)
    for name in ("Probe", "connect", "flash_read"):
        if not hasattr(cc, name):
            raise RuntimeError("请更新 CherryDAP/tools/cc2510.py")
    return cc


def enter(p):
    # Same driven session as cc2510.py --drive-reset.
    if p.enter(True) != (4, 0xb2) or p.command(11, length=2) != b'\x5a\xa5':
        raise RuntimeError("主控未解锁或通信不稳定")


def erase_locked(p):
    if p.identify(True) != (4, 0xb6) or p.enter(True) != (4, 0xb6):
        raise RuntimeError("擦除前芯片状态发生变化")
    _, busy, last, _ = p.command(10, b"ERASE-F32", 4)
    if not busy or last == 255 or not last & 0x80:
        raise RuntimeError("整片擦除未确认，停止，不重复发送")
    time.sleep(.05)


def verify(cc, p, addr, expected):
    for off in range(0, len(expected), 48):
        part = expected[off:off+48]
        if cc.flash_read(p, addr+off, len(part)) != part:
            raise RuntimeError(f"校验不一致 0x{addr+off:04x}")


def write_image(cc, p, data, label, count, start):
    if not 3 <= len(data) <= count*PAGE or data[0] != 2:
        raise ValueError("镜像不符合 CC2510 应用区布局")
    data = data.ljust(count*PAGE, b'\xff')
    for step in range(count):
        page = count-1-step
        print(f"[{time.monotonic()-start:.0f}s] {label} {step+1}/{count}  页 {page} 擦写并回读", flush=True)
        block = data[page*PAGE:(page+1)*PAGE]
        for off in range(0, PAGE, 48):
            p.command(12, off.to_bytes(2, 'big') + block[off:off+48])
        # Explicit erase even on B2. Always leave the lock page untouched.
        p.command(13, bytes([page, 1])+b"WRITE")
        verify(cc, p, page*PAGE, block)


def install(cc, locked, helper, image):
    start = time.monotonic()
    nonce = secrets.token_bytes(4)
    with cc.connect() as p:
        try:
            if locked:
                print("原厂锁定，执行一次主控整片擦除")
                erase_locked(p)
            enter(p)
            verify(cc, p, 31*PAGE, BLANK)
            write_image(cc, p, helper, "临时初始化程序", (len(helper)+1023)//1024, start)
            p.command(12, b"\0\0W25X"+nonce)
            p.command(3)
            print("擦除 W25X10、验空、预装历法，初始化 NFC 并清理旧记录。请移开手机，等待 16 秒", flush=True)
            time.sleep(16)
            enter(p)
            report = p.command(14, length=32)
            if report[4:8] != nonce or report[0] != 0xa7:
                raise RuntimeError(f"初始化回执与本次请求不匹配，记录 {report[:8].hex()}，未写入正式固件")
            if report[1]:
                raise RuntimeError(f"W25X10 初始化未通过，记录 {report[:8].hex()}，未写入正式固件")
            print("外置 Flash 已验空并预装历法资源，回读通过")
            if report[2:4] != b"\x00\x77":
                reason = {1:"未读到 NTAG，请移开手机",2:"标签类型、容量或访问配置不匹配",
                          3:"静态锁位或 CC 异常",4:"动态锁位异常",5:"动态锁位回读失败",
                          6:"写权限回读失败",7:"空 NDEF 写入失败",8:"用户区清理失败",
                          9:"末块回读失败",10:"最终 CC 核对失败"}.get(report[2],"初始化程序未确认 NFC")
                raise RuntimeError(f"NFC 初始化失败（{report[2]}）：{reason}。尚未写入正式固件")
            print("NFC 可写配置与空 NDEF 回读通过")
            write_image(cc, p, image, "正式固件", 31, start)
            verify(cc, p, 31*PAGE, BLANK)
            now = time.localtime()
            days = (date(*now[:3])-date(1970, 1, 1)).days
            p.command(12, b"\0\0GD"+days.to_bytes(2, "big"))
            p.command(15, bytes(now[3:6]))
            print(f"主控 32 KiB 分页回读通过，耗时 {time.monotonic()-start:.1f} 秒")
        finally:
            p.command(3)
