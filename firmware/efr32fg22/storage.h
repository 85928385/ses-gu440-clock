// Translate the common canvas addresses into the final two 8 KiB MSC pages.
// Accumulate unaligned fragments in SRAM. Program each word exactly once,
// publishing the commit marker last. A reset discards incomplete uploads.
#define MSC(o) R(0x40030000u+(o))
static uint32_t staging[2048];
static uint16_t pending,cursor;
static uint8_t nor_open(void){return 1;}
static void nor_sleep(void){}
static void nor_end(void){}
static void nor_begin(uint16_t a){cursor=a;}
static uint8_t nor_get(void){
    unsigned a=cursor++;
    if(pending && (a&0xe000)==pending)return ((uint8_t*)staging)[a&8191];
    return *(volatile uint8_t *)(0x38000u+a);
}
static int nor_blank(uint16_t a){
    for(unsigned i=0;i<4096;i++)if(*(volatile uint8_t *)(0x38000u+a+i)!=255)return 0;
    return 1;
}
static int nor_reset(uint16_t a){
    if((a!=SLOT_A && a!=SLOT_B)||a==slot)return 0;
    pending=0;
    nor_begin(a);
    if(!(nor_get()=='G' && nor_get()=='C' && nor_get()==2)
      && (!nor_blank(a)||!nor_blank(a+4096)))return 0;
    for(unsigned i=0;i<2048;i++)staging[i]=~0u;
    pending=a;
    return 1;
}
static int idle(void){
    for(unsigned i=0;i<1000000;i++){
        unsigned s=MSC(0x1c);
        if(s&0x10046)return 0;
        if(!(s&0x21))return 1;
    }
    return 0;
}
__attribute__((section(".ramfunc"),noinline))
static int program(unsigned a,unsigned w){
    if(w==~0u)return R(a)==w;
    __asm volatile("cpsid i":::"memory");
    MSC(0x14)=a;MSC(0x18)=w;MSC(0x10)=4;
    __asm volatile("dsb; cpsie i":::"memory");
    return idle() && idle() && R(a)==w;
}
static int commit(void){
    unsigned base=0x38000u+pending;
    pending=0;
    if(base!=0x3c000 && base!=0x3e000)return 0;
    R(0x40008068)|=BIT(17);
    MSC(0x3c)=0x1b71;
    MSC(12)|=1;
    int ok=1;
    if(!nor_blank(base-0x38000) || !nor_blank(base-0x38000+4096)){
        MSC(0x14)=base;MSC(16)=2;ok=idle() && idle();
    }
    for(unsigned i=0;ok && i<2048;i++)
        if(i!=8)ok=program(base+i*4,staging[i]);
    if(ok)ok=program(base+32,staging[8]);
    MSC(12)&=~1u;MSC(0x3c)=0;
    return ok;
}
static int nor_write(uint16_t a,const uint8_t *p,uint16_t n){
    if(!pending || pending==slot || a<pending || a+n>pending+8192)return 0;
    for(unsigned i=0;i<n;i++)((uint8_t*)staging)[a-pending+i]=p[i];
    return a!=pending+32 || commit();
}
