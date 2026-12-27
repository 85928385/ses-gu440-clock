const layoutIds=['portrait','clockScale','clockTurn','dateScale','dateTurn','dock'];
let objects=[],grab=null;
function resetObjects(){
 objects=[{x:null,y:null},{x:null,y:null}];grab=null;
 $('clockScale').max=$('dateScale').max=14;
 $('clockScale').value=8;$('dateScale').value=8;
 $('clockTurn').value=$('dateTurn').value=0;$('dock').value='top';
}
function orient(vertical){
 const w=vertical?104:212,h=vertical?212:104;
 if(face.width!==w){face.width=w;face.height=h}
 face.parentElement.classList.toggle('vertical',vertical);
 face.style.margin='auto';
}
function physical(x,y){return face.width===104?[y,103-x]:[x,y]}
function position(i){
 const o=objects[i],prefix=i?'date':'clock',rot=+$(prefix+'Turn').value;
 const range=$(prefix+'Scale'),sw=i?160:119,sh=i?15:40;
 range.max=Math.min(14,Math.floor((rot%2?face.height:face.width)*8/sw));
 const s=Math.min(+range.value,+range.max);range.value=s;
 $(prefix+'Size').textContent=(s*12.5)+'%';
 const a=Math.ceil(sw*s/8),b=Math.ceil(sh*s/8);
 o.w=rot%2?b:a;o.h=rot%2?a:b;o.s=s;o.r=rot;
 const mx=face.width-o.w,my=face.height-o.h;
 if(o.x===null)o.x=mx>>1;if(o.y===null)o.y=my>>1;
 o.x=Math.max(0,Math.min(mx,o.x));o.y=Math.max(0,Math.min(my,o.y));
 if(i&&$('dock').value!=='free'){o.x=mx>>1;o.y=$('dock').value==='bottom'?my:0}
 o.at=(x,y)=>[[o.x+x,o.y+y],[o.x+o.w-1-y,o.y+x],[o.x+o.w-1-x,o.y+o.h-1-y],[o.x+y,o.y+o.h-1-x]][rot];
 o.meta=[...physical(...o.at(0,0)),s+64*((rot+(face.width===104?3:0))%4)];
 return o;
}
function freeData(){
 const t=position(0),date=$('dock').value==='hide'?null:position(1);
 const [a,b]=[physical(...t.at(67*t.s>>3,0)),physical(...t.at(Math.ceil(119*t.s/8)-1,Math.ceil(40*t.s/8)-1))];
 return {t,date,extra:[...(date?date.meta:[0,0,0]),Math.min(a[0],b[0]),Math.max(a[0],b[0]),Math.min(a[1],b[1]),Math.max(a[1],b[1])],
 conflict:date&&t.x<date.x+date.w&&date.x<t.x+t.w&&t.y<date.y+date.h&&date.y<t.y+t.h};
}
function overlay(o,isDate,now,hh,mm,red){
 const tmp=document.createElement('canvas');tmp.width=212;tmp.height=40;
 const prev=c;c=tmp.getContext('2d');
 try{
  if(isDate)calendar(now,0);
  else{
   c.fillStyle=ink[+red];digit(0,0,Math.floor(hh/10));digit(28,0,hh%10);
   c.fillStyle=ink[0];c.fillRect(58,10,4,4);c.fillRect(58,26,4,4);digit(67,0,Math.floor(mm/10));digit(95,0,mm%10);
  }
 }finally{c=prev}
 const pixels=tmp.getContext('2d').getImageData(isDate?6:0,0,160,40).data;
 const s=o.s;
 for(let y=0;y<40;y++)for(let x=0;x<160;x++){
  const p=(160*y+x)*4;if(!pixels[p+3])continue;
  c.fillStyle=ink[+(pixels[p]>100)];
  const u=x*s>>3,v=y*s>>3;
  for(let i=u;i<Math.max(u+1,(x+1)*s>>3);i++)
   for(let j=v;j<Math.max(v+1,(y+1)*s>>3);j++)c.fillRect(...o.at(i,j),1,1);
 }
}
resetObjects();
$('portrait').oninput=()=>{for(const o of objects)o.x=o.y=null};
function canvasPoint(e){
 const b=face.getBoundingClientRect();
 return [(e.clientX-b.left)*face.width/b.width,(e.clientY-b.top)*face.height/b.height];
}
