enum {HOME,MENU,TOOLS,SETUP,TAP,INFO,CONTROL,NAMES,EDIT,DJ,SOURCE,BANK,LAUNCH,SONGS,VISION,DETECT,SOUND,SYNTH,TUNE,CHORD,SCALE};
static int page,row,battery=-1;
static prefs pref;
static taps rhythm;
static unsigned tapped;
static bool from_tools;
static nvs_handle_t store;
static uint32_t saved;
static bool save_error,dirty,snap_hold;
static int64_t save_due;
static QueueHandle_t input;
typedef struct {bsp_btn_t b; bsp_btn_ev_t event; int64_t at;} press;
static void key(bsp_btn_t b,bsp_btn_ev_t event,void *arg){
    if(event!=BSP_BTN_PRESS && event!=BSP_BTN_RELEASE && event!=BSP_BTN_LONG) return;
    press k={b,event,esp_timer_get_time()};
    xQueueSend(input,&k,0);
}
typedef struct {ble_addr_t addr; char name[25];} alias;
static alias book[16],draft;
static int pos,slot;
static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-./+_";
static int find_name(ble_addr_t addr){
    int empty=-1;
    for(int i=0;i<16;i++){
        if(!book[i].name[0]){if(empty<0) empty=i;}
        else if(!ble_addr_cmp(&book[i].addr,&addr)) return i;
    }
    return empty;
}
static void go(int dest,int selected){
    page=dest;row=selected;
}
static void edit_name(ble_addr_t a){
    slot=find_name(a);
    if(slot<0) return;
    draft=(alias){.addr=a};
    snprintf(draft.name,sizeof draft.name,"%-8.24s",book[slot].name);
    pos=0;page=EDIT;
}
static void commit_name(void){
    int end=strlen(draft.name);
    while(end && draft.name[end-1]==' ') draft.name[--end]=0;
    book[slot]=draft;
    dirty=true; page=NAMES;
}
static void adjust(int direction,bool tens){
    portENTER_CRITICAL(&lock);
    int b=ui.bpm;
    portEXIT_CRITICAL(&lock);
    int d=direction*100;
    if(tens) d=(direction>0?(b/1000+1)*1000:((b-1)/1000)*1000)-b;
    atomic_fetch_add(&delta,d);wake(NULL);
}
static int repeating=-1;
static int64_t next_repeat,repeat_start;
static bool consumed[3];
static unsigned dj_mode;
enum { DJ_NORMAL, DJ_FINE, DJ_WIDE, DJ_ONE, DJ_TENTH, DJ_HUNDREDTH, DJ_SNAP, DJ_TEN, DJ_COUNT };
// Hundredths of BPM. The first three modes only bend the running clock.
static const int increments[DJ_COUNT]={400,100,800,100,10,1,0};
static void trim_dj(int b){
    if(dj_mode==DJ_TEN){adjust(b==BSP_BTN_UP?1:-1,true);return;} if(dj_mode==DJ_SNAP){
        portENTER_CRITICAL(&lock);
        int base=ui.bpm;
        portEXIT_CRITICAL(&lock);
        int target=(b==BSP_BTN_UP?base/100+1:(base-1)/100)*100;
        atomic_fetch_add(&delta,target-base);
        wake(NULL);
        return;
    }
    atomic_fetch_add(&delta,(b==BSP_BTN_UP?1:-1)*increments[dj_mode]);
    wake(NULL);
}
static void choose(int b);
static int64_t tap_down;
static int dj_key=-1,up_samples;
static void release_dj(void){
    dj_key=-1;
    if(atomic_exchange(&nudge,0)) wake(NULL);
}
static void back(void){
    repeating=-1;
    switch(page){
    case HOME: go(MENU,0); break;
    case MENU: go(HOME,0); break;
    case TOOLS: go(MENU,4); break;
    case SETUP: go(MENU,5); break;
    case CONTROL: go(TOOLS,0); break;
    case DJ: release_dj(); go(MENU,0); break;
    case BANK: go(MENU,6); break;
    case SOURCE: if(from_tools)go(TOOLS,2);else go(MENU,3);break;
    case TAP: go(SOURCE,0); break;
    case INFO: go(TOOLS,3); break;
    case NAMES: go(SETUP,3); break;
    case EDIT: page=NAMES; break;
    }
}
static void periodic(int64_t now){
    if(page==DJ && dj_key>=0){
        // Read the BSP ladder to avoid adding its full release debounce to short taps.
        int mv=bsp_button_read_mv();
        up_samples=mv>=BSP_BTN_MV_RELEASED_MIN?up_samples+1:0;
        if(up_samples>=2 || !atomic_load(&nudge)) release_dj();
    }

    if(repeating>=0 && now>=next_repeat){
        if(!bsp_button_still_down(repeating)) return;
        if(page==HOME){
            adjust(repeating==BSP_BTN_UP?1:-1,false);
            next_repeat=now+80000;
        }else if(page==DJ){
            trim_dj(repeating);
            next_repeat=now+(now-repeat_start>=700000?45000:80000);
        }else{
            choose(repeating);
            next_repeat=now+(page==EDIT?85000:165000);
        }
    }
}
static void choose(int b){
    int dir=b==BSP_BTN_UP?-1:1;
    portENTER_CRITICAL(&lock);
    __typeof__(ui) u=ui;
    portEXIT_CRITICAL(&lock);
    if(page==INFO){go(TOOLS,3);return;}
    if(page==TAP){
        if(b==BSP_BTN_DOWN){rhythm=(taps){0};tapped=0;}
        else if(tapped){atomic_store(&delta,(int)tapped*100-(int)u.bpm);wake(NULL);go(HOME,0);}
        return;
    }
    if(page==EDIT){
        if(b==BSP_BTN_OK){
            if(++pos==8) commit_name();
        } else {
            int n=sizeof alphabet-1;
            const char *ch=strchr(alphabet,draft.name[pos]); int k=ch?(int)(ch-alphabet):0;
            draft.name[pos]=alphabet[(k-dir+n)%n];
        }
        return;
    }
    int size=page==MENU?7:page==SOURCE?2:page==BANK||page==NAMES?5:6;
    if(b!=BSP_BTN_OK){row=(row+size+dir)%size;return;}
    switch(page){
    case MENU:
        dj_mode=DJ_NORMAL;from_tools=false;
        go((int[]){DJ,SONGS,VISION,SOURCE,TOOLS,SETUP,BANK}[row],0);
        break;
    case BANK:go(SOUND+row,0);break;
    case SOURCE:
        rhythm=(taps){0};tapped=0;
        go(row?DETECT:TAP,0);
        break;
    case TOOLS:
        if(row==0) go(CONTROL,0);
        else if(row==1){atomic_store(&grid,(atomic_load(&grid)+1)%7);dirty=true;}
        else if(row==2){from_tools=true;go(SOURCE,0);}
        else if(row==3) go(INFO,0);
        else if(row==4){atomic_store(&group_join,!atomic_load(&group_join));dirty=true;}
        else go(MENU,4);
        break;
    case SETUP:
        if(row==0) pref.en=!pref.en;
        else if(row==1){pref.light=pref.light==100?20:pref.light+20; bsp_display_backlight(pref.light);}
        else if(row==2) pref.beat=!pref.beat;
        else if(row==3) go(NAMES,0); else if(row==4){snap_hold=!snap_hold;dirty=true;} else go(MENU,5);
        break;
    case CONTROL:
        if(row==5) go(TOOLS,0);
        else if(row==4){
            if(u.playing){atomic_store(&align_request,1);wake(NULL);}
        }
        else if(u.interval[row]){
            atomic_store(&request[row],u.serial[row]);wake(NULL);
        }
        break;
    case NAMES:
        if(row==4) go(SETUP,3);
        else if(u.interval[row]) edit_name(u.addr[row]);
        break;
    }
}
static void handle(press k){
    int b=k.b;
    if(b!=BSP_BTN_OK && (page==DJ ? dj_mode>=DJ_ONE :
        page!=INFO && page!=TAP && (page!=HOME || !snap_hold))){
        if(k.event==BSP_BTN_PRESS){
            if(page==DJ) trim_dj(b);
            else if(page==HOME) adjust(b==BSP_BTN_UP?1:-1,false);
            else if(page!=TAP)choose(b);
        }else if(k.event==BSP_BTN_LONG){
            repeating=b;next_repeat=repeat_start=k.at;
        }else repeating=-1;
        return;
    }
    if(page==DJ && b!=BSP_BTN_OK){
        if(k.event==BSP_BTN_PRESS){
            portENTER_CRITICAL(&lock);
            bool playing_now=ui.playing;
            portEXIT_CRITICAL(&lock);
            if(playing_now){
                dj_key=b; up_samples=0;
                atomic_store(&nudge,(b==BSP_BTN_UP?1:-1)*increments[dj_mode]);
                wake(NULL);
            }
        }else if(k.event==BSP_BTN_RELEASE && dj_key==b) release_dj();
        return;
    }
    if(k.event==BSP_BTN_PRESS){
        consumed[b]=false;
        if(page==TAP && b==BSP_BTN_OK) tap_down=k.at;
        return;
    }
    if(k.event==BSP_BTN_RELEASE && repeating==b) repeating=-1;
    if(consumed[b]) return;
    if(k.event==BSP_BTN_LONG){
        consumed[b]=true;
        if(b==BSP_BTN_OK) back();
        else if(page==HOME) adjust(b==BSP_BTN_UP?1:-1,true);
        else if(page!=TAP)choose(b);
        return;
    }
    if(k.event!=BSP_BTN_RELEASE) return;
    if(page==TAP && b==BSP_BTN_OK){
        unsigned bpm=tap(&rhythm,tap_down);
        if(bpm || !rhythm.n)tapped=bpm;
        return;
    }
    if(page==DJ){release_dj();repeating=-1;dj_mode=(dj_mode+1)%DJ_COUNT;return;}
    if(page!=HOME){choose(b);return;}
    if(b==BSP_BTN_OK){atomic_store(&toggle,1);wake(NULL);}
    else adjust(b==BSP_BTN_UP?1:-1,false);
}



