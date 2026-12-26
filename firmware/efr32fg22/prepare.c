#include "board.h"
#include "packet.h"
static uint8_t address;
#define RFRTX023L
#define NTAG_BUS_ONLY
#include "ntag.h"
#define L ((volatile uint32_t *)0x20007000)
static uint32_t ndef(void){
    uint8_t b[16];
    uint16_t c=65535;
    for(int i=1;i<=55;i++){
        if(!block(i,b)) return 0;
        for(int j=0;j<16;j++) c=crc_byte(c,b[j]);
    }
    return 0x10000u+c;
}
static int prepare(void){
    uint8_t a[16],d[16],b[16];
    if(!block(0,a)||a[0]!=4||a[10]!=255||a[11]!=255||a[12]!=225||
       a[13]!=16||a[14]!=109||a[15]!=15)return 1;
    if(!block(0x38,d)||d[15]!=255||d[8]!=255||d[9]!=63||d[10]!=127)return 2;
    if(!(L[1]=ndef()))return 3;
    d[8]=d[9]=d[10]=0;
    if(!write_block(0x38,d)||!block(0x38,b))return 4;
    for(int i=0;i<16;i++)if(b[i]!=d[i])return 5;
    a[0]=address<<1;a[10]=a[11]=a[15]=0;
    if(!write_block(0,a)||!block(0,b))return 6;
    L[3]=((uint32_t)b[12]<<24)|(b[13]<<16)|(b[14]<<8)|b[15];
    for(int i=1;i<16;i++)if(b[i]!=a[i])return 7;
    L[2]=ndef();
    return L[2]==L[1]?0xcafe:8;
}
void entry(void){
    init();
    address=0x55;
    output(C,5,1);DFLOAT();CFLOAT();delay(10);
    L[0]=prepare();
    DLOW();CLOW();drive(C,5,0);
    __asm("bkpt 0");
}
