// SES GU440 2.2. Pin assignments and panel sequence based on
// andrei-tatar/imagotag-hack (GL120), 104 x 212 panel variant.
#include <stdint.h>
#include <cc2510fx.h>
#include "packet.h"
#include "rate.h"
#define SDA P0_4
#define SCL P0_6
#define CS P0_1
#define DC P1_2
#define BUSY P1_3
#define RST P2_0
#define POWER_N P0_0
#define TAG P1_0
static __xdata uint8_t frame[2756],note[NOTE_BYTES];
static volatile __xdata __at(0xfe60) uint8_t host[7];
static volatile __xdata __at(0xfe80) uint8_t logbuf[32];
static volatile __xdata __at(0xf000) uint8_t host_day[4];
#ifdef CANVAS
static uint8_t restore_face;
#endif
static volatile uint16_t today;
static uint8_t token[6];
static volatile uint8_t hh,mm,ss,uptime;
static volatile uint32_t elapsed;
static uint32_t baseline;
static int16_t rate;
static volatile uint16_t period=34666;
static volatile uint8_t fraction=32,phase;
static uint8_t address,dirty,red,valid,shown=255;
static void edge(void) { uint8_t a=WORTIME0; while(WORTIME0==a){} }
static void oscillator(void) {
    SLEEP &= ~4;
    CLKCON=0x80;
    while(!(SLEEP&0x40) || (CLKCON&0x47)) {}
    SLEEP|=4;
    T3CTL=0xf4;
}
static void delay(uint16_t ms) {
    while(ms--) {
        uint8_t a=T3CNT;
        while((uint8_t)(T3CNT-a)<204) {}
    }
}
void tick(void) __interrupt(ST_VECTOR) {
    SLEEP &= ~3;
    WORIRQ=0x10;
    STIF=0;
    ++elapsed;
    phase+=fraction;
    edge();
    if(phase>=48) {
        phase-=48;
        WOREVT1=(period+1)>>8; WOREVT0=period+1;
    } else {
        WOREVT1=period>>8; WOREVT0=period;
    }
    ++uptime; logbuf[30]=uptime;
    if(++ss==60) {
        ss=0;
        if(++mm==60) { mm=0; if(++hh==24) { hh=0; if(today) ++today; } }
    }
    logbuf[3]=hh; logbuf[4]=mm; logbuf[5]=ss;
}
static void set_time(uint8_t h,uint8_t m,uint8_t s) {
    EA=0;
    hh=h; mm=m; ss=s; valid=1;
    // Once running, short resyncs adjust displayed time without discarding
    // part of a tick from the drift measurement.
    if(baseline && elapsed && STIE) { EA=1; return; }
    WORCTL=4; edge(); edge();
    phase=0;
    WOREVT1=period>>8; WOREVT0=period; // nominal 34666 + 32/48 ticks
    WORIRQ=0x10; STIF=0; STIE=1; EA=1;
}
static void nap(void) {
    edge();
#if defined(JS0C1_FULL) || defined(JS0C1_WAVE) || defined(PANEL_AUTO)
    // JS0C1 diagnostic profile: idle only, including between updates.
    SLEEP&=~3;
    PCON|=1;
#else
    SLEEP=(SLEEP&~3)|1;
    NOP(); NOP(); NOP();
    if(SLEEP&3) PCON|=1;
#endif
    oscillator();
}
static void apply_rate(void) {
    // 48 units per tick, nominal period = (26 MHz / 750) * 48.
    uint32_t units=1664000L+3L*rate;
    EA=0;
    period=units/48; fraction=units%48;
    EA=1;
    logbuf[22]=rate>>8; logbuf[23]=rate;
}
static void calibrate(uint32_t stamp) {
    uint32_t age;
    EA=0; age=elapsed; EA=1;
    if(baseline && stamp>=baseline && stamp-baseline<21600UL) return;
    if(baseline && stamp>baseline) rate=estimate(rate,age,stamp-baseline);
    apply_rate();
    EA=0; elapsed=0; EA=1;
    baseline=stamp;
}
#include "ntag.h"
#ifdef JS_FAST
#include "../efr32fg22/pdi.h"
#ifdef PANEL_AUTO
#include "detect.h"
#endif
#include "../efr32fg22/js_fast.h"
#define fast_refresh js_refresh
#else
#include "panel.h"
#endif
#ifdef FAST_CLOCK
#include "fast.h"
#endif
#ifdef PREPARE_GU440
#include "prepare.h"
#endif

