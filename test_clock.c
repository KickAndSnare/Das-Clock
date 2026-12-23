#include <stdio.h>
#include <assert.h>
#include "main/clock.h"
int main(void){
    for(unsigned b=40;b<=240;b++){
        timeline t={.bpm=b*100,.due=9000000000LL};
        for(unsigned i=1;i<=b*24*30;i++){
            advance(&t);
            assert(t.due==9000000000LL+(2500000LL*i)/b);
            assert(t.frac<b*100);
            assert(t.pulse==i);
        }
        assert(t.due==10800000000LL);
    }
    for(unsigned b=4000;b<=24000;b++){
        timeline x={.bpm=b};
        for(int j=0;j<997;j++)advance(&x);
        assert(x.due==997LL*250000000/b && x.frac<b);
    }
    puts("PASS: exact pulse deadlines for 20,001 settings (40.00 to 240.00)");
    uint8_t a[5];
    assert(encode(a,8191999,0xfa,true)==5);
    assert(!memcmp(a,(uint8_t[]){0xbf,0xff,0xfa,0xff,0xf8},5));
    assert(encode(a,8192000,0,true)==3);
    assert(!memcmp(a,(uint8_t[]){0x80,0x80,0xf8},3));
    assert(encode(a,128000,0xfc,false)==3);
    assert(!memcmp(a,(uint8_t[]){0x81,0x80,0xfc},3));
    timeline t={.bpm=12000};
    tempo(&t,-10000);assert(t.bpm==4000);
    tempo(&t,25000);assert(t.bpm==24000);
    assert(target_name((const uint8_t*)"JIANT FM-1",10));
    assert(!target_name((const uint8_t*)"JIANT FM-10",11));
    puts("PASS: 201 tempos x 30 simulated minutes, 20260800 ticks, BLE-MIDI bytes, wrap, limits, name");
}
