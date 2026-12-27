#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define MOCK_NOR
#define CANVAS
#define FAST_CLOCK
#define FAST_C2
#include "packet.h"
static uint8_t nor[131072],frame[2756],note[700],TAG,valid=1,red,seen_packet;
static uint16_t addr,today=20812;
static void delay(int ms){(void)ms;}
static int nor_open(void){return 1;}
static void nor_sleep(void){}
static void nor_begin(uint16_t a){addr=a;}
static void nor_end(void){}
static uint8_t nor_get(void){return nor[addr++];}
static int nor_write(uint16_t a,const uint8_t *p,uint16_t n){
    assert(a>=0x4000 && a+n<=0x8000);
    while(n--){assert((nor[a]&*p)==*p);nor[a++]&=*p++;}
    return 1;
}
static int nor_reset(uint16_t a){assert(a==0x4000||a==0x6000);memset(nor+a,255,8192);return 1;}
#include "canvas.h"
#include "render.h"
static uint8_t dirty,shown,logbuf[32],CS,DC,POWER_N,RST,P0_3;
static uint8_t reg,win[7],bank[2][2756];
static unsigned pos;
static void cmd(uint8_t v){reg=v;pos=0;}
static void spi(uint8_t v){
    if(reg==0x90)win[pos++]=v;
    if(reg==0x10||reg==0x13)bank[reg==0x13][pos++]=v;
}
static int wait_ready(int s){return s!=0;}
#define BUSY 1
#include "fast.h"
static void test(int t){
    char name[]="build/case0";
    name[10]+=t;
    FILE *f=fopen(name,"rb");assert(f);
    uint8_t buf[800],expected[2756],old[2756],bg[2756];
    int prev=slot,res=0;
    for(int i=0;res!=2 && i<8;i++){
        assert(fread(buf,1,742,f)==742);
        assert(parse(buf)==29);
        if(i==0)assert(!stage_part(7,buf+39));
        res=stage_part(i,buf+39);assert(res);
        assert(stage_part(i,buf+39)==res);
        mount_canvas();
        assert((prev==slot)==(res==1));
    }
    assert(res==2 && custom);
    for(int r=0;r<2;r++){
        assert(fread(expected,1,2756,f)==2756);
        assert(canvas_plane(r) && !memcmp(frame,expected,2756));
    }
    assert(fgetc(f)==EOF);fclose(f);
    shown_hour=19;
    for(shown=0;shown<59;shown++){
        assert(can_fast(19,shown+1));
        render(19,shown);memcpy(old,frame,2756);
        fast_refresh(shown+1);
        unsigned top=active[11]==64?56:active[11];
        assert(win[0]==56-top && win[1]==103-top && win[3]==active[10]+67 && win[5]==active[10]+118);
        render(19,shown+1);
        for(int i=0;i<2756;i++)assert((old[i]^frame[i])==(bank[0][i]^bank[1][i]));
        render_red();memcpy(bg,frame,2756);
        for(int i=0;i<2756;i++)assert(!(bg[i]&(bank[0][i]^bank[1][i])));
    }
}
static void web_test(int index, int hour,int minute,int day){
    char filename[32];snprintf(filename,sizeof filename,"build/web%d",index);
    FILE *in=fopen(filename,"rb");assert(in);
    uint8_t p[700],part=0,result=0,mask[2756];
    while(fread(p,1,700,in)==700){
        result=stage_part(part++,p);assert(result);
    }
    fclose(in);
    assert(result==2); mount_canvas();assert(custom && matches(active,p));
    if(index>=8 && index<=11){
        static const int dates[]={19763,19777,19884,19945,19983,20007,19740,19762,20116};
        for(int i=0;i<9;i++){
            today=dates[i];render(23,59);assert(festival==(i==8?14:i*2));
            memcpy(mask,frame,sizeof frame);render_red();
            for(int k=0;k<2756;k++)assert(!(mask[k]&frame[k]));
        }
        assert(term_day(24,2)==34); // Feb 4, 2024
        for(int date=10957;date<=47481;date+=31){
            today=date;temperature=-20;render(0,0);memcpy(mask,frame,sizeof frame);render_red();
            for(int k=0;k<2756;k++)assert(!(mask[k]&frame[k]));
        }
    }
    today=day; temperature=-128;
    render(hour,minute);memcpy(mask,frame,sizeof frame);
    render_red();
    char target[32];snprintf(target,sizeof target,"build/pix%d",index);
    FILE *out=fopen(target,"wb");assert(out);
    for(int y=0;y<104;y++)for(int x=0;x<212;x++){
        int k=x*13+12-(y>>3),bit=1<<(y&7);
        fputc((mask[k]&bit?1:0)+(frame[k]&bit?2:0),out);
    }
    fclose(out);
    if(index>=8 && index<=11){
        uint8_t saved[2756];
        memcpy(saved,frame,2756);
        snprintf(filename,sizeof filename,"build/cache%d",index);
        in=fopen(filename,"rb");assert(in && fread(p,1,700,in)==700);fclose(in);
        memset(nor+SKY_CACHE,255,SKY_BYTES);
        assert(!stage_part(0,p));
        memcpy(nor+SKY_CACHE,nor+slot+DATA_START,SKY_BYTES);
        assert(stage_part(0,p)==2);
        mount_canvas();assert(matches(active,p));
        render(hour,minute);assert(!memcmp(mask,frame,2756));
        render_red();assert(!memcmp(saved,frame,2756));
    }
    if(picture_only()){
        render(0,0);assert(!memcmp(mask,frame,2756));
    }else if(month_mode()!=8){
        for(shown=0;shown<59;shown++){
            render(hour,shown);memcpy(mask,frame,sizeof frame);
            fast_refresh(shown+1);
            render(hour,shown+1);
            for(int i=0;i<2756;i++){
                assert((mask[i]^frame[i])==(bank[0][i]^bank[1][i]));
                if(mask[i]!=frame[i]){
                    assert(i/13>=win[3] && i/13<=win[5]);
                    assert((i%13)*8>=win[0] && (i%13)*8<=win[1]);
                }
            }
        }
    }
}
int main(int argc,char **argv){
    memset(nor,255,sizeof nor);mount_canvas();assert(!slot);
    assert(lunar_cycle(20813,0)==42);
    assert(lunar_cycle(20854,0)==42);
    assert(lunar_cycle(20855,0)==43);
    full_day=20813;shown_hour=0;shown=0;dirty=0;
    check_day(20814);assert(dirty && !can_fast(0,1));
    dirty=0;check_day(20814);assert(dirty); // failed refresh must retry
    full_day=20814;dirty=0;
    check_day(20814);assert(!dirty && can_fast(0,1));
    shown_hour=23;shown=59;check_day(20815);
    assert(dirty && !can_fast(0,0));
    full_day=20815;dirty=0;shown_hour=0;shown=0;
    check_day(20815);assert(!dirty);
    assert(iso_week(20813)==52);
    assert(iso_week(20819)==53);
    assert(iso_week(20822)==1);
    if(argc==4){
        for(int i=0;i<27;i++)web_test(i,atoi(argv[1]),atoi(argv[2]),atoi(argv[3]));
        return 0;
    }
    test(0);test(1);test(2);
    active[12]=0;
    for(int mode=0;mode<=16;mode+=8) {
        active[13]=mode|7;
        for(int dt=20000;dt<20400;dt++){
            today=dt;render(0,59);render_red();assert(display_hour==12);
        }
    }
    nor[slot+256]^=1;mount_canvas();assert(slot==SLOT_B);
    puts("canvas NDEF, NOR staging/retry, rollback and minute masks passed");
}
