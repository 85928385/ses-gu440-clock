from pathlib import Path
import json,math
from PIL import Image, ImageDraw, ImageFont
root=Path(__file__).resolve().parents[1]
rows=[list(map(int,x.split())) for x in (root/'build/sky.txt').read_text().splitlines()]
terms=rows[:101]
base=list(map(min,zip(*terms)))
def pack(a):
 assert all(0<=v<4 for v in a)
 return [sum(v<<(2*j) for j,v in enumerate(a[i:i+4])) for i in range(0,len(a),4)]
offset=pack([v-b for row in terms for v,b in zip(row,base)])
phase=pack([v for _,v in rows[101:]])
months=[int(l.split()[0]) for l in (root/'build/lunar.txt').read_text().splitlines()]
assert [x[0] for x in rows[101:]][:len(months)]==months
names='小寒大寒立春雨水惊蛰春分清明谷雨立夏小满芒种夏至小暑大暑立秋处暑白露秋分寒露霜降立冬小雪大雪冬至'
moons=['新月','蛾眉月','上弦月','盈凸月','满月','亏凸月','下弦月','残月']
letters=''.join(dict.fromkeys('时距天今'+names+''.join(moons)))
fest='春节元宵端午七夕中秋重阳腊八除夕'
letters=''.join(dict.fromkeys(letters+fest+"相"))
font=ImageFont.truetype(str(root.parent/'font-lab/fusion-pixel-12px-monospaced-zh_hans.ttf'),12,layout_engine=ImageFont.Layout.BASIC)
glyphs=[]
for ch in letters:
 im=Image.new('1',(16,12))
 ImageDraw.Draw(im).text((0,0),ch,font=font,fill=1)
 glyphs.extend(int.from_bytes(im.tobytes()[i:i+2],'big') for i in range(0,24,2))
def ids(s):return [letters.index(ch)+57 for ch in s]
data=dict(termBase=base,festChars=ids(fest),termChars=ids(names),moonChars=ids(''.join(m.ljust(3,'月') for m in moons)),light=[round(50-50*math.cos(i*math.pi/60)) for i in range(61)])
assets=offset+phase+[v for g in glyphs for v in [g>>8,g&255]]
data['assets']=assets
data['moonOffset']=len(offset)
(root/'web/sky.js').write_text('const skyChars='+json.dumps(letters)+',sky='+json.dumps(data)+';\n',encoding='ascii')
del data['assets'],data['moonOffset']
with (root/'firmware/cc2510/sky_data.h').open('w',encoding='ascii') as out:
 out.write(f'#define SKY_BYTES {len(assets)}u\n#define MOON_OFF {len(offset)}u\n#define FONT_OFF {len(offset)+len(phase)}u\n')
 for name,a in data.items():
  typ='uint16_t' if max(a)>255 else 'uint8_t'
  out.write('static const __code '+typ+' '+name+'[]={\n'+',\n'.join(','.join(map(str,a[i:i+24])) for i in range(0,len(a),24))+'};\n')
import binascii
with (root/'firmware/cc2510/preload.h').open('w',encoding='ascii') as out:
 out.write(f'#define SKY_CRC 0x{binascii.crc_hqx(bytes(assets),65535):04x}u\n#ifdef PRELOAD_IMAGE\n')
 out.write('static const __code uint8_t assets[]={\n'+',\n'.join(','.join(map(str,assets[i:i+24])) for i in range(0,len(assets),24))+'};\n#endif\n')
print(letters)

