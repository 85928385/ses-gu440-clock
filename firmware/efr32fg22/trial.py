from device import *
import sys
with connect() as s:
 t=s.target;check(t)
 kind=int(sys.argv[1])
 if not 1<=kind<=7:raise ValueError(kind)
 image=Path('build/trial.bin').read_bytes()
 if t.read8(0x20007001) not in (1,4,6) or not t.read32(0x4003c070)&64:raise RuntimeError('busy')
 if bytes(t.read_memory_block8(0,len(image)))!=image:
    program(t,image);sync(t);time.sleep(1)
 if kind:
    t.write32(0x20007114,kind);t.flush()
 status(t)
 print(datetime.datetime.now(),t.read32(0x20007118))
