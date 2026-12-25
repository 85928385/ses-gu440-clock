from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import json,datetime
root=Path(__file__).resolve().parent.parent
rows=[list(map(int,s.split())) for s in (root/"build/lunar.txt").read_text().splitlines()]
for (a,b,c),(d,e,f) in zip(rows,rows[1:]):
 assert d-a in (29,30) and e==(b if f else b%12+1),(a,b,c,d,e,f)
base=rows[0][0]
# Store each lunation in one byte. Bits 0..3 month, 4 leap, 5 long.
months=[m+16*l+32*int(i+1<len(rows) and rows[i+1][0]-d==30) for i,(d,m,l) in enumerate(rows)]
alphabet='日一二三四五六七八九十正冬腊闰月初廿第周年星期甲乙丙丁戊己庚辛壬癸子丑寅卯辰巳午未申酉戌亥鼠牛虎兔龙蛇马羊猴鸡狗猪'
font=ImageFont.truetype(str(root.parent/'font-lab/fusion-pixel-12px-monospaced-zh_hans.ttf'),12,layout_engine=ImageFont.Layout.BASIC)
glyphs=[]
for ch in alphabet:
 im=Image.new('1',(16,12))
 ImageDraw.Draw(im).text((0,0),ch,font=font,fill=1)
 glyphs.extend(int.from_bytes(im.tobytes()[i:i+2],'big') for i in range(0,24,2))
def pack(name,typ,x):
 return 'static const __code '+typ+' '+name+'[]={\n'+',\n'.join(','.join(map(str,x[i:i+16])) for i in range(0,len(x),16))+'};\n'
(root/'firmware/cc2510/lunar.h').write_text('#define LUNAR_START '+str(base)+'u\n'+pack('lunations','uint8_t',months)+pack('side_font','uint16_t',glyphs),encoding='ascii')
(root/'web/lunar.js').write_text('const lunarBase='+str(base)+',lunations='+json.dumps(months)+',sideChars='+json.dumps(alphabet)+';\n',encoding='ascii')
for d,m,l in rows:
 if 20770<d<20900:print(datetime.date(1970,1,1)+datetime.timedelta(days=d),m,l)
print(len(months),list(enumerate(alphabet)))
