// Experimental IL0373 register LUT. Compare GxEPD2_213_flex partial LUT.
// Keep panel power, PLL and VCOM voltage settings at their defaults.
static uint8_t fast_disabled, shown_hour;
#ifdef CANVAS
// Local midnight is a full-refresh boundary even when the displayed HH:MM
// matches. Commit the captured date only after the waveform finishes.
static uint16_t full_day;
static void check_day(uint16_t date) {
    if(valid && date && date!=full_day) dirty=1;
}
#endif
static uint8_t can_fast(uint8_t h,uint8_t m) {
#ifdef JS0C1_FULL
    (void)h; (void)m;
    return 0;
#else
    return valid && !dirty && !fast_disabled && shown_hour==h && shown<m;
#endif
}
#if !defined(JS_FAST) || defined(DEMO5)
static void differential_lut(void) {
    uint8_t reg,i;
    for(reg=0x20;reg<=0x24;reg++) {
        cmd(reg);
        // Only B->W and W->B have pulses. VCOM, WW and BB stay neutral.
#ifdef FAST_C2
        // Adapt ZKC21V cand2 to 4 two-bit levels per group, MSB first.
        // Two opposite/target pairs at 2 frames, then two at 4.
        for(i=2;i<=4;i+=2) {
            spi(reg==0x22 ? 0x66 : reg==0x23 ? 0x99 : 0);
            spi(i); spi(i); spi(i); spi(i); spi(1);
        }
        spi(reg==0x22 ? 0x80 : reg==0x23 ? 0x40 : 0);
        spi(50); spi(1); spi(0); spi(0); spi(1);
        i=18;
#else
        spi(reg==0x22 ? 0x80 : reg==0x23 ? 0x40 : 0);
        spi(25); spi(1); spi(0); spi(0); spi(1);
        i=6;
#endif
        for(;i<(reg==0x20 ? 44 : 42);i++) spi(0);
    }
}
static void minute_plane(uint8_t channel,uint8_t minute) {
    uint16_t i;
    // RAM is lost at power off. Initialise both full banks identically
    // outside the digits, including if the controller ignores partial scan.
    clear_plane();
#ifdef CANVAS
    moving=1;
#endif
    digit(74,minute/10); digit(102,minute%10);
#ifdef CANVAS
    moving=0;
#endif
    cmd(channel);
    for(i=0;i<sizeof frame;i++) spi((uint8_t)~frame[i]);
}
#endif
#ifndef JS_FAST
static uint8_t fast_refresh(uint8_t m) {
    uint16_t ms=0;
    uint8_t ok=0;
    logbuf[13]=logbuf[15]=0; logbuf[31]=128;
    logbuf[19]=1;
    CS=1; DC=1; POWER_N=0; delay(150);
    RST=0; delay(20); RST=1; delay(100);
    cmd(6); spi(0x17); spi(0x17); spi(0x17);
    cmd(0); spi(0x3f);
    cmd(0x61); spi(104); spi(0); spi(212);
    cmd(0x50); spi(0x17);
    differential_lut();
    cmd(4);
    if(!wait_ready(1)) goto off;
    minute_plane(0x10,shown);
    minute_plane(0x13,m);
    cmd(0x91); cmd(0x90);
#ifdef CANVAS
    if(free_layout()){
        if(geom[3]>geom[4]||geom[4]>=212||geom[5]>geom[6]||geom[6]>=104)goto off;
        spi(96-(geom[6]&0xf8));spi(103-(geom[5]&0xf8));
        spi(0);spi(geom[3]);spi(0);spi(geom[4]);spi(0);
    }else
    {
        uint8_t x=custom?active[10]+67:74,y=custom?active[11]:16;
        // Restore the 48-row scan. Bottom-aligned clocks extend upward.
        if(month_mode()==16) { x=5; y=56; }
        if(y==64) y=56;
        spi(56-y); spi(103-y); spi(0); spi(x); spi(0); spi(x+51); spi(0);
    }
#else
    spi(40); spi(87); spi(0); spi(74); spi(0); spi(125); spi(0);
#endif
    cmd(0x12);
    while(BUSY && ms<100) { delay(1); ++ms; }
    ms=0;
    while(!BUSY && ms<5000) { delay(1); ++ms; }
    logbuf[16]=ms>>8; logbuf[17]=ms;
    if(ms) logbuf[13]|=2;
    if(ms==5000) {
        // A controller falling back to OTP must be allowed to finish.
        logbuf[19]=3;
        if(!wait_ready(2)) goto off;
    } else {
        logbuf[19]=(ms<20)?2:0;
        delay(120);
    }
    cmd(0x92); cmd(2);
    if(!wait_ready(4)) { logbuf[19]=4; goto off; }
    cmd(7); spi(0xa5);
    if(!logbuf[19]) {
        logbuf[31]|=2;
        ++logbuf[14]; ++logbuf[18]; ok=1;
    }
off:
    RST=0; CS=0; DC=0; P0_3=0; POWER_N=1;
    return ok;
}
#endif
