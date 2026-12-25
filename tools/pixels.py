"""Build fixed size, one-bit glyphs from the original clock fonts."""
from pathlib import Path
from PIL import ImageFont,ImageDraw,Image
from base64 import b64encode
root=Path(__file__).resolve().parent.parent
monorepo=root.parent
ranges=[(32,126),(160,255),(0x2000,0x206f),(0x2100,0x21ff),(0x2460,0x26ff),(0x3000,0x303f),(0x4e00,0x9fff),(0xff01,0xff60)]
import json
out=['const spans='+json.dumps(ranges)+';']
for size,file in [(12,'fusion-pixel-12px-monospaced-zh_hans.ttf'),(16,'ZhengGeDianHei-16.ttf')]:
 f=ImageFont.truetype(str(monorepo/'font-lab'/file),size,layout_engine=ImageFont.Layout.BASIC)
 a=bytearray()
 for lo,hi in ranges:
  for i in range(lo,hi+1):
   im=Image.new('1',(16,size))
   ImageDraw.Draw(im).text((0,0 if size==12 else -5),chr(i),font=f,fill=1)
   a.extend(im.tobytes())
 out.append("const pixels%d=atob('%s');"%(size,b64encode(a).decode()))
(root/'web/pixels.js').write_text('\n'.join(out),encoding='ascii')
