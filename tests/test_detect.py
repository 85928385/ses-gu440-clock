from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
wave=(root/'firmware/efr32fg22/js_fast.h').read_text().split('static void js_plane')[0]
test="""
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define __xdata
#define PANEL_AUTO
#define JS_CLEAN
static uint8_t frame[2756],logbuf[32],input[160],table[80];
static unsigned CS,DC,RST,POWER_N,P0_5,pos,pass,n,noise;
#define C 2
#define IN(x) next_bit()
static unsigned next_bit(void){
    assert(pos<161*8);
    unsigned i=pos++;
    if(i<8)return 0;
    return ((input[i/8-1]>>(7-i%8))&1)^(pass==2 && noise && i==1000);
}
static void delay(unsigned t){(void)t;}
static void us(unsigned t){(void)t;}
static void output(int p,int pin,int v){assert(p==C && !pin && !v && pos==161*8);}
static void mode(int p,int pin,int m){assert(p==C && !pin && m==1);pos=0;pass++;}
static void cmd(unsigned op){assert(op==0xa2 || (op>=32 && op<=36));n=0;}
static void shift(unsigned v){assert(n<80);table[n++]=v;}
#include "detect.h"
"""+wave+"""
static void check(unsigned kind){
    pass=0;detect_panel();
    assert(pass==2 && panel_kind==kind && logbuf[25]==kind && POWER_N && !RST);
    if(!kind)return;
    for(unsigned r=32;r<=36;r++){
        js_wave(r,0);
        unsigned v=r==34?128:r==35?64:0;
        assert(CS && n==kind);
        if(kind==80)assert(table[17]==v && table[18]==50);
        else assert(table[15]==(v|18) && table[16]==(v|16));
    }
}
int main(void){
    check(0);memset(input,255,160);check(0);
    assert(fread(input,1,160,stdin)==160);
    check(0); // FS093 must never select either JS waveform.
    for(int i=0;i<2;i++){
        assert(fread(input,1,160,stdin)==160);
        check(i?80:56);
        noise=1;check(0);noise=0;
        input[10]=0;check(0);
        input[10]=104;input[i?136:107]^=1;check(0);
    }
}
"""
(root/'build').mkdir(exist_ok=True)
subprocess.run(['gcc','-Wall','-Werror','-O2','-fsanitize=undefined,bounds','-iquotefirmware/cc2510','-xc','-','-o','build/detect'],input=test,text=True,cwd=root,check=True)
samples=b''.join(bytes.fromhex((root/'tests'/file).read_text())[:160] for file in ('fs093.hex','js56.hex','js80.hex'))
subprocess.run(['build/detect'],input=samples,cwd=root,check=True)
print('OTP double reads, mismatches, invalid dimensions, blank chips and waveform dispatch passed')
