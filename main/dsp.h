#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
// 160 samples at 16 kHz per block. Remove DC before measuring AC power.
static int power10(const int16_t *x){
    int sum=0; int64_t squares=0;
    for(int i=0;i<160;i++){sum+=x[i];squares+=(int)x[i]*x[i];}
    return (int)((squares-(int64_t)sum*sum/160)/160);
}
static int dbfs(int power){
    return power<=1?-90:(int)lroundf(10*log10f(power/1073741824.f));
}
typedef struct {int floor,age,gaps[7],count,head,result,quality,seen;} detector;
static void onset(detector *d,int energy){
    d->age++;
    if(d->age>210){d->result=d->quality=d->count=d->head=d->seen=0;d->age=211;}
    int hit=energy>12000 && energy>4LL*d->floor && (!d->seen || d->age>=24);
    d->floor+=(energy-d->floor)/12;
    if(!hit) return;
    if(d->seen){
        int gap=d->age;
        while(gap>100) gap=(gap+1)/2;
        while(gap<30) gap*=2;
        d->gaps[d->head++%7]=gap;
        if(d->count<7)d->count++;
        int a[7];
        for(int i=0;i<d->count;i++){
            int j=i;
            while(j && a[j-1]>d->gaps[i]){a[j]=a[j-1];j--;}
            a[j]=d->gaps[i];
        }
        int mid=a[d->count/2],sum=0,n=0;
        for(int i=0;i<d->count;i++)if(abs(a[i]-mid)<=3){sum+=a[i];n++;}
        d->quality=n*100/d->count;
        d->result=n>=3 && d->quality>=60?(600000*n+sum/2)/sum:0;
    }
    d->seen=1;d->age=0;
}
// Normalised difference on 8 kHz low-pass decimated samples, returning tenths of Hz.
static int fundamental(const int16_t *x){
    int32_t diff[164]={0};
    for(int lag=2;lag<=162;lag++){
        int64_t e=0,s=0;
        for(int j=0;j<240;j++){
            int a=x[j],b=x[j+lag],v=a-b;
            s+=(int64_t)v*v;e+=a*a;e+=b*b;
        }
        if(e<240*2000) return 0;
        diff[lag]=s*10000/e;
        if(lag>=9 && diff[lag-1]<1600 && diff[lag-1]<diff[lag-2] && diff[lag-1]<=diff[lag]){
            int k=lag-1;
            float offset=.5f*(diff[k-1]-diff[k+1])/(diff[k-1]+diff[k+1]-2*diff[k]);
            return (int)lroundf(80000.f/(k+offset));
        }
    }
    return 0;
}
static float note_hz(int key){return 440.f*exp2f((key-69)/12.f);}
static inline void tone_block(int16_t *x,uint32_t *phase,int key,int *gain,int on){
    uint32_t step=(uint32_t)(note_hz(key)*268435.456f);
    for(int i=0;i<160;i++){
        if(on && *gain<160) (*gain)++;
        if(!on && *gain>0) (*gain)--;
        *phase+=step;
        int a=(int)(*phase>>16);
        x[i]=(16384-abs(a-32768))*(*gain)/320;
    }
}
