from pathlib import Path
import re,json,html
root=Path(__file__).resolve().parent.parent
monorepo=root.parent
src=(monorepo/'M3-clock/m3-clock.html').read_text(encoding='utf8')
card=(monorepo/'eink-mcp-gateway/gateway/include/m3_local_assets.h').read_text(encoding='utf8')
data=list(map(int,re.findall(r'\d+',card.split('Initial[1264] = {')[1].split('}')[0])))
assert len(data)==1264
# Preserve the M3 layout, replace the Bluetooth-specific footer.
from PIL import Image, ImageDraw, ImageFont
font=ImageFont.truetype(str(monorepo/'font-lab/ZhengGeDianHei-16.ttf'),16)
for offset,text in [(360,"我的小钟  ·  GU440"),(810,"NFC 碰一碰校时和改字")]:
    row=Image.new('1',(200,18))
    draw=ImageDraw.Draw(row)
    x,y,r,b=draw.textbbox((0,0),text,font=font)
    assert r-x<=200 and b-y<=18
    draw.text((-x,(18-b+y)//2-y),text,fill=1,font=font)
    data[offset:offset+450]=row.tobytes()
date=json.loads(src.split('dateBits=')[1].split(';')[0])[0]
def rows(values):
    return ',\n'.join(','.join(map(str,values[i:i+16])) for i in range(0,len(values),16))
(root/'firmware/cc2510/classic.h').write_text('// M3 212x104, see LICENSES/SIL-OFL-1.1.txt\nstatic const __code uint8_t initial[1260]={\n'+rows(data[:1260])+'};\nstatic const __code uint16_t calendar_font[]={\n'+rows(sum(date,[]))+'};\n')
(root/'LICENSES/SIL-OFL-1.1.txt').write_text(html.unescape(src.split('<pre style="white-space:pre-wrap;overflow-wrap:anywhere;font-size:12px">')[1].split('</pre>')[0]),encoding='utf8')
