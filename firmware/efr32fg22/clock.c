#include "board.h"
#define RFRTX023L
#define FAST_CLOCK
#define FAST_C2
#define CANVAS
#include "packet.h"
#include "rate.h"
static uint8_t frame[2756],note[NOTE_BYTES],token[6];
#define logbuf ((volatile uint8_t*)0x20007000)
#define host ((volatile uint32_t*)0x20007100)
#define RTC(n) R(0x48000000u+(n))
static volatile uint8_t hh,mm,ss,uptime;
static volatile uint16_t today;
static volatile uint32_t elapsed;
static volatile int32_t fraction;
static uint32_t baseline;
static volatile int16_t rate;
static uint8_t address,dirty,red,valid,shown,restore_face;

static void apply_rate(void){
    logbuf[22]=rate>>8;logbuf[23]=rate;
}
static void calibrate(uint32_t stamp){
    if(baseline && stamp>=baseline && stamp-baseline<21600)return;
    if(baseline && stamp>baseline)rate=estimate(rate,elapsed,stamp-baseline);
    elapsed=0;baseline=stamp;apply_rate();
}
static void set_time(uint8_t h,uint8_t m,uint8_t s){
    hh=h;mm=m;ss=s;valid=1;fraction=0;
}
static void tick(void){
    RTC(0x2014)=2;
    fraction+=554667;
    while(fraction>=554667+rate){
        fraction-=554667+rate;
        ++elapsed;++uptime;
        if(++ss==60){
            ss=0;
            if(++mm==60){
                mm=0;
                if(++hh==24){hh=0;if(today)++today;}
            }
        }
    }
    logbuf[30]=uptime;
}
static void nap(void){
    R(0xe000ed10)|=4;
    __asm volatile("dsb; wfi; isb":::"memory");
    R(0xe000ed10)&=~4u;
}
#include "ntag.h"
#ifdef PANEL_FS
#include "panel.h"
#else
#include "pdi.h"
#endif
#include "fast.h"
#ifdef JS_FAST
#ifdef PANEL_AUTO
#include "detect.h"
#endif
#include "js_fast.h"
#endif
#ifdef PANEL_TRIAL
#include "trial.h"
#endif
#ifdef DEMO5
#include "demo5.h"
#endif
extern uint32_t _load,_data,_edata,_bss,_end;
static void fault(void){
    logbuf[1]=0xee;host[4]=R(0xe000ed28);
    for(;;)__asm("wfi");
}
static void start_clock(void){
    R(0x40008064)|=BIT(30);
    if(RTC(4)&1){
        RTC(12)=2;
        while(RTC(40)||RTC(16)&1){}
        RTC(4)=0;
    }
    RTC(8)=0xf0;
    RTC(4)=1;
    RTC(0x2014)=2;
    RTC(24)=2;
    R(0xe000e100)=BIT(12);
    RTC(12)=1;
}
static void reset(void){
    uint32_t *src=&_load;
    for(uint32_t *p=&_data;p<&_edata;) *p++=*src++;
    for(uint32_t *p=&_bss;p<&_end;) *p++=0;
    for(int i=0;i<32;i++)logbuf[i]=0;
    logbuf[0]=0x32;logbuf[1]=1;
    init();init_panel();
    if(R(0xe000edf0)&1)R(0x40004074)|=1; // EM2 debug only when attached
    shown=255;
    host[0]=0;
    for(int i=0;i<1200 && !host[0];i++)delay(1);
    if(host[0]==0x32474652 && host[1]<86400 && host[2]<65536){
        unsigned v=host[1];today=host[2];host[0]=0;
        set_time(v/3600,v/60%60,v%60);
    }
    start_clock();
    poll_tag(1);
#ifdef PANEL_AUTO
    detect_panel();
    fast_disabled=!panel_kind;
#endif
#if !defined(JS_FAST) && !defined(PANEL_FS)
    fast_disabled=1;
#endif
    for(int i=16;i<20;i++)logbuf[i]=0;
    last_poll=uptime;
#ifdef PANEL_TRIAL
    trials();
#endif
    for(;;){
        service();
        logbuf[12]=slot>>8;
        __asm volatile("cpsid i":::"memory");
        uint8_t h=hh,m=mm;
        uint16_t day=today;
        __asm volatile("cpsie i":::"memory");
        check_day(day);
        if(picture_only() && shown!=255 && !dirty){shown=m;shown_hour=h;}
        if(month_mode()==8 && shown!=255 && shown_hour==h && !dirty)shown=m;
        if(dirty || shown==255 || (valid && (shown!=m || shown_hour!=h))){
            logbuf[1]=3;
            if(can_fast(h,m)){
#ifdef JS_FAST
                if(js_refresh(m))shown=m;
#else
                if(fast_refresh(m))shown=m;
#endif
                else{fast_disabled=1;dirty=1;}
            }else{
                dirty=0;
                render(h,m);
                logbuf[27]=temperature;
                refresh();
                if(!logbuf[15] && (logbuf[13]&2)){
                    shown=m;shown_hour=h;full_day=day;
#ifdef DEMO5
                    static uint8_t once;
                    if(valid && !once && !dirty && month_mode()!=8){
                        once=1;
                        uint8_t begin=uptime;
                        while((uint8_t)(uptime-begin)<4){nap();service();}
                        if(!dirty){
                            logbuf[1]=5;
                            logbuf[29]=(m+1)%60;
                            pdi_delta(logbuf[29]);
                            logbuf[1]=6;
                            begin=uptime;
                            while(!dirty && (uint8_t)(uptime-begin)<60){nap();service();}
                            dirty=1;
                        }
                    }
#endif
                }else{
                    shown=255;
                    uint8_t t=uptime;
                    while((uint8_t)(uptime-t)<60){nap();service();}
                }
            }
        }
        logbuf[1]=4;
        nap();
    }
}
__attribute__((section(".vectors"),used))
static void (*const vectors[80])(void)={
    [0]=(void (*)(void))0x20007000,[1]=reset,[2 ... 27]=fault,[28]=tick,[29 ... 79]=fault
};
