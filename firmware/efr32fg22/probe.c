#include "board.h"
#include "packet.h"
static uint8_t address;
#define RFRTX023L
#define NTAG_BUS_ONLY
#include "ntag.h"
#include "flash.h"
#define L ((volatile uint32_t *)0x20007000)
static void sample(int i){L[i]=IN(A)|(IN(C)<<12)|(IN(D)<<24);}
void entry(void){
    init();
    mode(A,7,1);mode(A,8,1);
    address=0x55;
    for(int n=0;n<2;n++){
        output(C,5,n);DFLOAT();CFLOAT();delay(10);
        sample(n);
        uint8_t b[16];
        L[2+n]=block(0,b)?((uint32_t)b[10]<<24|b[11]<<16|b[13]<<8|b[15]):0;
        if(n && block(0x38,b)) L[15]=((uint32_t)b[8]<<24)|(b[9]<<16)|(b[10]<<8)|b[15];
        L[4+n]=block(1,b)?(b[0]<<16|b[1]<<8|b[4]):0;
        DLOW();CLOW();
    }
    drive(C,5,0);
    output(C,6,1);output(C,4,0);output(C,2,1);
    delay(50);sample(6);
    drive(C,6,0);delay(100);sample(7);
    drive(C,4,1);us(100);sample(8);delay(100);sample(9);
    drive(C,4,0);drive(C,2,0);drive(C,6,1);
    flash_power();
    drive(A,5,0);flash_spi_byte(0xab);drive(A,5,1);delay(1);
    drive(A,5,0);flash_spi_byte(0x9f);L[10]=0;
    for(int i=0;i<3;i++)L[10]=L[10]*256+flash_spi_byte(0);
    drive(A,5,1);drive(A,5,0);flash_spi_byte(3);flash_spi_byte(0);flash_spi_byte(0x40);flash_spi_byte(0);
    L[12]=0;
    for(int i=0;i<16384;i++) if(flash_spi_byte(0)!=255)L[12]++;
    drive(A,5,1);drive(A,5,0);flash_spi_byte(0xb9);drive(A,5,1);flash_off();
    L[13]=R(0x40004088);L[14]=R(0x4000408c);
    L[11]=0xcafe;
    __asm("bkpt 0");
}
