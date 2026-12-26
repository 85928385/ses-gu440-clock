#include <stdint.h>
#define R(a) (*(volatile uint32_t *)(a))
#define BASE(p) (0x4003c000u+0x30u*(p))
#define IN(p) R(BASE(p)+20)
#define OUT(p) R(BASE(p)+16)
#define A 0
#define B 1
#define C 2
#define D 3
#define BIT(n) (1u<<(n))
#define cycles R(0xe0001004)
static void us(uint32_t n){
    uint32_t t=cycles;
    while(cycles-t<19*n){}
}
static void delay(uint32_t n){us(1000*n);}
static void mode(unsigned p,unsigned pin,unsigned m){
    volatile uint32_t *r=&R(BASE(p)+(pin<8?4:12));
    unsigned shift=4*(pin%8);
    *r=(*r&~(15u<<shift))|(m<<shift);
}
static void drive(unsigned p,unsigned pin,unsigned high){
    R(BASE(p)+(high?0x1010:0x2010))=BIT(pin);
}
static void output(unsigned p,unsigned pin,unsigned high){
    drive(p,pin,high);mode(p,pin,4);
}
static void init(void){
    R(0xe000edfc)|=BIT(24);
    R(0xe0001000)|=1;
    R(0x40008064)|=BIT(26);
}
#define SDA ((IN(D)>>2)&1)
#define SCL ((IN(D)>>3)&1)
static void line(unsigned pin,unsigned release){
    if(release){mode(D,pin,2);drive(D,pin,1);}
    else {drive(D,pin,0);mode(D,pin,4);}
}
#define DLOW() line(2,0)
#define DFLOAT() line(2,1)
#define CLOW() line(3,0)
#define CFLOAT() line(3,1)
typedef struct {
    unsigned mosi:1,clk:1,cs:1,dc:1,rst:1,tag:1,power:1;
} Pins;
#define pins (*(volatile Pins *)(BASE(C)+16))
#define CS pins.cs
#define DC pins.dc
#define RST pins.rst
#define POWER_N pins.power
#define TAG pins.tag
#define P0_3 pins.mosi
#define P0_5 pins.clk
#define BUSY (IN(A)&BIT(7))
static void init_panel(void){
    output(C,6,1);
    for(unsigned i=0;i<=5;i++)output(C,i,0);
    mode(A,7,1);
    DLOW();CLOW();
}
