#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define FAST_CLOCK
#define __code
static uint8_t frame[2756], note[700], valid=1, seen_packet, red;
static uint16_t today=20812;
#include "render.h"

static uint8_t dirty, shown, logbuf[32], CS,DC,POWER_N,RST,P0_3;
static uint8_t reg, banks[2][2756], window[7], lut[5][44];
static unsigned index_in_reg, busy_ms, simulated, power_fail;
#define BUSY (!busy_ms)
static void cmd(uint8_t c) {
    if(reg>=0x20 && reg<=0x24) assert(index_in_reg==(reg==0x20?44:42));
    if(reg==0x10 || reg==0x13) assert(index_in_reg==2756);
    if(reg==0x90) assert(index_in_reg==7);
    reg=c;
    index_in_reg=0;
    if(c==0x12) busy_ms=simulated;
}
static void spi(uint8_t v) {
    if(reg==0x10 || reg==0x13) {
        assert(index_in_reg<2756);
        banks[reg==0x13][index_in_reg]=v;
    }
    if(reg==0x90) {
        assert(index_in_reg<7);
        window[index_in_reg]=v;
    }
    if(reg>=0x20 && reg<=0x24) {
        assert(index_in_reg<44);
        lut[reg-0x20][index_in_reg]=v;
    }
    ++index_in_reg;
}
static void delay(unsigned n) { busy_ms=busy_ms>n?busy_ms-n:0; }
static int wait_ready(unsigned s) {
    if(s==2) { assert(busy_ms); busy_ms=0; }
    return s!=power_fail;
}
#include "fast.h"
int main(void) {
    uint8_t previous[2756], target[2756];
    const uint8_t expected[]={40,87,0,74,0,125,0};
    simulated=328;
    for(unsigned h=0;h<24;h++) {
        shown_hour=h;
        for(shown=0;shown<60;shown++) {
            if(shown==59) { assert(!can_fast((h+1)%24,0)); continue; }
            assert(can_fast(h,shown+1));
            render(h,shown); memcpy(previous,frame,sizeof frame);
            render(h,shown+1); memcpy(target,frame,sizeof frame);
            assert(fast_refresh(shown+1));
            assert(POWER_N && !RST && logbuf[16]==1 && logbuf[17]==72);
            assert(!memcmp(window,expected,7));
            render_red();
            for(unsigned i=0;i<sizeof frame;i++) {
                int in=i/13>=74 && i/13<=125 && i%13>=5 && i%13<=10;
                if(in) assert(!frame[i]);
                else assert(banks[0][i]==255 && banks[1][i]==255);
                assert((previous[i]^banks[0][i]^banks[1][i])==target[i]);
                assert(!(banks[0][i]&~banks[1][i]&previous[i]));
                assert(!(banks[1][i]&~banks[0][i]&target[i]));
            }
        }
    }
    assert(lut[0][0]==0 && lut[1][0]==0 && lut[4][0]==0);
#ifdef FAST_C2
    for(unsigned r=0;r<5;r++) {
        unsigned target_level=r==2?2:r==3?1:0;
        for(unsigned g=0;g<3;g++) {
            const uint8_t *p=lut[r]+6*g;
            assert(p[5]==1);
            for(unsigned k=0;k<4;k++) {
                unsigned level=(p[0]>>(6-2*k))&3;
                unsigned expected=g==2?(k?0:target_level):
                    (target_level && !(k%2)?3-target_level:target_level);
                assert(level==expected);
                assert(p[k+1]==(g==2?(k==0?50:k==1):2+2*g));
            }
        }
        for(unsigned i=18;i<42;i++) assert(!lut[r][i]);
    }
#else
    assert(lut[2][0]==128 && lut[3][0]==64);
#endif
    shown=255; assert(!can_fast(23,1));
    shown=0; dirty=1; assert(!can_fast(23,1));
    dirty=0; valid=0; assert(!can_fast(23,1));
    valid=1; fast_disabled=1; assert(!can_fast(23,1));
    simulated=0; assert(!fast_refresh(1) && logbuf[19]==2 && POWER_N);
    simulated=39000; assert(!fast_refresh(1) && logbuf[19]==3 && POWER_N);
    simulated=300;
    power_fail=1; assert(!fast_refresh(1) && logbuf[19]==1 && POWER_N);
    power_fail=4; assert(!fast_refresh(1) && logbuf[19]==4 && POWER_N);
    puts("1416 minute deltas, 24 hour changes, NFC, invalid time and BUSY faults passed");
}
