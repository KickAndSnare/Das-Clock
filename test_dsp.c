#include "main/analyzer.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    int16_t x[720];
    for(int i=0;i<5;i++){
        int f=(int[]){55,82,220,440,880}[i];
        for(int j=0;j<720;j++)x[j]=12000*sin(j*6.283185307*f/8000);
        int hz=fundamental(x);
        fprintf(stderr,"pitch %d -> %d tenths\n",f,hz);
        assert(abs(hz-f*10)<=f/10+2);
    }
    memset(x,0,sizeof x);
    assert(!fundamental(x) && dbfs(power10(x))==-90);
    for(int i=0;i<160;i++)x[i]=(i%2?16384:-16384);
    assert(dbfs(power10(x))==-6);
    for(int bpm=60;bpm<=200;bpm+=10){
        detector d={0};
        for(int i=0;i<1400;i++){
            int drum=(i*bpm)%6000<3*bpm;
            onset(&d,drum?2000000:40);
        }
        assert(abs(d.result-bpm*100)<120);
        for(int i=0;i<240;i++)onset(&d,0);
        assert(!d.result);
    }
    uint32_t phase=0;int gain=0;
    for(int i=0;i<20;i++)tone_block(x,&phase,69,&gain,1);
    assert(gain==160 && power10(x)>1000000);
    tone_block(x,&phase,69,&gain,0);
    assert(!gain && !x[159]);
    spectrum_init();
    reading m={0};
    memset(x,0,sizeof x);analyze(&m,x);assert(!m.dominant);
    for(int f=125;f<7900;f+=125){
        for(int i=0;i<512;i++)x[i]=20000*sin(6.283185307*i*f/16000);
        analyze(&m,x);assert(m.dominant==f && m.bands[f/250]>45);
    }
    for(int w=0;w<4;w++){
        render_voice(x,&phase,69,&gain,1,w,5);assert(power10(x)>1000000);
        render_voice(x,&phase,69,&gain,0,w,5);assert(!x[159]);
    }
    puts("PASS spectrum 125 to 7875 Hz, four waves, silence, envelope");
    puts("PASS pitch, silence, dBFS, 60-200 BPM, synth envelope");
}

