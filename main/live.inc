#include "bsp_audio.h"
#include "analyzer.h"
#include "music.inc"
static atomic_int audio_page,audio_status,hz10,detected,quality;
static atomic_int note=60,gate,reset_audio,shape,volume;
#include "listen.h"
static QueueHandle_t snapshots;
static reading screen_sample={.level=-90,.peak=-90};
static bool frozen;static int scale_index=1;
static uint16_t songs[8];
static bool songs_dirty;
static void load_live(void){
    if(store){
        size_t len=sizeof cfg;
        preferences from;
        if(nvs_get_blob(store,"live51",&from,&len)==ESP_OK && len==sizeof cfg)cfg=from;
    }
    sanitize(&cfg);
    shape=cfg.wave;volume=cfg.volume;
    snapshots=xQueueCreate(1,sizeof(reading));
    if(!snapshots)abort();
}
static void sound_worker(void *unused){
    static int16_t pcm[160],samples[720],raw[1440];
    static reading frame;
    spectrum_init();
    detector d={0};
    int last=0,frames=0,gain=0,smoothed=0;
    uint32_t phase=0;
    bool ready=false,preflight=true;
    for(;;){
        int mode=atomic_load(&audio_page);
        if(!mode&&monitor_enabled&&monitor_frame)mode=90;
        int reset_now=atomic_exchange(&reset_audio,0);
        if(mode!=last || reset_now){
            if(last==SYNTH && gain && ready){
                render_voice(pcm,&phase,note,&gain,0,shape,volume);
                bsp_audio_write(pcm,sizeof pcm);
            }
            d=(detector){0};frames=smoothed=0;
            detected=quality=hz10=0;frame=(reading){.level=-90,.peak=-90};
            last=mode;
        }
        if(!mode && !preflight){vTaskDelay(pdMS_TO_TICKS(25));continue;}
        if(!ready){
            preflight=false;audio_status=0;
            esp_err_t err=bsp_audio_init();
            if(err==ESP_OK) err=bsp_audio_set_format(16000,16,1);
            if(err!=ESP_OK){
                audio_status=-1;
                ESP_LOGE("LIVE","codec error %d",err);
                vTaskDelay(pdMS_TO_TICKS(1000));continue;
            }
            bsp_audio_set_volume(42);
            ready=true;audio_status=1;
            ESP_LOGI("LIVE","audio ready, free %u",(unsigned)esp_get_free_heap_size());
        }
        if(!mode)continue;
        esp_err_t e;
        if(mode==90){
            monitor_block(pcm,monitor_frame,volume);
            e=bsp_audio_write(pcm,sizeof pcm);
        }else if(mode==SYNTH){
            int voices=atomic_load(&chord_count);
            if(voices>0&&voices<=9&&gate)chord_block(pcm,voices,volume,&gain);
            else render_voice(pcm,&phase,note,&gain,gate,shape,volume);
            e=bsp_audio_write(pcm,sizeof pcm);
        }else{
            e=bsp_audio_read(pcm,sizeof pcm);
            if(e==ESP_OK){
                int p=power10(pcm);
                if(mode==DETECT){
                    onset(&d,p);detected=d.result;quality=d.quality;
                }else if(mode==TUNE || mode==SOUND){
                    if(mode==SOUND){
                        smoothed+=(p-smoothed)/5;
                        int v=dbfs(p);
                        if(v>frame.peak)frame.peak=v;
                        memcpy(raw+frames*160,pcm,sizeof pcm);
                    }
                    for(int i=0;i<80;i++){
                        int j=i*2;
                        samples[frames*80+i]=(pcm[j]+pcm[j+1])/2;
                    }
                    if(++frames==9){
                        int mean=0;
                        for(int i=0;i<720;i++)mean+=samples[i];
                        mean/=720;
                        for(int i=0;i<720;i++)samples[i]=(samples[i]-mean)/2;
                        hz10=fundamental(samples);frames=0;
                        if(mode==SOUND){
                            frame.level=dbfs(smoothed);frame.hz10=hz10;
                            int peak=0;
                            for(int j=0;j<1440;j++){int a=abs((int)raw[j]);if(a>peak)peak=a;}
                            frame.sample_peak=dbfs(peak*peak);
                            analyze(&frame,raw+928);
                            xQueueOverwrite(snapshots,&frame);
                        }
                    }
                }
            }
        }
        if(e!=ESP_OK){ready=false;audio_status=-1;vTaskDelay(pdMS_TO_TICKS(500));}
        else vTaskDelay(1);
    }
}
static int detected_tempo(void){
    int v=atomic_load(&detected);
    if(scale_index==0)v/=2;
    if(scale_index==2)v*=2;
    return v>=4000 && v<=24000?v:0;
}
static void set_speed(int v){
    portENTER_CRITICAL(&lock);
    int old=ui.bpm;
    portEXIT_CRITICAL(&lock);
    atomic_store(&queued_speed,-1);
    atomic_store(&delta,v-old);wake(NULL);
}
#include "navigation.inc"


