from pyocd.core.helpers import ConnectHelper
from pathlib import Path
import time, os, argparse
def connect():
    serial=os.getenv("PROBE_ID") or os.getenv("FLASH_PRO_ID")
    probes=[p for p in ConnectHelper.get_all_connected_probes(blocking=False)
            if not serial or p.unique_id==serial]
    if len(probes)!=1:
        raise RuntimeError("Connect one CMSIS-DAP / DAPLink probe or set PROBE_ID")
    from pyocd.core.session import Session
    return Session(probes[0],target_override="cortex_m",frequency=1000000,
                   connect_mode="attach",auto_unlock=False,resume_on_disconnect=False)
def check(t):
    if t.read32(0xfe08004)!=0x160849 or t.read32(0xfe0800c)!=0x200100: raise RuntimeError("Unexpected DEVINFO")
if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument('mode',choices=['probe','prepare'])
    mode=parser.parse_args().mode
    with connect() as s:
        t=s.target
        check(t)
        if t.read32(0)!=0xffffffff: raise RuntimeError("Run RAM probe only on blank board")
        t.halt()
        b=Path(f"build/{mode}.bin").read_bytes()
        t.write_memory_block8(0x20000000,b)
        t.write_memory_block32(0x20007000,[0]*16)
        for r,v in [('sp',0x20008000),('xpsr',1<<24),('pc',int(Path(f"build/{mode}.start").read_text().split()[0],16)|1)]:
            t.write_core_register(r,v)
        t.write32(0xe000ed28,0xffffffff)
        t.resume()
        time.sleep(1.8)
        t.halt()
        result=t.read_memory_block32(0x20007000,16)
        print(*map(hex,result))
        if t.read32(0xe000ed28) or result[0 if mode=="prepare" else 11]!=0xcafe:
            raise RuntimeError("RAM operation failed")
