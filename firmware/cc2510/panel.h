#ifdef CALIBRATION
static void quadrant(uint8_t plane) {
    uint8_t x,y;
    uint16_t i=0;
    for(x=0;x<212;x++) {
        for(y=0;y<13;y++) {
            // Byte 6 straddles the horizontal midline.
            frame[i++]=plane ? (x<106 ? 0 : 255) :
                            (y<6 ? 255 : y==6 ? 240 : 0);
        }
    }
}
#define render(h,m) quadrant(0)
#define render_red() quadrant(1)
#else
#include "render.h"
#endif

static void spi(uint8_t v) {
    uint8_t b=8;
    CS=0;
    do {
        P0_3=(v&128)!=0; P0_5=1; v<<=1; P0_5=0;
    } while(--b);
    CS=1;
}
static void cmd(uint8_t v) { DC=0; spi(v); DC=1; }
static void transmit(uint8_t command) {
    uint16_t i;
    cmd(command);
    for(i=0;i<sizeof(frame);i++) spi(frame[i]);
}
static uint8_t wait_ready(uint8_t stage) {
    uint8_t start_time=uptime;
    delay(10);
    // Cold tri-colour waveforms can still be busy at 30 s.
    // Keep a bounded guard and retain the fault across later refreshes.
    while(!BUSY) {
        if(stage==2) logbuf[2]=uptime-start_time;
        logbuf[13]|=stage;
        if((uint8_t)(uptime-start_time)>=(stage==2 ? 90 : 30)) {
            logbuf[15]=stage;
            ++logbuf[26];
            return 0;
        }
        if(stage==2) {
            nap();
#ifndef CALIBRATION
            service(); // Both planes have been transferred. NFC can use frame.
#endif
        } else delay(10);
    }
    if(stage==2) logbuf[2]=uptime-start_time;
    logbuf[31]|=stage;
    delay(120);
    return 1;
}
#ifdef WINDOW_TEST
#include "window.h"
#endif
static void refresh(void) {
    logbuf[2]=0; logbuf[13]=0; logbuf[15]=0; logbuf[31]=128;
    logbuf[24]=sizeof(frame)>>8; logbuf[25]=sizeof(frame)&255;
    CS=1; DC=1; POWER_N=0; delay(150);
    RST=0; delay(20); RST=1; delay(100);
    cmd(6); spi(0x17); spi(0x17); spi(0x17);
    cmd(4);
    if(!wait_ready(1)) goto off;
    cmd(0); spi(0x0f);
    cmd(0x61); spi(104); spi(0); spi(212);
    cmd(0x50); spi(0x87);
    transmit(0x10);
    render_red();
#ifdef CANVAS
    if(canvas_error) { logbuf[15]=8; goto off; }
#endif
    transmit(0x13);
    cmd(0x12);
    if(!wait_ready(2)) goto off;
#ifdef WINDOW_TEST
    if(logbuf[1]==0x51) window_once();
#endif
    cmd(0x50); spi(0xc7); cmd(2);
    if(!wait_ready(4)) goto off;
    cmd(7); spi(0xa5);
    ++logbuf[14];
off:
    RST=0; CS=0; DC=0; P0_3=0; POWER_N=1;
}
