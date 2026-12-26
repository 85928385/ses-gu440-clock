#include "info.h"
// Standalone panel trial. Only explicit SWD triggers start a test.
// Display fixed minutes while keeping RTCC and the user's canvas intact.
static void trial_plane(unsigned bank,unsigned minute){
    clear_plane();moving=1;
    digit(74,minute/10);digit(102,minute%10);
    moving=0;
    transmit(bank);
}
static void trial(unsigned kind){
    unsigned temp=temperature+(kind==2?6:0);
    logbuf[13]=logbuf[15]=logbuf[31]=0;
    logbuf[1]=5;host[6]=0;
    CS=1;DC=1;POWER_N=0;delay(10);
    RST=1;delay(5);RST=0;delay(10);RST=1;delay(20);
    cmd(0);spi(0x0e);
    if(!wait_ready(8))goto off;
    cmd(0xe5);spi(kind<3?temp+64:temp);
    cmd(0xe0);spi(2);
    cmd(0);CS=0;shift(kind<3?0xdf:0xff);shift(kind==4?0x8d:0x8f);CS=1;
    if(kind<3){
        cmd(0x50);spi(7);cmd(0x50);spi(0x27);
    }else if(kind==6){
        cmd(0x50);spi(7);
        delay(160);
        for(unsigned r=0x20;r<=0x24;r++){
            cmd(r);CS=0;
            unsigned level=r==0x22?128:r==0x23?64:0;
            shift(1);shift(level|12);shift(level|12);shift(level|12);
            shift(1);shift(1);shift(1);
            for(unsigned i=7;i<56;i++)shift(i%7==0?1:0);
            CS=1;
        }
    }else{
        cmd(0x50);spi(0x17);
        for(unsigned r=0x20;r<=0x24;r++){
            cmd(r);CS=0;
            shift(r==0x22?0x80:r==0x23?0x40:0);
            shift(6);shift(1);shift(0);shift(0);shift(1);
            for(unsigned i=6;i<(r==0x20?44:42);i++)shift(0);
            CS=1;
        }
    }
    trial_plane(0x10,30);trial_plane(0x13,31);
    if(kind<3){cmd(0x50);spi(7);}
    cmd(4);spi(0);
    if(!wait_ready(1))goto off;
    cmd(0x12);spi(0);
    for(unsigned n=0;BUSY && n<100;n++)delay(1);
    uint32_t t=cycles;
    while(!BUSY){
        host[6]=(cycles-t)/19000;
        if(host[6]>=35000){logbuf[15]=2;goto off;}
        delay(1);
    }
    delay(100);cmd(2);wait_ready(4);
off:
    RST=0;delay(10);CS=0;DC=0;P0_3=0;POWER_N=1;
    logbuf[1]=6;
}
static void trials(void){
    host[5]=0;
    for(;;){
        unsigned kind=host[5];host[5]=0;
        if(kind==5)panel_info();
        if(kind!=5 && kind>=1 && kind<=7 && valid && month_mode()!=8){
            logbuf[1]=3;
            render(hh,30);logbuf[27]=temperature;refresh();
            if(!logbuf[15] && temperature>=0 && temperature<=34){
                delay(3000);
                if(kind==7){
                    shown=30;logbuf[1]=5;
                    js_refresh(31);
                    host[6]=logbuf[16]*256+logbuf[17];
                    logbuf[1]=6;
                }else trial(kind);
            }else logbuf[1]=6;
        }
        logbuf[3]=hh;logbuf[4]=mm;logbuf[5]=ss;
        nap();
    }
}
