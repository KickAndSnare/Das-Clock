#pragma once
// UI publishes pitches as a single command. Each voice uses a fixed phase accumulator.
static atomic_int chord_notes[9],chord_count,monitor_enabled,monitor_frame;
static void chord_block(int16_t *out,int voices,int vol,int *level){
    static uint32_t phases[9];
    uint32_t steps[9];
    for(int j=0;j<voices;j++)steps[j]=(uint32_t)(note_hz(chord_notes[j])*268435.456f);
    for(int i=0;i<160;i++){
        int sum=0;
        for(int j=0;j<voices;j++){
            phases[j]+=steps[j];sum+=wave_at(shape,phases[j]);
        }
        if(*level<160)(*level)++;
        out[i]=(int16_t)(sum/voices*(*level)*vol/1600);
    }
}
static void monitor_block(int16_t *out,int frame,int vol){
    static int prev=-1,life[4];static uint32_t ph[4],inc[4];
    int step=(frame>>4)&15;
    for(int j=0;j<4;j++){
        if(!(frame&(1<<j))){life[j]=0;continue;}
        if(prev==step)continue;
        int key=0;
        if(j==0&&step%4==0)key=36;
        if(j==1&&step%4==2)key=(int[]){36,39,43,41}[step/4];
        if(j==2)key=(int[]){72,0,0,75,0,0,0,79,0,0,82,0,0,0,79,0}[step];
        if(j==3&&step%2==0)key=98;
        if(key){inc[j]=(uint32_t)(note_hz(key)*268435.456f);life[j]=j==3?500:3000;ph[j]=0;}
    }
    prev=step;
    for(int i=0;i<160;i++){
        int sample=0;
        for(int j=0;j<4;j++)if(life[j]>0){
            ph[j]+=inc[j];int l=life[j]--;
            sample+=wave_at(j==3?1:3,ph[j])*l/12000;
        }
        out[i]=sample*vol/10;
    }
}
