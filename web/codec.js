function crc(bytes){
 let c=65535;
 for(const b of bytes){c^=b<<8;for(let j=0;j<8;j++)c=((c<<1)^((c&32768)?4129:0))&65535}
 return c
}
function pack(a){
 const b=[];let i=0;
 function run(i){let k=1;while(k<128&&i+k<a.length&&a[i+k]===a[i])k++;return k}
 while(i<a.length){
   const k=run(i);
   if(k>=3){b.push(127+k,a[i]);i+=k}
   else{let j=i++;while(i<a.length&&i-j<128&&run(i)<3)i++;b.push(i-j-1,...a.slice(j,i))}
 }
 return b.length<a.length?b:a
}
function parts(black,red,x,y,dateY,hourRed,options=0,preloaded=false,extra=[]){
 if(black.length!==2756||red.length!==2756||![x,y,dateY].every(Number.isInteger)||(!(options&128)&&(x<0||x>93||y<0||y>64||y%8||!(dateY===255||dateY>=0&&dateY<=89&&(dateY+15<=y||dateY>=y+40)))))throw Error('日期与时间不能重叠或越界');
 const tag=preloaded && options&64?crc(sky.assets):0;
 const b=options&64?(preloaded?[tag>>8,tag&255]:sky.assets):pack(black),r=options&64?[1]:[...pack(red),...extra],bytes=[...b,...r],meta=[b.length>>8,b.length&255,r.length>>8,r.length&255,x,y,dateY,options|Number(hourRed)];
 const id=crc([...meta,...bytes]),chunks=[];
 for(let i=0;i<bytes.length;i+=690){
  const a=new Uint8Array(700);a.set([id>>8,id&255,...meta,...bytes.slice(i,i+690)]);chunks.push(a)
 }
 return chunks
}
function message(index,body,now=new Date(Date.now()+2000)){
 const a=new Uint8Array(712),v=new DataView(a.buffer);
 a.set([71,2,now.getHours(),now.getMinutes(),now.getSeconds(),index]);
 v.setUint32(6,Math.floor(now.getTime()/1000));a.set(body,10);
 v.setUint16(710,crc(a.subarray(0,710)));return a
}
function unpackRecord(data){
 if(!data||data.byteLength!==712)return null;
 const a=new Uint8Array(data.buffer,data.byteOffset,712).slice(),ack=!!(a[5]&128);
 a[5]&=127;
 if(a[0]!==71||a[1]!==2||crc(a.subarray(0,710))!==(a[710]*256+a[711]))return null;
 return {ack,index:a[5],body:a.slice(10)}
}
