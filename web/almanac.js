 const rows=[7,5,5,5,7,2,6,2,2,7,7,1,7,4,7,7,1,7,1,7,5,5,7,1,1,7,4,7,1,7,7,4,7,5,7,7,1,1,1,1,7,5,7,5,7,7,5,7,1,7];
 function tiny(n,x,y){for(let j=0;j<5;j++)for(let i=0;i<3;i++)if(rows[n*5+j]&(4>>i))c.fillRect(x+i*2,y+j*2,2,2)}

 function small(id,x,y,inv=false){
  const off=glyphIndex((sideChars+skyChars).codePointAt(id))*24;
  for(let j=0;j<12;j++){
   const mask=pixels12.charCodeAt(off+2*j)*256+pixels12.charCodeAt(off+2*j+1);
   for(let k=0;k<12;k++)if(!!(mask&(32768>>k))!==inv)c.fillRect(x+k,y+j,1,1)
  }
 }
 function label(text,x,y){
  for(const ch of text){
   if(ch===' '){x+=4;continue}
   let id='0123456789年月日星期一二三四五六'.indexOf(ch),w=id<10?9:14;
   for(let j=0;j<15;j++)for(let k=0;k<w;k++)if(font[id*15+j]&(8192>>k))c.fillRect(x+k,y+j,1,1);
   x+=w
  }
 }

