#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include "packet.h"
#include "rate.h"
int main(void) {
    uint8_t p[INPUT_BYTES]={0};
    assert(fread(p,1,742,stdin)==742);
    assert(parse(p)==29);
    assert(p[31]==23 && p[32]==59 && p[33]==58 && p[34]==1);
    assert(p[39]==128 && p[738]==1);
    p[500]^=1;
    assert(!parse(p));
    p[500]^=1;
    p[4]=0xd2;
    assert(!parse(p));
    assert(estimate(0,86410,86400)==64);
    assert(estimate(0,86390,86400)==-64);
    assert(estimate(64,86400,86400)==64);
    assert(estimate(50,3601,3600)==50);
    assert(estimate(50,90000,86400)==50);
    assert(estimate(0,21601,21600)==26);
    assert(estimate(0,7776000+77760,7776000)==5547);
    puts("NDEF, CRC and drift OK");
}
