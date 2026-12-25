"""Explicit restore, limited to GU440 via CherryUSB.
Run from project root:
  python tools/restore_face.py flash --drive-reset --replace releases/cc2510/canvas.bin
"""
import sys,runpy,usb.core
from pathlib import Path
tool=Path(__file__).resolve().parents[3]/'CherryDAP/tools/cc2510.py'
find=usb.core.find
def cherry_only(*args,**kwargs):
    kwargs['custom_match']=lambda d:d.product=='CherryUSB CMSIS-DAP'
    return find(*args,**kwargs)
usb.core.find=cherry_only
allowed={
    ('flash','--drive-reset','--replace','build/canvas.bin'),
    ('flash','--drive-reset','--replace','releases/cc2510/canvas.bin'),
}
if tuple(sys.argv[1:]) not in allowed:
    sys.exit('Run from project root with: flash --drive-reset --replace releases/cc2510/canvas.bin (or build/canvas.bin)')
ns=runpy.run_path(str(tool))
probe=ns['Probe']
original=probe.command
def command(self,opcode,payload=b'',length=0):
    if opcode==12 and len(payload)==6 and payload[:4]==bytes([0,0,71,68]):
        print('Requesting original five-line layout on this startup only')
        payload=payload[:3]+b'F'+payload[4:]
    return original(self,opcode,payload,length)
probe.command=command
ns['main']()
