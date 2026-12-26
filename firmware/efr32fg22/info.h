static uint8_t receive_byte(void){
    uint8_t b=0;
    CS=0;us(2);
    for(int j=0;j<8;j++){
        P0_5=1;us(2);b=b*2+(IN(C)&1);P0_5=0;us(2);
    }
    CS=1;us(2);return b;
}
// Read-only diagnostic using the 213 KS 0E bank offsets as a hypothesis.
static void panel_info(void){
    volatile uint8_t *report=(volatile uint8_t*)0x20007200;
    logbuf[1]=7;
    for(int pass=0;pass<2;pass++){
        CS=1;DC=1;POWER_N=0;delay(10);
        RST=1;delay(5);RST=0;delay(10);RST=1;delay(20);
        cmd(0xa2);mode(C,0,1);delay(10);
        receive_byte();
        for(unsigned i=0;i<0x1720;i++){
            uint8_t v=receive_byte();
            if(i<0xb20 && !pass) ((volatile uint8_t *)0x20007300)[i]=v;
            if(i<16)report[i]=v;
            if(i>=0xb18 && i<0xb20)report[16+i-0xb18]=v;
            if(i>=0xc00 && i<0xc10)report[24+i-0xc00]=v;
            if(i>=0x1718)report[40+i-0x1718]=v;
        }
        RST=0;delay(5);CS=0;DC=0;POWER_N=1;output(C,0,0);delay(100);
        report+=48;
    }
    logbuf[1]=6;
}
