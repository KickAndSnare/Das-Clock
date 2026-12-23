#pragma once
#ifndef DAS_DEFAULT_EN
#define DAS_DEFAULT_EN 0
#endif
#include <stdint.h>
#include <stdbool.h>
typedef struct { unsigned bpm, light; bool en, beat; } prefs;
static inline unsigned pack(prefs p) {
    return 0x03000000u | p.bpm | (p.light<<15) | (p.en<<22) | (p.beat<<23);
}
static inline prefs unpack(unsigned v){
    bool old=(v&0xfffc0000u)==0x02000000u;
    unsigned b=old?(v&255)*100:(v&32767);
    unsigned l=old?((v>>8)&255):((v>>15)&127);
    if((!old && (v>>24)!=3) || b<4000 || b>24000 || l<20 || l>100 || l%10)
        return (prefs){12000,80,DAS_DEFAULT_EN,true};
    unsigned bit=old?16:22;
    return (prefs){b,l,(v>>bit)&1,(v>>(bit+1))&1};
}
typedef struct { int64_t last; unsigned n, index, gap[4]; } taps;
static inline unsigned tap(taps *s, int64_t now){
    int64_t dt=now-s->last;
    if(!s->last || dt>1600000){
        *s=(taps){.last=now}; return 0;
    }
    if(dt<225000) return 0;
    s->last=now;
    s->gap[s->index++%4]=(unsigned)dt;
    if(s->n<4) s->n++;
    unsigned sum=0;
    for(unsigned i=0;i<s->n;i++) sum+=s->gap[i];
    unsigned bpm=(60000000u*s->n+sum/2)/sum;
    return bpm>240?240:bpm<40?40:bpm;
}
