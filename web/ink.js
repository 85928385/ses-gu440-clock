// Four samples per axis. Keep subpixel ink and highlights before reducing to three inks.
function renderInk(src, brightness, red, detail, shade) {
 const w=src.width/4,h=src.height/4,n=w*h,p=src.data;
 const out=new ImageData(w,h),dst=out.data;
 const mid=new Float32Array(n),lo=new Float32Array(n),hi=new Float32Array(n);
 const cool=new Float32Array(n),accent=new Float32Array(n);
 const unit=x=>Math.max(0,Math.min(1,x));
 let total=0;
 for(let y=0,i=0;y<h;y++)for(let x=0;x<w;x++,i++){
  let sum=0,min=255,max=0,r=0,g=0,b=0;
  for(let dy=0;dy<4;dy++){
   let j=((4*y+dy)*src.width+4*x)*4;
   for(let dx=0;dx<4;dx++,j+=4){
    const v=.299*p[j]+.587*p[j+1]+.114*p[j+2];
    sum+=v;min=Math.min(min,v);max=Math.max(max,v);
    r+=p[j];g+=p[j+1];b+=p[j+2];
   }
  }
  total+=mid[i]=sum/16;lo[i]=min;hi[i]=max;
  r/=16;g/=16;b/=16;
  // Discount warm peach tones. Keep cool pink when red is close to blue.
  // Blue and cyan locks often have almost the same luminance as skin.
  cool[i]=unit((b-r-6)/48)*unit((g-r+20)/50);
  const chroma=Math.min(r-g-1.5*Math.max(0,g-b),r-b+40)-Math.max(0,g-135)*.38;
  accent[i]=unit(red*5)*unit((r-68)/68)*unit((chroma-54+red*58)/(114-65*red));
 }
 // Local exposure separates overlapping locks of dark hair without lifting pupils.
 const stride=w+1,area=new Float32Array(stride*(h+1));
 for(let y=0;y<h;y++){
  let row=0;
  for(let x=0;x<w;x++){
   row+=mid[y*w+x];
   area[(y+1)*stride+x+1]=area[y*stride+x+1]+row;
  }
 }
 const lift=Math.max(-10,Math.min(26,(146-total/n)*.35));
 const palette=[[255,255,255],[20,20,20],[189,32,29]];
 const mat=[0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5];
 for(let y=0,i=0;y<h;y++)for(let x=0;x<w;x++,i++){
  const m=mid[i],l=x?mid[i-1]:m,r=x<w-1?mid[i+1]:m;
  const u=y?mid[i-w]:m,d=y<h-1?mid[i+w]:m;
  // Opposing neighbours distinguish a thin stroke from a flat colour boundary.
  const dark=Math.max(0,Math.min(l,r)-m,Math.min(u,d)-m);
  const light=Math.max(0,m-Math.max(l,r),m-Math.max(u,d));
  const contrast=m-(l+r+u+d)*.25;
  const edge=detail*(contrast*.8+light*.85-dark*1.05
    +Math.min(1,light/22)*(hi[i]-m)*.65-Math.min(1,dark/22)*(m-lo[i])*.84);
  const x0=Math.max(0,x-5),x1=Math.min(w,x+6),y0=Math.max(0,y-5),y1=Math.min(h,y+6);
  const avg=(area[y1*stride+x1]-area[y0*stride+x1]-area[y1*stride+x0]+area[y0*stride+x0])/((x1-x0)*(y1-y0));
  const shadow=unit((140-avg)/70)*unit((m-24)/35)*unit((136-m)/52);
  const tone=m+edge+brightness+lift*unit((255-m)/90)*unit(m/50)*.6
    -cool[i]*unit((m-118)/48)*unit((240-m)/46)*28
    -detail*Math.min(32,Math.max(0,dark-5)*1.4)*unit((avg-128)/60)
    +shadow*(20+detail*Math.max(-15,Math.min(25,m-avg)+2*Math.min(16,light)));

  const threshold=(mat[(y&3)*4+(x&3)]+.5)/16;
  const width=shade*178;
  const black=tone<126+(threshold-.5)*width;
  const color=accent[i]*unit((edge+100)/80)*unit((250-tone)/72);
  const k=color>1-threshold&&tone>45?2:black?1:0;
  dst[4*i]=palette[k][0];dst[4*i+1]=palette[k][1];dst[4*i+2]=palette[k][2];dst[4*i+3]=255;
 }
 return out;
}
