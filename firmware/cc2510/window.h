// Experimental IL0373-style window, not a supported PDI fast waveform.
// x=74..125, y=16..63 includes two rows of the red rule.
static void window_plane(uint8_t channel) {
    uint8_t x,b;
    cmd(channel);
    for(x=74;x<=125;x++)
        for(b=5;b<=10;b++) spi(frame[13u*x+b]);
}
static void window_once(void) {
    logbuf[16]=logbuf[2]; // full BUSY seconds
    logbuf[17]=logbuf[13];
    logbuf[18]=255;
    logbuf[19]=0;
    if(!(logbuf[13]&2)) return;
    render(display_hour,58);
    cmd(0x91);
    cmd(0x90);
    spi(40); spi(87); spi(0); spi(74); spi(0); spi(125); spi(0);
    window_plane(0x10);
    render_red();
    window_plane(0x13);
    logbuf[13]=0;
    logbuf[31]&=~2;
    cmd(0x12);
    if(wait_ready(2)) {
        logbuf[18]=logbuf[2];
        logbuf[19]=logbuf[13];
        cmd(0x92);
    }
    logbuf[13]|=logbuf[17];
}
