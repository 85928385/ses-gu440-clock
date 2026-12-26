static int pdi_delta(uint8_t m){
    unsigned ms=0;
    sample_temperature();
    if(temperature<0 || temperature>40)return 0;
    logbuf[13]=logbuf[15]=logbuf[31]=0;
    logbuf[19]=1;
    CS=1;DC=1;POWER_N=0;delay(10);
    RST=1;delay(5);RST=0;delay(10);RST=1;delay(20);
    cmd(0);spi(0x0e);
    if(!wait_ready(8))goto off;
    cmd(0xe5);spi(temperature);
    cmd(0xe0);spi(2);
    cmd(0);CS=0;shift(0xff);shift(0x8f);CS=1;
    cmd(0x50);spi(0x17);
    differential_lut();
    minute_plane(0x10,shown);
    minute_plane(0x13,m);
    cmd(4);spi(0);
    if(!wait_ready(1))goto off;
    cmd(0x12);spi(0);
    for(unsigned i=0;BUSY && i<100;i++)delay(1);
    while(!BUSY && ms<5000){delay(1);ms++;}
    logbuf[16]=ms>>8;logbuf[17]=ms;
    if(ms)logbuf[13]|=2;
    if(ms==5000){
        logbuf[19]=5;
        cmd(2);
        for(unsigned n=0;n<100 && !BUSY;n++)delay(1);
        logbuf[28]=!!BUSY;
        if(!BUSY){RST=0;delay(20);}
        goto off;
    }
    delay(100);cmd(2);
    if(!wait_ready(4))goto off;
    if(ms>=100 && ms<5000){
        logbuf[19]=0;logbuf[31]|=2;
        ++logbuf[14];++logbuf[18];
    }else logbuf[19]=3;
off:
    RST=0;CS=0;DC=0;P0_3=0;POWER_N=1;
    return !logbuf[19];
}