void main(void) {
    uint8_t i;
    EA=0;
    P0=3; P1=0x10; P2=0;
    P0DIR=0x2b; P1DIR=0x15; P2DIR|=7;
    for(i=0;i<32;i++) logbuf[i]=0;
    logbuf[0]=0x47; logbuf[1]=1;
    oscillator();
    delay(8);
    if(host[0]=='G' && host[1]=='U' && host[2]=='4' && host[3]=='4' &&
       host[4]<24 && host[5]<60 && host[6]<60) {
#ifdef CANVAS
        restore_face=host_day[0]=='G' && host_day[1]=='F';
        if(restore_face) host_day[1]='D';
#endif
        if(host_day[0]==0x47 && host_day[1]==0x44) today=((uint16_t)host_day[2]<<8)|host_day[3];
        host_day[0]=0;
        set_time(host[4],host[5],host[6]);
        host[0]=0;
    } else {
        set_time(0,0,0);
        valid=0;
    }
    logbuf[1]=2;
#ifdef PREPARE_GU440
    prepare();
#endif
#ifdef CALIBRATION
    if(valid) {
        TAG=1; delay(4); discover(); probe_flash(); TAG=0;
        logbuf[6]=1;
        logbuf[1]=3;
        render(0,0);
        refresh();
        logbuf[1]=4;
    }
    for(;;) nap();
#else
#ifdef CLOCK_TEST
    // Replay a phone record on the actual 8051 without altering tag EEPROM.
    // Simulate 86410 local ticks vs 86400 reference seconds.
    EA=0;
    baseline=(((uint32_t)fixture[35]<<24)|((uint32_t)fixture[36]<<16)|
              ((uint16_t)fixture[37]<<8)|fixture[38])-86400UL;
    elapsed=86410UL;
    poll_tag(0);
    logbuf[24]=note[0]; logbuf[25]=note[699]; logbuf[26]=red;
    logbuf[27]=period>>8; logbuf[28]=period; logbuf[29]=fraction;
    if(!valid) EA=1;
#else
    poll_tag(1);
#ifdef PANEL_AUTO
    detect_panel();
    fast_disabled=!panel_kind;
#endif
#endif
#ifdef FLASH_SCAN
    {
        uint8_t sector;
        uint16_t j;
        TAG=1; delay(5);
        P1_4=0; flash_spi_byte(0xab); P1_4=1; delay(2);
        P1_4=0; flash_spi_byte(5); logbuf[12]=flash_spi_byte(0); P1_4=1;
        P1_4=0; flash_spi_byte(3);
        flash_spi_byte(0); flash_spi_byte(0); flash_spi_byte(0);
        logbuf[8]=logbuf[9]=logbuf[10]=logbuf[11]=0;
        for(sector=0;sector<32;sector++) {
            for(j=0;j<4096;j++) {
                uint8_t v=flash_spi_byte(0);
                if(!sector && j<8) logbuf[16+j]=v;
                if(v!=255) logbuf[8+sector/8]|=1u<<(sector%8);
            }
        }
        P1_4=1; P1_4=0; flash_spi_byte(0xb9); P1_4=1; TAG=0;
        logbuf[1]=0x53;
        for(;;) nap();
    }
#endif
    last_poll=uptime;
#ifdef FAST_CLOCK
    // Experimental telemetry replaces the NTAG CC copy after discovery.
    logbuf[16]=logbuf[17]=logbuf[18]=logbuf[19]=0;
#endif
#ifdef WINDOW_TEST
    // Only run once on host sync. Return to the live clock automatically.
    if(valid) {
        uint8_t start;
        logbuf[1]=0x51;
        render(hh,11);
        refresh();
        logbuf[1]=0x52;
        start=uptime;
        while((uint8_t)(uptime-start)<20) { nap(); service(); }
    }
#endif
    for(;;) {
        service();
#ifdef FAST_CLOCK
        {
            uint8_t h,m;
#ifdef CANVAS
            uint16_t day;
            EA=0; h=hh; m=mm; day=today; EA=1;
            check_day(day);
            if(picture_only() && shown!=255 && !dirty){shown=m;shown_hour=h;}
#else
            EA=0; h=hh; m=mm; EA=1;
#endif
#ifdef CANVAS
            if(month_mode()==8 && shown!=255 && shown_hour==h && !dirty) shown=m;
#endif
            if(dirty || shown==255 || (valid && (shown!=m || shown_hour!=h))) {
                logbuf[1]=3;
                if(can_fast(h,m)) {
                    if(fast_refresh(m)) shown=m;
                    else { fast_disabled=1; dirty=1; }
                } else {
                    dirty=0;
                    render(h,m);
                    refresh();
                    if(!logbuf[15] && (logbuf[13]&2)) {
                        shown=m; shown_hour=h;
#ifdef CANVAS
                        full_day=day;
#endif
                    } else {
                        uint8_t start=uptime;
                        shown=255;
                        while((uint8_t)(uptime-start)<60) { nap(); service(); }
                    }
                }
            }
        }
#else
        if(dirty || (valid && shown!=mm) || shown==255) {
            uint8_t h;
            EA=0; shown=mm; h=hh; EA=1;
            dirty=0;
            logbuf[1]=3;
            render(h,shown);
            refresh();
        }
#endif
        logbuf[1]=4;
        nap();
    }
#endif
}
