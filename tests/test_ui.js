const fs=require('fs'),path=require('path');
const root=path.resolve(__dirname,'..');
const build=path.join(root,'build');
fs.mkdirSync(build,{recursive:true});
const test=`
<script>
(async()=>{
 try{
 let record,reader,writes=0;
 window.NDEFReader=class {
   constructor(){reader=this}
   scan(){}
   write(msg){writes++;record={mediaType:mime,data:new DataView(msg.records[0].data.buffer)}}
 };
 function ensure(ok,msg){if(!ok)throw Error(msg)}
 const tap=()=>reader.onreading({serialNumber:'a',message:{records:[record||{mediaType:mime}]}});
 $('save').click();fields[0][0].value='changed';await $('load').onclick();
 ensure(fields[0][0].value==='你好','draft');
 const output=[];window.Date=class extends Date{constructor(...args){if(!args.length)super(2026,11,26,15,48,0);else super(...args)}};
 for(let preset=0;preset<8;preset++){
   $('preset').selectedIndex=preset;defaults();draw();
   ensure(queue.length>0,'empty '+preset);ensure((queue[0][9]&62)===[0,0,0,2,32,6,8,16][preset],'flags '+preset);
   output.push({name:$('preset').selectedOptions[0].textContent,png:face.toDataURL(),packets:queue.map(a=>btoa(String.fromCharCode(...a)))});
   const n=queue.length;writes=0;record=null;
   await start(false);
   for(let i=0;i<n;i++){
     await tap();ensure(writes===i+1,'write '+i);
     if(i===n-1)break;
     await tap();ensure(writes===i+1,'no ack');
     record.data.setUint8(5,i+128);
   }
   ensure(!mode,'complete');
   await start(true);await tap();ensure(record.data.getUint8(5)===8,'sync');
   ensure(!mode,'sync complete');
 }
 document.body.dataset.output=btoa(unescape(encodeURIComponent(JSON.stringify(output))));
 $('preset').selectedIndex=0;defaults();draw();document.body.dataset.result='PASS-'+queue.length
 }catch(e){document.body.dataset.result='FAIL-'+e.message}
})();
</script>`;
fs.writeFileSync(path.join(build,'ui.html'),fs.readFileSync(path.join(root,'web/GU440.html'),'utf8').replace('</html>',test+'</html>'));
