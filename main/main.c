#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "bsp_display.h"
#include "bsp_button.h"
#include "lvgl.h"
#include "clock.h"

#define N 4
#define TAG "Das Clock"
static const ble_uuid128_t midi_service = BLE_UUID128_INIT(
    0x00,0xc7,0xc4,0x4e,0xe3,0x6c,0x51,0xa7,0x33,0x4b,0xe8,0xed,0x5a,0x0e,0xb8,0x03);
static const ble_uuid128_t midi_char = BLE_UUID128_INIT(
    0xf3,0x6b,0x10,0x9d,0x66,0xf2,0xa9,0xa1,0x12,0x41,0x68,0x38,0xdb,0xe5,0x72,0x77);
typedef struct {
    ble_addr_t addr;
    uint16_t conn, attr, interval;
    bool used, active;
    unsigned serial, boundary;
} peer;
static peer devices[N];
static uint8_t own;
static bool joining, playing, synced;
static timeline t = {.bpm=12000};
static esp_timer_handle_t alarm_timer;
static struct ble_npl_event work;
static atomic_int queued_speed;
#include "ramp.h"
static atomic_int delta, toggle, nudge;
static unsigned generation;
static atomic_uint request[N], grid;
static atomic_int align_request;
static atomic_int group_join=0;
static bool align_pending,keep_bar;
static const unsigned steps[]={1,24,96,192,384,768,1536};
static unsigned missed, worst, span;
static int64_t retry_at;
static ble_addr_t failed;
static int64_t cooldown;
static struct {
    unsigned bpm, live_bpm, pulse, missed, worst, span;
    uint16_t id[N], interval[N];
    bool playing, joining, synced, aligning;
    int count;
    ble_addr_t addr[N];
    unsigned serial[N];
    bool active[N],pending[N];
} ui;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
#include "peers.inc"
static int gap(struct ble_gap_event *,void *);
static void wake(void *arg) {
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &work);
}
static int ready(void) {
    int n=0;
    for(int i=0;i<N;i++) n+=!!devices[i].attr;
    return n;
}
static void publish(void) {
    portENTER_CRITICAL(&lock);
    ui.bpm=t.bpm; ui.live_bpm=playing?rate(&t):t.bpm; ui.pulse=t.pulse; ui.playing=playing; ui.joining=joining;
    ui.aligning=align_pending; ui.synced=synced; ui.count=ready(); ui.missed=missed; ui.worst=worst; ui.span=span;
    for(int i=0;i<N;i++){
        peer *p=&devices[i];
        ui.addr[i]=p->addr;
        ui.serial[i]=p->serial;
        ui.active[i]=p->active;
        ui.pending[i]=p->boundary!=0;
        ui.interval[i]=p->attr?p->interval:0;
        ui.id[i]=(p->addr.val[1]<<8)|p->addr.val[0];
    }
    portEXIT_CRITICAL(&lock);
}
static void reject(peer *p) {
    failed=p->addr;
    cooldown=esp_timer_get_time()+8000000;
    ble_gap_terminate(p->conn,BLE_ERR_REM_USER_CONN_TERM);
}
static int characteristic(uint16_t h,const struct ble_gatt_error *e,
                          const struct ble_gatt_chr *c,void *arg) {
    peer *p=arg;
    if(!p->used || p->conn!=h) return 0;
    if(!e->status && (c->properties & BLE_GATT_CHR_PROP_WRITE_NO_RSP)){
        p->serial=++generation; p->attr=c->val_handle; trusted(p->addr);
        joining=false;
        ESP_LOGI(TAG,"ready slot %d interval %u x 1.25ms",(int)(p-devices)+1,p->interval);
        wake(NULL);
        return 1;
    }
    if(e->status && !p->attr) reject(p);
    return 0;
}
static int service(uint16_t h,const struct ble_gatt_error *e,
                   const struct ble_gatt_svc *s,void *arg) {
    peer *p=arg;
    if(!p->used || p->conn!=h) return 0;
    if(!e->status){
        if(ble_gattc_disc_chrs_by_uuid(h,s->start_handle,s->end_handle,
                                      &midi_char.u,characteristic,p)) reject(p);
        return 1;
    }
    reject(p);
    return 0;
}
static void scan(void) {
    if(esp_timer_get_time()>until_scan)return;
    if(!synced || playing || joining || ready()==N || ble_gap_disc_active()
       || esp_timer_get_time()<retry_at) return;
    struct ble_gap_disc_params params={.itvl=96,.window=48,.filter_duplicates=0};
    int rc=ble_gap_disc(own,3000,&params,gap,NULL);
    if(rc) retry_at=esp_timer_get_time()+500000;
}
static int gap(struct ble_gap_event *ev,void *arg) {
    struct ble_gap_conn_desc desc;
    switch(ev->type){
    case BLE_GAP_EVENT_DISC: {
        if(playing || joining || ready()==N || esp_timer_get_time()>until_scan) return 0;
        struct ble_hs_adv_fields fields;
        if(ble_hs_adv_parse_fields(&fields,ev->disc.data,ev->disc.length_data)
           || !target_name(fields.name,fields.name_len)) return 0;
        ble_addr_t a=ev->disc.addr;
        if(esp_timer_get_time()<cooldown && !ble_addr_cmp(&a,&failed)) return 0;
        for(int i=0;i<N;i++)
            if(devices[i].used && !ble_addr_cmp(&a,&devices[i].addr)) return 0;
        if(!observe(a))return 0;
        if(ble_gap_disc_cancel()) break;
        // Request 7.5 to 15 ms, no skipped connection events.
        struct ble_gap_conn_params cp={.scan_itvl=32,.scan_window=32,
            .itvl_min=6,.itvl_max=12,.latency=0,.supervision_timeout=200};
        failed=a;
        joining=!ble_gap_connect(own,&a,4500,&cp,gap,NULL);
        if(!joining) cooldown=esp_timer_get_time()+2000000;
        break;
    }
    case BLE_GAP_EVENT_CONNECT: {
        if(ev->connect.status || ble_gap_conn_find(ev->connect.conn_handle,&desc)){
            joining=false; cooldown=esp_timer_get_time()+3000000; break;
        }
        for(int i=0;i<N;i++) if(!devices[i].used){
            peer *p=&devices[i];
            *p=(peer){.used=true,.addr=desc.peer_ota_addr,.conn=desc.conn_handle,
                      .interval=desc.conn_itvl};
            if(ble_gattc_disc_svc_by_uuid(p->conn,&midi_service.u,service,p)) reject(p);
            break;
        }
        break;
    }
    case BLE_GAP_EVENT_DISCONNECT:
        for(int i=0;i<N;i++){
            peer *p=&devices[i];
            if(p->used && p->conn==ev->disconnect.conn.conn_handle){
                if(!p->attr) joining=false;
                else if(playing) missed++;
                else if(auto_link)scan_window=10;
                *p=(peer){0};
            }
        }
        if(!ready()){playing=align_pending=false;if(auto_link)scan_window=10;}
        break;
    case BLE_GAP_EVENT_CONN_UPDATE:
        if(!ble_gap_conn_find(ev->conn_update.conn_handle,&desc))
            for(int i=0;i<N;i++)
                if(devices[i].used && devices[i].conn==desc.conn_handle)
                    devices[i].interval=desc.conn_itvl;
        break;
    default: return 0;
    }
    wake(NULL);
    return 0;
}

