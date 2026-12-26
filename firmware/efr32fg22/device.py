"""DAPLink SWD utility for GU440 (RFRTx023L). Status reads do not reset the board."""
import argparse
import datetime
import struct
from pathlib import Path
import time
from probe import connect,check

def program(t,image,erase_main=False):
    if not 320<=len(image)<=0x3c000 or struct.unpack_from('<I',image)[0]!=0x20007000:
        raise ValueError("Unexpected clock image")
    t.halt()
    page=8192
    def wait(mask,expected=0):
        deadline=time.monotonic()+2
        while time.monotonic()<deadline:
            v=t.read32(0x4003001c)
            if v&0x10046: raise RuntimeError(hex(v))
            if v&mask==expected:return
        raise TimeoutError("MSC")
    t.write32(0x40008068,t.read32(0x40008068)|0x20000)
    t.write32(0x4003003c,0x1b71)
    t.write32(0x4003000c,1)
    try:
        if erase_main:
            print("Erasing 256 KiB main flash including both canvas slots",flush=True)
            blank=b"\xff"*page
            for a in range(0,0x40000,page):
                if bytes(t.read_memory_block8(a,page))!=blank:
                    t.write32(0x40030014,a)
                    t.write32(0x40030010,2)
                    wait(33);wait(33)
                    if bytes(t.read_memory_block8(a,page))!=blank:
                        raise RuntimeError(f"Erase verify failed at {a:#x}")
            print("All 32 pages blank",flush=True)
        for a in reversed(range(0,len(image),page)):
            data=image[a:a+page].ljust(page,b'\xff')
            old=bytes(t.read_memory_block8(a,page))
            if old==data:continue
            t.write32(0x40030014,a)
            if old!=b'\xff'*page:
                t.write32(0x40030010,2)
                wait(33);wait(33)
            t.write32(0x40030014,a)
            for i,(w,) in enumerate(struct.iter_unpack('<I',data)):
                if a+4*i>=len(image):break
                if i:wait(8,8)
                t.write32(0x40030018,w)
            t.write32(0x40030010,4)
            wait(33);wait(33)
            if bytes(t.read_memory_block8(a,page))!=data:
                raise RuntimeError(f"Verify error at {a:#x}")
            print(f"{a:#x} verified")
    finally:
        t.write32(0x4003000c,0)
        t.write32(0x4003003c,0)
        t.flush()
    if bytes(t.read_memory_block8(0,len(image)))!=image:raise RuntimeError("Image mismatch")
    print(len(image),"bytes verified")

def sync(t):
    t.halt()
    t.write32(0x20007000,0)
    t.write32(0xe000edf0,0xa05f0001)
    t.write32(0xe000ed0c,0x05fa0004)
    t.flush()
    time.sleep(.2)
    if t.read32(0x20007000)!=0x132:raise RuntimeError("Boot failed")
    now=datetime.datetime.now()
    day=(now.date()-datetime.date(1970,1,1)).days
    t.write_memory_block32(0x20007104,[now.hour*3600+now.minute*60+now.second,day])
    t.write32(0x20007100,0x32474652)
    t.flush()
    print(now)
def status(t):
    b=bytes(t.read_memory_block8(0x20007000,32))
    print(t.get_state(),b.hex(' '))
    if b[25] in (56,80):
        print(f"OTP profile JS{b[25]}, read mismatch={b[24]}")
    print(f"state={b[1]} {b[3]:02}:{b[4]:02}:{b[5]:02} NTAG={b[7]:02x} slot={b[12]:02x} busy={b[13]} timeout={b[15]} refresh={b[14]} partial={b[18]} ms={256*b[16]+b[17]} temp={int.from_bytes(b[27:28],signed=True)} syncs={b[21]}")
if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument("cmd",choices=["flash","status","sync"])
    args.add_argument("--image",choices=["clock","quick","clean","fs","auto"],default="clock")
    args.add_argument("--file",help="Explicit firmware .bin path (overrides --image)")
    opts=args.parse_args()
    cmd=opts.cmd
    with connect() as s:
        t=s.target
        check(t)
        if cmd!="status" and t.read32(0)==0x20007000:
            if t.read8(0x20007001) in (3,5,7) or not t.read32(0x4003c070)&64:
                raise RuntimeError("Panel active; wait for idle before reset")
        if cmd=="flash":
            image_path=Path(opts.file) if opts.file else Path(f'build/{opts.image}.bin')
            program(t,image_path.read_bytes())
        if cmd!="status":
            if t.read32(0)!=0x20007000:raise RuntimeError("Clock absent")
            sync(t)
            time.sleep(1)
        status(t)
