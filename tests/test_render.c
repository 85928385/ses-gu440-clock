#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#define __code
static uint8_t frame[2756], black[2756], note[700], valid=1, seen_packet, red;
static uint16_t today=20812;
#include "render.h"

static int pixel(int x,int y) {
    int i=x*13+12-y/8, bit=1<<(y%8);
    return !!(black[i]&bit) + 2*!!(frame[i]&bit);
}
static void capture(int h,int m) {
    render(h,m);
    memcpy(black,frame,sizeof frame);
    render_red();
    for(unsigned i=0;i<sizeof frame;i++) assert(!(black[i]&frame[i]));
    assert(pixel(0,0)==0 && pixel(211,103)==0);
    assert(pixel(65,29)==1 && pixel(65,45)==1);
    assert(pixel(6,62)==2 && pixel(205,63)==2);
    assert(pixel(27,24)==2 && pixel(94,24)==(m<50));
}
static uint8_t transfer[312],channel;
static unsigned count;
static void cmd(uint8_t c) { channel=c; count=0; }
static void spi(uint8_t v) { assert(count<sizeof transfer); transfer[count++]=v; }
static uint8_t logbuf[32];
static int wait_ready(int stage) {
    assert(stage==2);
    logbuf[13]=2;
    logbuf[2]=35;
    return 1;
}
#include "window.h"
static void check_window(void) {
    uint8_t original[2756];
    capture(19,11);
    memcpy(original,black,sizeof black);
    logbuf[13]=3;
    logbuf[2]=34;
    window_once();
    assert(channel==0x92 && logbuf[16]==34 && logbuf[18]==35);
    capture(19,58);
    window_plane(0x13);
    assert(channel==0x13 && count==312);
    for(int i=0;i<312;i++) assert(transfer[i]==(i%6==0?192:0));
    memcpy(frame,black,sizeof frame);
    window_plane(0x10);
    assert(channel==0x10 && count==312);
    for(int i=0;i<312;i++) original[(74+i/6)*13+5+i%6]=transfer[i];
    assert(!memcmp(original,black,sizeof black));
}
int main(void) {
    check_window();
    for(int h=0;h<24;h++) for(int m=0;m<60;m++) capture(h,m);
    seen_packet=1;
    memset(note,255,sizeof note);
    for(red=0;red<=1;red++) {
        capture(23,59);
        assert(pixel(6,71)==1+red && pixel(205,98)==1+red);
    }
    seen_packet=red=0;
    capture(3,18);
    FILE *out=fopen("build/preview.rgb","wb");
    assert(out);
    const unsigned char colors[][3]={{255,255,255},{20,20,20},{194,24,29}};
    for(int y=0;y<104;y++) for(int x=0;x<212;x++)
        fwrite(colors[pixel(x,y)],1,3,out);
    fclose(out);
    puts("1440 times and both NFC colors passed");
}
