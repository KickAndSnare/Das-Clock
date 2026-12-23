#pragma once
#include "dsp.h"
typedef struct {
    int level,peak,hz10,dominant,sample_peak;
    int16_t trace[384];
    uint8_t bands[32];
} reading;
// 512 samples at 16 kHz, 31.25 Hz/bin. Fixed-point butterflies scale once per stage.
static int16_t fft_r[512],fft_i[512],window512[512],cos512[256],sin512[256];
static void spectrum_init(void){
    for(int i=0;i<512;i++){
        float a=i*6.283185307f/512;
        window512[i]=(int16_t)(16383*(1-cosf(a)));
        if(i<256){cos512[i]=(int16_t)(32767*cosf(a));sin512[i]=(int16_t)(-32767*sinf(a));}
    }
}
static void analyze(reading *o,const int16_t *x){
    int mean=0;
    for(int i=0;i<512;i++)mean+=x[i];
    mean/=512;
    for(int i=0,j=0;i<512;i++){
        int v=(x[i]-mean)/2;
        fft_r[j]=(v*window512[i])>>15;fft_i[j]=0;
        int bit=256;
        while(bit && (j&bit)){j^=bit;bit>>=1;}
        j|=bit;
    }
    for(int m=2;m<=512;m*=2){
        for(int i=0;i<512;i+=m){
            for(int j=0;j<m/2;j++){
                int a=i+j,b=a+m/2,k=j*512/m,c=cos512[k],s=sin512[k];
                int r=(c*fft_r[b]-s*fft_i[b])>>15;
                int t=(s*fft_r[b]+c*fft_i[b])>>15;
                fft_r[b]=(fft_r[a]-r)/2;fft_i[b]=(fft_i[a]-t)/2;
                fft_r[a]=(fft_r[a]+r)/2;fft_i[a]=(fft_i[a]+t)/2;
            }
        }
    }
    int best=0,idx=0,peaks[32]={0};
    for(int i=1;i<256;i++){
        int power=fft_r[i]*fft_r[i]+fft_i[i]*fft_i[i];
        if(power>best){best=power;idx=i;}
        if(power>peaks[i/8])peaks[i/8]=power;
    }
    for(int i=0;i<32;i++){
        int db=dbfs(peaks[i])+18;
        o->bands[i]=peaks[i]<9?0:db<-70?0:db>0?70:70+db;
    }
    o->dominant=best>=36?(idx*125+2)/4:0;
    int edge=1;
    while(edge<127 && !(x[edge-1]<=mean && x[edge]>mean))edge++;
    for(int i=0;i<384;i++)o->trace[i]=(x[edge+i]-mean)/2;
}
static int wave_at(int wave,uint32_t phase){
    int a=(int)(phase>>16);
    switch(wave){
        case 1:return a<32768?11000:-11000;
        case 2:return (a-32768)/2;
        case 3:return sin512[(phase>>23)&255]/(a<32768?-2:2);
        default:return 16384-abs(a-32768);
    }
}
static void render_voice(int16_t *pcm,uint32_t *ph,int key,int *gain,int on,int shape,int vol){
    uint32_t step=(uint32_t)(note_hz(key)*268435.456f);
    for(int i=0;i<160;i++){
        if(on && *gain<160)(*gain)++;
        if(!on && *gain>0)(*gain)--;
        *ph+=step;
        pcm[i]=wave_at(shape,*ph)*(*gain)*vol/1600;
    }
}
