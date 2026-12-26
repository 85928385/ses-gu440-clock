// Classify the waveform layout, not the printed part number.
#define PANEL_UNKNOWN 0
#define PANEL_JS56 56
#define PANEL_JS80 80
#define PANEL_HEADER 160
static uint8_t panel_kind;
static uint8_t identify_panel(const __xdata uint8_t *p){
    if(p[0]!=0xa5 || p[1]!=0xa5 || p[2]!=0xcf || p[10]!=104)return PANEL_UNKNOWN;
    if(p[11]==0 && p[12]==212 && p[15]==0 && p[17]==0x88 &&
       p[48]==p[128] && p[56]==p[136] && p[64]==p[144] &&
       p[56]!=0 && p[57]==0 && p[137]!=0)return PANEL_JS80;
    if(p[11]==212 && p[15]==0x88 && p[16]==3 &&
       p[44]==p[100] && p[51]==p[107] && p[58]==p[114] &&
       p[44]!=0 && p[44]!=255)return PANEL_JS56;
    return PANEL_UNKNOWN;
}
#ifndef PANEL_TEST
static uint8_t otp_byte(void){
    uint8_t v=0;
    CS=0;
    for(uint8_t i=0;i<8;i++){
        P0_5=1;
#ifdef __SDCC
        NOP();NOP();NOP();NOP();v=(v<<1)|P0_3;P0_5=0;NOP();NOP();
#else
        us(2);v=(v<<1)|(IN(C)&1);P0_5=0;us(2);
#endif
    }
    CS=1;
#ifndef __SDCC
    us(2);
#endif
    return v;
}
static void detect_panel(void){
    uint8_t mismatch=0,i;
    for(uint8_t pass=0;pass<2;pass++){
        CS=1;DC=1;POWER_N=0;delay(10);
        RST=1;delay(5);RST=0;delay(10);RST=1;delay(20);
        cmd(0xa2);
#ifdef __SDCC
        P0DIR&=~8;
#else
        mode(C,0,1);
#endif
        delay(10);otp_byte();
        for(i=0;i<PANEL_HEADER;i++){
            uint8_t v=otp_byte();
            if(!pass)frame[i]=v;
            else mismatch|=frame[i]^v;
        }
        RST=0;delay(5);CS=0;DC=0;POWER_N=1;
#ifdef __SDCC
        P0_3=0;P0DIR|=8;
#else
        output(C,0,0);
#endif
        delay(100);
    }
    panel_kind=mismatch?PANEL_UNKNOWN:identify_panel(frame);
    logbuf[25]=panel_kind;
    logbuf[24]=mismatch;
}
#endif