// All BLE state and timeline operations run on the NimBLE host queue.
static bool distribute(uint8_t command, bool tick) {
    uint8_t payload[5];
    int64_t start=esp_timer_get_time();
    
    bool ok=true;
    // Resolve the entire boundary before writing to any link. A late slot
    // joining must also affect earlier slots in the same dispatch.
    bool changed[N]={false};
    bool group=false;
    if(tick && !command){
        for(int i=0;i<N;i++){
            peer *p=&devices[i];
            unsigned q=p->boundary;
            if(!p->attr || !q || t.pulse%q) continue;
            p->boundary=0;
            p->active=!p->active;
            changed[i]=true;
            // Sub-bar grids never restart other sequencers mid-bar.
            if(p->active && q>=96 && atomic_load(&group_join)) group=true;
        }
    }
    for(int i=0;i<N;i++){
        peer *p=&devices[i];
        if(!p->attr) continue;
        uint8_t msg=command;
        if(tick){
            if(p->active) msg=(command==0xfa || changed[i] || group)?0xfa:0;
            else msg=(command==0xfa || changed[i])?0xfc:0;
        }
        unsigned len=encode(payload,tick?t.due:start,msg,tick);
        if(ble_gattc_write_no_rsp_flat(p->conn,p->attr,payload,len)){
            ok=false; missed++;
        }
    }
    unsigned elapsed=esp_timer_get_time()-start;
    if(elapsed>span) span=elapsed;
    return ok;
}
static int stops;
static int64_t stop_due;
static void halt(void) {
    playing=align_pending=false;
    cancel_fade();atomic_store(&queued_speed,0);
    atomic_store(&nudge,0);t.bend=0;
    for(int i=0;i<N;i++){devices[i].active=false; devices[i].boundary=0;}
    if(auto_link)scan_window=10;
    stops=3;
    stop_due=esp_timer_get_time();
}
static void run(struct ble_npl_event *ev) {
    esp_timer_stop(alarm_timer);
    if(!playing){cancel_fade();atomic_store(&queued_speed,0);atomic_store(&nudge,0);t.bend=0;}
    else pitch_bend(&t,atomic_load(&nudge),esp_timer_get_time());
    int d=atomic_exchange(&delta,0);
    int cancel=-1;
    if(atomic_compare_exchange_strong(&queued_speed,&cancel,0))cancel_fade();
    if(d){cancel_fade();atomic_store(&queued_speed,0);tempo(&t,d);}
    bool start=false;
    int solo=-1;
    int ar=atomic_exchange(&align_request,0);
    if(ar)keep_bar=ar==2;
    if(ar && playing)
        align_pending=!align_pending;
    for(int i=0;i<N;i++){
        unsigned token=atomic_exchange(&request[i],0);
        peer *p=&devices[i];
        if(!token || token!=p->serial || !p->attr || stops) continue;
        if(!playing) solo=i;
        else p->boundary=p->boundary?0:steps[atomic_load(&grid)];
    }
    if(atomic_exchange(&toggle,0) || solo>=0){
        if(playing) halt();
        else if(ready() && !joining && !stops){
            if(ble_gap_disc_active()) ble_gap_disc_cancel();
            missed=worst=span=0;
            t.pulse=t.frac=0;
            t.due=esp_timer_get_time();
            for(int i=0;i<N;i++){
                devices[i].active=devices[i].attr && (solo<0 || solo==i);
                devices[i].boundary=0;
            }
            playing=start=true;
        }
    }
    int64_t now=esp_timer_get_time();
    if(playing && now>=t.due){
        ramp_tick(&t);
        // Manual bar-one reset: explicitly restart only the current ensemble.
        // No extra clock, no rescheduling, no automatic restart on individual joins.
        if(align_pending && t.pulse%96==0){
            align_pending=false;
            for(int i=0;i<N;i++) devices[i].boundary=0;
            if(!keep_bar)t.pulse=0;
            start=true;
        }
        unsigned late=now-t.due;
        if(late>worst) worst=late;
        // Stop on a missed deadline instead of sending a burst of clocks.
        if(late>=250000000u/rate(&t) || !distribute(start?0xfa:0,true)){
            if(late>=250000000u/rate(&t)) missed++;
            halt();
        } else advance(&t);
    }
    if(stops && esp_timer_get_time()>=stop_due){
        distribute(0xfc,false);
        stops--;
        stop_due=esp_timer_get_time()+20000;
    }
    if(!playing && !stops){link_work();scan();}
    publish();
    int64_t wait=playing?t.due-esp_timer_get_time():
                 stops?stop_due-esp_timer_get_time():200000;
    ESP_ERROR_CHECK(esp_timer_start_once(alarm_timer,wait<20?20:wait));
}
static void on_sync(void) {
    synced=ble_hs_util_ensure_addr(0)==0 && !ble_hs_id_infer_auto(0,&own);
    wake(NULL);
}
static void reset(int reason) {
    synced=joining=playing=align_pending=false;
    cancel_fade();atomic_store(&queued_speed,0);
    atomic_store(&nudge,0);t.bend=0;
    memset(devices,0,sizeof devices);
    stops=0;
    missed++;
    publish();
}
static void host(void *arg) {
    nimble_port_run();
    nimble_port_freertos_deinit();
}
#include "panel.inc"




