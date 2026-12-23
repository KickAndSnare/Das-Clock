"""Compile the production transport loop against a deterministic BLE/time double."""
from pathlib import Path
import subprocess, sys, tempfile
root = Path(__file__).resolve().parent
code = (root / "main/main.c").read_text(encoding="utf8")
def section(a,b):
    return code[code.index(a):code.index(b,code.index(a))]
mock = r'''
#include "clock.h"
#include <stdlib.h>
#include <stdatomic.h>
#include <assert.h>
#include <stdio.h>
#define N 4
#define ESP_ERROR_CHECK(x) assert((x)==0)
typedef int ble_addr_t;
typedef int esp_timer_handle_t;
struct ble_npl_event {int unused;};
static int64_t now;
static unsigned calls[4], lengths[4];
static int failure=-1;
static uint8_t packets[4][5];
static int64_t esp_timer_get_time(void){return now;}
static int ble_gattc_write_no_rsp_flat(int h,int attr,uint8_t *p,int n){
    assert(h>=0 && h<N && attr==42);
    memcpy(packets[h],p,n); lengths[h]=n; calls[h]++; now+=15;
    return h==failure;
}
static void esp_timer_stop(int h){}
static int esp_timer_start_once(int h,int64_t us){assert(us>0);return 0;}
static bool ble_gap_disc_active(void){return false;}
static void ble_gap_disc_cancel(void){}
static atomic_int auto_link,scan_window;
static void link_work(void){}
static void scan(void){}
static void publish(void){}
'''
mock += section("typedef struct {","static int64_t retry_at")
mock += section("static int ready(","static void publish(")
mock += section("static bool distribute(","static void on_sync(")
mock += r'''
int main(void){
    for(int i=0;i<N;i++) devices[i]=(peer){.conn=i,.attr=42,.used=true};
    toggle=1;
    run(NULL);
    assert(playing && span==60);
    for(int i=0;i<N;i++) assert(lengths[i]==5 && packets[i][2]==0xfa && packets[i][4]==0xf8);
    for(int j=0;j<10000;j++){
        now=t.due+j%91;
        if(j==5000) delta=800;
        run(NULL);
        for(int i=0;i<N;i++){
            assert(calls[i]==j+2 && lengths[i]==3 && packets[i][2]==0xf8);
            assert(!memcmp(packets[0],packets[i],3));
        }
    }
    assert(t.bpm==12800 && worst==90);
    devices[2]=(peer){0};
    now=t.due; run(NULL);
    assert(playing && calls[2]==10001 && calls[3]==10002);
    failure=1; now=t.due; run(NULL);
    assert(!playing && missed && stops==2);
    failure=-1;
    while(stops){now=stop_due;run(NULL);}
    assert(packets[3][2]==0xfc);
    toggle=1; run(NULL);
    now=t.due+30000; run(NULL);
    assert(!playing && missed && packets[0][2]==0xfc);
    while(stops){now=stop_due;run(NULL);}
    group_join=0;grid=2;
    devices[0].serial=100;devices[1].serial=101;
    request[0]=100;run(NULL);
    assert(playing && devices[0].active && !devices[1].active && t.pulse==1);
    for(int g=0;g<7;g++){
        grid=g;
        unsigned q=steps[g];
        for(int k=0;k<2;k++){
            unsigned before=calls[1];
            request[1]=101;run(NULL);
            assert(devices[1].boundary==q);
            while(t.pulse%q!=0){
                now=t.due;run(NULL);
                assert(devices[1].active==k);
                assert(calls[1]>before && lengths[1]==3 && packets[1][2]==0xf8);
                assert(!memcmp(packets[0],packets[1],3));
            }
            now=t.due;run(NULL);
            assert(devices[1].active!=k && !devices[1].boundary);
            assert(packets[1][2]==(k?0xfc:0xfa));
            assert(lengths[1]==5 && packets[1][4]==0xf8 && packets[0][2]==0xf8);
        }
    }
    request[1]=101;run(NULL);request[1]=101;run(NULL);
    assert(!devices[1].boundary);
    request[1]=99;run(NULL);assert(!devices[1].boundary);
    grid=2;
    for(int j=0;j<200;j++){
        request[1]=101;run(NULL);
        unsigned old=calls[1];
        unsigned wait=(96-t.pulse%96)%96+1;
        for(unsigned m=0;m<wait;m++){
            if(m==2) delta=(j%2)?-800:800;
            now=t.due;run(NULL);
            assert(playing && packets[0][2]==0xf8 && lengths[0]==3);
            assert(packets[1][0]==packets[0][0] && packets[1][1]==packets[0][1]);
            if(m+1==wait){
                assert(lengths[1]==5 && packets[1][2]==(j%2?0xfc:0xfa));
                assert(packets[1][4]==0xf8 && (t.pulse-1)%96==0);
            }else assert(lengths[1]==3 && packets[1][2]==0xf8);
        }
        assert(calls[1]-old==wait);
    }
    request[1]=101;run(NULL);
    while(!devices[1].active){now=t.due;run(NULL);}
    align_request=2;run(NULL);assert(align_pending);
    while(t.pulse%96){now=t.due;run(NULL);}
    unsigned checkpoint=t.pulse;now=t.due;run(NULL);
    assert(checkpoint>=96 && t.pulse==checkpoint+1 && !align_pending && packets[0][2]==0xfa);
    puts("PASS group restart retains global bar");
    align_request=1;run(NULL);assert(align_pending);
    align_request=1;run(NULL);assert(!align_pending);
    align_request=1;run(NULL);
    while(t.pulse%96){now=t.due;run(NULL);assert(packets[0][2]==0xf8);}
    now=t.due;run(NULL);
    assert(!align_pending && t.pulse==1 && packets[0][2]==0xfa && packets[1][2]==0xfa);
    assert(!memcmp(packets[0],packets[1],5) && packets[3][2]==0xfc && !devices[3].active);
    align_request=1;run(NULL);
    toggle=1;run(NULL);assert(!playing && !align_pending);
    while(stops){now=stop_due;run(NULL);}
    devices[2]=(peer){.conn=2,.attr=42,.used=true,.serial=102};
    devices[3].serial=103;
    group_join=1;toggle=1;run(NULL);
    for(int j=0;j<100;j++){
        unsigned slot=j%4;
        grid=2+j%5;
        for(int enter=0;enter<2;enter++){
            request[slot]=100+slot;run(NULL);
            unsigned count=calls[slot];
            unsigned q=steps[grid],wait=(q-t.pulse%q)%q+1;
            for(unsigned k=0;k<wait;k++){
                unsigned before=t.pulse;
                now=t.due;run(NULL);
                assert(playing && t.pulse==before+1);
                for(int i=0;i<N;i++){
                    if(k+1<wait) assert(packets[i][2]==0xf8);
                    else if(enter) assert(lengths[i]==5 && packets[i][2]==0xfa && !memcmp(packets[0],packets[i],5));
                    else assert(packets[i][2]==(i==slot?0xfc:0xf8));
                }
            }
            assert(calls[slot]==count+wait);
        }
    }
    grid=2;request[3]=103;run(NULL);while(devices[3].active){now=t.due;run(NULL);}
    request[3]=103;request[1]=101;run(NULL);
    while(!devices[3].active){now=t.due;run(NULL);}
    assert(packets[1][2]==0xfc && packets[0][2]==0xfa && packets[3][2]==0xfa);
    grid=1;request[1]=101;run(NULL);while(!devices[1].active){now=t.due;run(NULL);}
    assert(packets[0][2]==0xf8 && packets[1][2]==0xfa);
    delta=37;run(NULL);assert(t.bpm%100==37);
    unsigned base=t.bpm, pulse=t.pulse;
    int64_t prev=t.due;
    now=t.due-5000;nudge=400;run(NULL);
    assert(t.due<prev && t.pulse==pulse && rate(&t)==base+400);
    now+=1000;nudge=0;run(NULL);
    assert(t.due<prev && rate(&t)==base && t.pulse==pulse);
    int offsets[]={-100,100,-400,400,-800,800};
    for(int k=0;k<6;k++){
        int dir=offsets[k];
        nudge=dir;run(NULL);
        int64_t first=t.due;
        for(int j=0;j<96;j++){
            now=t.due;run(NULL);
            assert(t.bpm==base && rate(&t)==base+dir && t.pulse==++pulse);
            for(int i=0;i<N;i++)assert(lengths[i]==3 && packets[i][2]==0xf8 && !memcmp(packets[i],packets[0],3));
        }
        assert(t.due-first==24000000000LL/(base+dir));
        nudge=0;run(NULL);assert(rate(&t)==base && t.pulse==pulse);
    }
    queued_speed=13245;
    while(t.pulse%96){now=t.due;run(NULL);assert(t.bpm==base);}
    now=t.due;run(NULL);assert(t.bpm==13245 && !queued_speed && playing);
    for(int i=0;i<4;i++)assert(lengths[i]==3 && packets[i][2]==0xf8);
    for(int bars=4;bars<=16;bars*=2){
        unsigned orig=t.bpm,target=bars==8?8811:bars==16?24000:17777;
        queued_speed=target|(bars<<16);
        while(t.pulse%96){now=t.due;run(NULL);assert(t.bpm==orig);}
        for(int k=0;k<=96*bars;k++){
            now=t.due;run(NULL);
            int expected=orig+((int)target-(int)orig)*k/(bars*96);
            assert(abs((int)t.bpm-expected)<=1 && remaining==bars*96-k && playing && t.due>now);
            for(int i=0;i<4;i++)assert(lengths[i]==3 && packets[i][2]==0xf8);
        }
        assert(t.bpm==target && !destination);
    }
    queued_speed=11200|(16<<16);
    while(!remaining){now=t.due;run(NULL);}
    now=t.due;run(NULL);base=t.bpm;queued_speed=-1;run(NULL);
    assert(t.bpm==base && !remaining);
    puts("PASS 4/8/16 bar ramps, per-pulse linearity, bounds, cancel, 4 synced transports");
    base=t.bpm;queued_speed=12300;
    nudge=400;toggle=1;run(NULL);assert(!queued_speed && !playing && !nudge && !t.bend && t.bpm==base);
    timeline edge={.bpm=4000,.bend=-400};assert(rate(&edge)==4000);
    edge.bpm=24000;edge.bend=400;assert(rate(&edge)==24000);
    puts("PASS: DJ sub-pulse, 4-link +/-1,4,8 hold, release, no restart, bounds, stop");
    puts("PASS: 100 group rejoin cycles, every slot, simultaneous exit and join, beat isolation");
    puts("PASS: 100 rejoin/exit cycles, warm clocks, tempo change, manual bar reset, cancellation");
    puts("PASS: solo, 7 join/leave grids, cancellation, stale link guard, master stop");
    puts("PASS: 4 simulated links, 10000 clocks, tempo change, removal, write failure, deadline overrun");
}
'''
with tempfile.TemporaryDirectory() as d:
    src = Path(d)/"simulation.c"
    src.write_text(mock, encoding="utf8")
    exe=Path(d)/"simulation.exe"
    subprocess.run([*sys.argv[1:],"-std=c11","-I",str(root/"main"),str(src),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)


