const fs=require('fs'),path=require('path'),assert=require('assert');
const root=path.resolve(__dirname,'..');
const build=path.join(root,'build');
fs.mkdirSync(build,{recursive:true});
const {parts,message,unpackRecord}=new Function(fs.readFileSync(path.join(root,'web/codec.js'),'utf8')+';return {parts,message,unpackRecord}')();
for(let t=0;t<3;t++){
 let b=new Uint8Array(2756),r=b.slice();
 for(let i=0;i<b.length;i++){
  if(t==0){if(i%13===3)b[i]=7}
  if(t==1){b[i]=i;r[i]=~i}
  if(t==2){if(i%50<3)r[i]=i}
 }
 let a=parts(b,r,t*46,t*24,t?2:64,true);
 if(t==1)assert.equal(a.length,8);
 const records=a.map((body,index)=>{
  let p=message(index,body);assert(!unpackRecord(p).ack);p[5]|=128;assert(unpackRecord(p).ack);p[5]&=127;
  return Buffer.concat([Buffer.from([3,255,2,225,194,19,0,0,2,200]),Buffer.from('application/x-gu440'),p,Buffer.from([254])])
 });
 fs.writeFileSync(path.join(build,'case'+t),Buffer.concat([...records,b,r]));
}
