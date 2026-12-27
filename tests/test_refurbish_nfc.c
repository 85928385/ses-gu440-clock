#include <stdint.h>
#include <string.h>
#include <assert.h>
#define __xdata
static uint8_t mem[57][16],address,fail;
static unsigned writes;
static int block(uint8_t id,uint8_t *dst){
    assert(address==0x55 && id<57);
    memcpy(dst,mem[id],16);
    return 1;
}
static int write_block(uint8_t id,const uint8_t *src){
    ++writes;
    if(fail==id+1)return 1;
    memcpy(mem[id],src,16);
    if(!id){assert(src[0]==0xaa);mem[0][0]=4;}
    return 1;
}
#include "refurbish_nfc.h"
static void factory(void){
    memset(mem,255,sizeof mem);
    memcpy(mem[0],"\x04\x01\x02\x03\x04\x05\x06\x07\x08\x09\xff\xff\xe1\x10\x6d\x0f",16);
    mem[56][9]=63;mem[56][10]=127;
    writes=fail=0;
}
int main(void){
    factory();mem[0][14]=0;assert(format_tag()==2&&!writes);
    factory();mem[56][8]=1;assert(format_tag()==4&&!writes);
    factory();fail=1;assert(format_tag()==6);
    fail=0;assert(!format_tag());
    assert(!memcmp(mem[0],"\x04\x01\x02\x03\x04\x05\x06\x07\x08\x09\0\0\xe1\x10\x6d\0",16));
    assert(!memcmp(mem[1],"\x03\x03\xd0\0\0\xfe",6));
    for(int i=0;i<56*16;i++)if(i>=6)assert(((uint8_t*)mem)[16+i]==(i<55*16+11?0:255));
    writes=0;assert(!format_tag()&&!writes);
    mem[2][0]=8;fail=3;assert(format_tag()==8);
    factory();fail=57;assert(format_tag()==5);
}