function almanac(now,preset){
 const year=now.getFullYear(),y=year-2000,hour=now.getHours(),compact=preset>=10,seasons=preset%2;
 const day=Date.UTC(year,now.getMonth(),now.getDate())/86400000,d=day-Date.UTC(year,0,1)/86400000;
 const pack=(off,i)=>sky.assets[off+(i>>2)]>>(2*(i&3))&3;
 const term=(i)=>sky.termBase[i%24]+pack(0,y*24+i);
 const pair=(n,x,y)=>{tiny(Math.floor(n/10),x,y);tiny(n%10,x+8,y)};
 const bar=(...args)=>c.fillRect(...args);
 if(y<0||y>=100)return;
 if(compact)monthGrid(now,true,true);else calendar(now,0);
 let t=0,cycle=15,idx=0,l=day-lunarBase;
 while(t<24&&term(t)<=d)t++;
 for(;idx<lunations.length;idx++){
  const v=lunations[idx];
  if((v&31)===1)cycle=(cycle+1)%60;
  if(l<29+(v>>5))break;
  l-=29+(v>>5);
 }
 const v=lunations[idx],m=v&15,ld=l+1,leap=v&16;
 const fest=leap?-1:[101,115,505,707,815,909,1208,1229+(v>>5)].indexOf(m*100+ld);
 c.fillStyle=ink[0];
 {
  const x=compact?150:leap?6:0,b=compact?65:66;
  if(leap)small(14,x,b);
  small(m===1?11:m===11?12:m===12?13:m,x+12,b);small(15,x+24,b);
  small(ld<=10?16:ld===20?2:ld===30?3:ld<20?10:17,x+36,b);small(ld%10||10,x+48,b);
 }
 if(!compact||!seasons){
  const a=pack(sky.moonOffset,idx),span=24*(29+(v>>5))+6*(pack(sky.moonOffset,idx+1)-a);
  const q=Math.round(((24*l+hour-6*a-3+span)%span)*120/span);
  const pct=sky.light[Math.min(q,120-q)],phase=q<5||q>=116?0:q<26?1:q<35?2:q<56?3:q<65?4:q<86?5:q<95?6:7;
  let x=compact?181:171;
  if(!compact){
   bar(137,18,22,12);small(15,159,18,true);small(112,171,18,true);bar(183,18,23,12);
   const th=day+3-(day+3)%7,jan=Date.UTC(new Date(th*86400000).getUTCFullYear(),0,1)/86400000;
   small(18,148,66);pair(1+Math.floor((th-jan)/7),163,67);small(19,180,66);
  }
  const n=[0,4,7].includes(phase)?2:3;
  for(let i=0;i<n;i++)small(sky.moonChars[3*phase+i],x-6*n+12*i,34);
  if(pct===100)tiny(1,x-18,50);else x-=4;
  pair(pct%100,x-10,50);bar(x+7,50,3,3);bar(x+13,57,3,3);
  for(let i=0;i<8;i++)bar(x+15-i,51+i,1,1);
 }
 if(compact)label(year+'年',158,17);
 c.fillStyle=ink[1];bar(compact?152:6,81,compact?58:200,1);
 if(fest>=0){
  const x=compact?169:88,b=compact?86:66;
  small(sky.festChars[2*fest],x,b);small(sky.festChars[2*fest+1],x+12,b);
 }else if(compact){
  const th=day+3-(day+3)%7,jan=Date.UTC(new Date(th*86400000).getUTCFullYear(),0,1)/86400000;
  small(18,158,87);pair(1+Math.floor((th-jan)/7),173,88);small(19,190,87);
 }else{
  c.fillStyle=ink[0];[23+cycle%10,33+cycle%12,45+cycle%12,20].forEach((id,i)=>small(id,76+12*i,66));
 }
 if(seasons){
  const current=t&&term(t-1)===d,n=y%4?365:366;
  if(current)t--;
  const delta=term(t)+(t===24?n:0)-d;
  c.fillStyle=ink[1];
  small(sky.termChars[2*(t%24)],compact?169:current?35:21,compact?35:86);
  small(sky.termChars[2*(t%24)+1],compact?181:current?47:33,compact?35:86);
  if(!compact)bar(89,90,Math.floor(116*(d+1)/n),5);
  c.fillStyle=ink[0];
  if(compact){

   if(current){small(60,169,50);small(0,181,50)}
   else{small(58,158,50);pair(delta,174,51);small(59,192,50)}
  }else{
   small(current?60:58,6,86);
   if(current)small(0,18,86);else{pair(delta,49,87);small(59,66,86)}
   bar(89,87,116,1);bar(89,97,116,1);
  }
 }else if(!compact){
  function pillar(x,id,a,b){
   c.fillStyle=ink[1];bar(x,86,1,12);small(id,x+1,86,true);bar(x+13,86,1,12);
   c.fillStyle=ink[0];small(23+a%10,x+17,86);small(33+b%12,x+29,86);
  }
  const yr=(y+16-(t<3))%60,mo=(Math.floor((t+1)/2)+10)%12,dy=(day+17)%60,h=Math.floor((hour+1)/2)%12;
  pillar(6,20,yr,yr);pillar(59,15,yr%5*2+2+mo,mo+2);pillar(112,0,dy,dy);pillar(165,57,dy%5*2+h,h);
 }
}
const posterLines=[
 ['AGENDA  01','设计评审','会议室 A','16:00  产品讨论','17:30  复盘'],
 ['FOCUS','深度工作','请勿打扰','只做一件事','NO 07'],
 ['SHA > KIX','大阪','GATE  12','登机 16:20','座位 08A'],
 ['迟','早','慢慢来，比较快','日常练习','NO.  026']
];
function poster(ctx,p){
 function box(col,...a){ctx.fillStyle=col;ctx.fillRect(...a)}
 function line(i,x,y,w,size=12,invert=false){
  const [f,s]=fields[i],color=ink[s.selectedIndex];
  if(invert)box(color,x-w/2,y-size/2-2,w,size+4);
  ctx.fillStyle=invert?'white':color;pixelText(ctx,f.value,x,y,w,size);
 }
 const [black,red]=ink;
 if(p===12){
  box(black,6,17,200,2);box(black,132,18,2,51);
  line(0,170,27,72,12,true);line(1,170,45,72,16);line(2,170,61,72);
  box(red,6,69,200,4);box(black,117,77,1,21);
  line(3,61,88,108);line(4,162,88,84);
 }else if(p===13){
  box(black,5,18,73,82);line(0,41,32,68,16,true);line(1,41,55,68,16,true);
  line(2,41,84,68,12,true);box('white',13,69,57,1);
  box(red,85,70,121,3);line(3,127,87,82,16);line(4,189,87,34,12,true);
 }else if(p===14){
  box(black,4,17,204,1);box(black,4,100,204,1);
  for(let y=18;y<100;y+=6)box(black,132,y,1,3);
  line(0,171,28,68,12,true);line(1,171,50,68,16);line(2,171,67,68);
  line(3,39,84,68);line(4,101,84,58);
  for(let i=0;i<65;i++)if(0x4b39>>(i%15)&1)box(black,139+i,79,1,16);
 }else{
  line(0,22,44,28,16,true);line(1,189,44,28,16,true);
  line(2,106,78,196,16);line(3,36,96,68);line(4,176,96,68);
  box(red,70,95,72,2);
 }
}
