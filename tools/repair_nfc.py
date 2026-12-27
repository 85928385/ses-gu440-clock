"""Repair NTAG on an already flashed CC2510, retaining the clock and NOR."""
import argparse
import datetime
import hashlib
import secrets
import time
import cc_install as ci
import flash_one

# First five pages of the previous release. Always restore bytes from the board.
PRIOR_PREFIXES = {
    '0d8338c1d916cf3f6d1a6f6cfa8c75c2c92373a83bdbe707ddedd7ae80ff6431',
    '633e1cdf42558e790aa8ceca2c9966aa1eb872fc64b712c62a3aeff1091905e7',
    'a39ae07e2b1a5a5711762451bfa16531ae6927bb2273d961abbe8612f8f374dc',
    '8374c62c52ff3ba85c52359f000e7d0a5a97643949e236f71edab246a0107ff4',
}


def repair(cc, helper, images):
    start = time.monotonic()
    count = (len(helper)+1023)//1024
    nonce = secrets.token_bytes(4)
    with cc.connect() as p:
        try:
            ci.enter(p)
            log = p.command(14, length=32)
            if log[:2] != b'G\x04' or log[7] != 0x55:
                raise RuntimeError("时钟未就绪或未识别到 NTAG，请等刷新结束后重试")
            prefix = b''.join(cc.flash_read(p,i,min(48,count*1024-i))
                              for i in range(0,count*1024,48))
            if not any(data.startswith(prefix) for data in images) and hashlib.sha256(prefix).hexdigest() not in PRIOR_PREFIXES:
                raise RuntimeError("不是匹配的 CC2510 发布版，未写入")
            entered = True
            try:
                ci.write_image(cc,p,helper,"NFC 初始化程序",count,start)
                p.command(12,b'\0\0NFC!'+nonce)
                entered = False
                p.command(3)
                time.sleep(4)
                ci.enter(p)
                entered = True
                result = p.command(14,length=32)
            finally:
                if not entered:
                    ci.enter(p)
                ci.write_image(cc,p,prefix,"恢复原时钟",count,start)
                now = datetime.datetime.now()
                days = (now.date()-datetime.date(1970,1,1)).days
                p.command(12,b'\0\0GD'+days.to_bytes(2,'big'))
                p.command(15,bytes([now.hour,now.minute,now.second]))
            if result[:8] != b'\xa8\0\0\x77'+nonce:
                raise RuntimeError(f"原时钟已恢复，NFC 未通过校验，状态 {result[:4].hex()}")
            print("NFC 写权限配置和空记录回读通过，已恢复原时钟并校时")
        finally:
            p.command(3)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--dry-run',action='store_true')
    args = parser.parse_args()
    print("只修复已刷机的 CC2510，清除 NFC 记录和校时数据，保留外置画布。请移开手机。")
    cc = ci.driver(flash_one.cherry_tool())
    helper = flash_one.checked_image('CC2510','AUTO',True)[1]
    images = [flash_one.checked_image('CC2510',mode)[1] for mode in ('AUTO','JS0C1','FS')]
    if args.dry_run:
        print("DRY RUN OK - 未连接 USB")
    else:
        repair(cc,helper,images)
