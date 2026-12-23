#pragma once
// State owned exclusively by the BLE task. One atomic command carries both fields.
typedef struct { int from,to; unsigned elapsed,total; } glide;
static glide fade;
static atomic_int remaining, destination, duration_ticks;
static void cancel_fade(void){
    fade=(glide){0};
    atomic_store(&remaining,0);
    atomic_store(&destination,0);
}
static void ramp_tick(timeline *clock){
    if(clock->pulse%96==0){
        int cmd=atomic_exchange(&queued_speed,0);
        if(cmd>0){
            unsigned bars=(unsigned)cmd>>16;
            int target=cmd&65535;
            cancel_fade();
            if(!bars || target==(int)clock->bpm)tempo(clock,target-(int)clock->bpm);
            else{
                fade=(glide){clock->bpm,target,0,bars*96};
                destination=target;duration_ticks=fade.total;
                remaining=fade.total;
                return;
            }
        }
    }
    if(!fade.total)return;
    int n=(fade.to-fade.from)*(int)++fade.elapsed;
    int step=(abs(n)+(int)fade.total/2)/(int)fade.total;
    int bpm=fade.from+(n<0?-step:step);
    if(bpm!=(int)clock->bpm){
        unsigned old=rate(clock);
        clock->bpm=bpm;
        clock->frac=(uint64_t)clock->frac*rate(clock)/old;
    }
    remaining=fade.total-fade.elapsed;
    if(fade.elapsed==fade.total)cancel_fade();
}
