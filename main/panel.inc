#include "bsp_pins.h"
#include "bsp_battery.h"
#include "freertos/queue.h"
#include "nvs.h"
#include "panel.h"
#include <stdarg.h>
extern const lv_font_t fm_font;
#define TXT(c,e) (pref.en?(e):(c))
#define MINT 0x76f6c3
#define GOLD 0xffc06c
#define WHITE 0xf1f5ed
#define DIM 0x96aaa7
#define DARK 0x091213
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "actions.inc"
#include "live.inc"

static lv_obj_t *cells[N][2];
static lv_obj_t *lines[10],*beats[4];
#include "style.inc"
#include "studio_plot.inc"
static void layout(void){
    lv_obj_t *screen=lv_screen_active(); surface_init(screen); setup_plot(screen);
    lv_obj_set_style_bg_color(screen,lv_color_hex(DARK),0);
    lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);
    for(int i=0;i<10;i++){
        lines[i]=lv_label_create(screen);
        lv_label_set_text(lines[i],"");
        lv_obj_set_style_text_font(lines[i],&fm_font,0);
        lv_obj_set_style_text_align(lines[i],LV_TEXT_ALIGN_CENTER,0);
        lv_obj_set_width(lines[i],228);lv_label_set_long_mode(lines[i],LV_LABEL_LONG_CLIP);
    }
    for(int i=0;i<N;i++) for(int j=0;j<2;j++){
        lv_obj_t *c=cells[i][j]=lv_label_create(screen);
        lv_obj_set_width(c,j?84:23);
        lv_label_set_long_mode(c,LV_LABEL_LONG_CLIP);
        lv_obj_set_pos(c,10+112*(i%2)+24*j,174+26*(i/2));
        lv_obj_set_style_text_font(c,&lv_font_montserrat_14,0);
        if(j) lv_label_set_text(c,"");
        else lv_label_set_text_fmt(c,"%02d",i+1);
    }
    for(int i=0;i<4;i++){
        lv_obj_t *o=beats[i]=lv_obj_create(screen);
        lv_obj_remove_style_all(o);lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(o,45,9);
        lv_obj_set_pos(o,18+i*53,119);
        lv_obj_set_style_radius(o,5,0);
        lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
    }
}
static void line(int i,int y,unsigned col,const char *fmt,...){
    char buf[112]; va_list args;
    va_start(args,fmt); vsnprintf(buf,sizeof buf,fmt,args); va_end(args);
    lv_obj_t *o=lines[i];
    int x=6;
    if(lv_obj_get_style_y(o,0)!=y || lv_obj_get_style_x(o,0)!=x) lv_obj_set_pos(o,x,y);
    if(lv_color_to_u32(lv_obj_get_style_text_color(o,0))!=lv_color_to_u32(lv_color_hex(col)))
        lv_obj_set_style_text_color(o,lv_color_hex(col),0);
    if(strcmp(lv_label_get_text(o),buf)) lv_label_set_text(o,buf);
}
#include "menus.inc"
#include "options.inc"
#include "shell.inc"
#include "display.inc"
void app_main(void){
    ESP_ERROR_CHECK(nvs_flash_init());
    if(nvs_open("fmsync",NVS_READWRITE,&store)==ESP_OK) nvs_get_u32(store,"prefs",&saved);
    else save_error=true;
    page=HOME;
    load_live();
    if(store){
        size_t size=sizeof songs;
        if(nvs_get_blob(store,"live_slots",songs,&size)!=ESP_OK || size!=sizeof songs)memset(songs,0,sizeof songs);
        for(int i=0;i<8;i++)if(songs[i]<4000 || songs[i]>24000)songs[i]=0;
    }
    pref=unpack(saved);
    uint8_t q=2,snap=0,group=0;
    if(store){
        size_t sz=sizeof book;
        esp_err_t status=nvs_get_blob(store,"mc_names8",book,&sz);
        if(status!=ESP_OK||sz!=sizeof book){
            memset(book,0,sizeof book);
            if(status==ESP_ERR_NVS_NOT_FOUND){
                legacy_name old[16];sz=sizeof old;
                if(nvs_get_blob(store,"names",old,&sz)==ESP_OK&&sz==sizeof old){import_names(old);dirty=true;}
            }else save_error=true;
        }
        for(int i=0;i<16;i++)if(!valid_name(book[i].name))memset(book+i,0,sizeof *book);
        nvs_get_u8(store,"muse_group",&group); nvs_get_u8(store,"grid",&q); nvs_get_u8(store,"snap",&snap); snap_hold=snap==1;
    }
    atomic_store(&group_join,group!=0); atomic_store(&grid,q<7?q:2);
    load_shell();t.bpm=pref.bpm;
    ESP_ERROR_CHECK(bsp_display_init());
    if(!bsp_lvgl_init() || !bsp_lvgl_lock(1000)) abort();
    layout();
    bsp_lvgl_unlock();
    bsp_display_backlight(pref.light);
    bool fuel=bsp_battery_init()==ESP_OK;
    input=xQueueCreate(16,sizeof(press));
    if(!input) abort();
    ESP_ERROR_CHECK(nimble_port_init());
    ble_npl_event_init(&work,run,NULL);
    const esp_timer_create_args_t args={.callback=wake,.name="midi"};
    ESP_ERROR_CHECK(esp_timer_create(&args,&alarm_timer));
    ble_hs_cfg.sync_cb=on_sync;
    ble_hs_cfg.reset_cb=reset;
    publish();
    nimble_port_freertos_init(host);
    ESP_ERROR_CHECK(bsp_button_init(key,NULL));
    if(xTaskCreate(sound_worker,"live_audio",8192,NULL,2,NULL)!=pdPASS)audio_status=-1;
    ESP_LOGI("LIVE","Das Clock 1.0 Beta 1 ready, free %u",(unsigned)esp_get_free_heap_size());
    int64_t poll=0;
    unsigned last=saved;
    for(;;){
        press k;
        if(xQueueReceive(input,&k,pdMS_TO_TICKS(page==DJ && dj_key>=0?5:15))){
            portENTER_CRITICAL(&lock); Status snap_ui=ui;portEXIT_CRITICAL(&lock); key_event(k,&snap_ui);
            save_due=k.at+1500000;
        }
        tick_shell(esp_timer_get_time());
        refresh_peers();if(atomic_exchange(&history_dirty,0))dirty=true;
        portENTER_CRITICAL(&lock);
        __typeof__(ui) u=ui;
        portEXIT_CRITICAL(&lock);
        int64_t now=esp_timer_get_time();
        sync_view(&u);
        int mask=0;
        for(int j=0;j<N;j++)if(u.active[j])mask|=1<<j;
        monitor_frame=u.playing&&mask?mask|((((u.pulse?u.pulse-1:0)/6)&15)<<4):0;
        if(fuel && now>=poll){battery=bsp_battery_soc(); poll=now+30000000;}
        pref.bpm=u.bpm;
        unsigned value=pack(pref);
        if(value!=last || u.playing){last=value;save_due=now+1500000;}
        if(store && !u.playing && !atomic_load(&toggle) && (dirty || songs_dirty || value!=saved) && now>=save_due){
            save_error=(songs_dirty && (nvs_set_blob(store,"live_slots",songs,sizeof songs)!=ESP_OK || nvs_set_blob(store,"live51",&cfg,sizeof cfg)!=ESP_OK)) || (dirty && (!save_shell() || nvs_set_blob(store,"mc_names8",book,sizeof book)!=ESP_OK ||
                      nvs_set_u8(store,"muse_group",atomic_load(&group_join))!=ESP_OK || nvs_set_u8(store,"snap",snap_hold)!=ESP_OK || nvs_set_u8(store,"grid",atomic_load(&grid))!=ESP_OK)) ||
                      nvs_set_u32(store,"prefs",value)!=ESP_OK || nvs_commit(store)!=ESP_OK;
            if(!save_error){saved=value;dirty=songs_dirty=false;}
            save_due=now+5000000;
        }
        if(!asleep&&bsp_lvgl_lock(10)){render_muse(u,now);bsp_lvgl_unlock();}
        static bool reported;
        if(!reported&&now>3000000&&!u.playing){
            reported=true;
            ESP_LOGI("Das Clock","idle heap %u low %u largest %u main stack %u",
                (unsigned)esp_get_free_heap_size(),(unsigned)esp_get_minimum_free_heap_size(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),(unsigned)uxTaskGetStackHighWaterMark(NULL));
        }
    }
}




