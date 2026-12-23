#include "reel.inc"
typedef __typeof__(ui) Status;
enum screen {LIVE,SWITCH,TRACKS,TEMPO,SETLIST,SONG,STUDIO,DEVICES,DEVICE,SYSTEM,DIAG,TAPPING,TAPMENU,TOOL,PARAM,ASK,NAME};
static int screen_id,sel,menu_at=1,tool_at,dev_at,selected_peer,ratio=1;
static int prev_screen,prev_sel,number,low,high,step,hold=-1,discard=-1;
static int64_t next_key,down_at,touched,note_end,message_end,scan_end;
static int sleep_sec,fast=1;
static bool asleep,long_ok;
static const char *message;
static unsigned local_beat[N],origin_tick[N],last_pulse;
static bool was_active[N],was_aligning;
static void sync_view(Status *u){
    bool reset=u->pulse<last_pulse||(was_aligning&&!u->aligning&&u->pulse%96<=2);
    for(int i=0;i<N;i++){
        unsigned tick=u->pulse?u->pulse-1:0;
        if(!was_active[i]||reset)origin_tick[i]=tick;
        local_beat[i]=1+((tick-origin_tick[i])/24)%16;
        was_active[i]=u->active[i]&&u->playing;
    }
    last_pulse=u->pulse;was_aligning=u->aligning;
}
static identity roster[16],persistent[16];
static int indices[16],count_peers;
static ble_addr_t selected_addr;
static void notify(const char *s){message=s;message_end=esp_timer_get_time()+1200000;}
static void jump(int screen,int index){
    screen_id=screen;sel=index;hold=-1;message_end=0;
    repeating=live_held=-1;
    if(screen!=TOOL&&screen!=NAME){page=screen==TEMPO?DJ:screen==TAPPING?TAP:HOME;layer=VIEW;}
}
static int link_id(Status *u,ble_addr_t a){
    for(int i=0;i<N;i++)if(u->interval[i]&&!ble_addr_cmp(&a,&u->addr[i]))return i;
    return -1;
}
static void refresh_peers(void){
    count_peers=0;
    portENTER_CRITICAL(&lock);memcpy(roster,known,sizeof roster);portEXIT_CRITICAL(&lock);
    for(int i=0;i<16;i++)if(roster[i].state)indices[count_peers++]=i;
    if(screen_id==DEVICES&&sel>count_peers+1)sel=0;
}
static int option_row,initial_value;
static void dialog(int type,int val,int min,int max,int inc){
    prev_screen=screen_id;prev_sel=sel;number=initial_value=val;low=min;high=max;step=inc;jump(type,val-min);
}
static void ask(void){dialog(ASK,0,0,1,1);}
// Map visible choices to the retained tool engine. 20+ are direct actions.
static int action_at(int i){
    switch(page){
    case CHORD:return (int[]){20,0,2,4,3,1}[i];
    case SCALE:return (int[]){20,0,3,2,1}[i];
    case TUNE:return (int[]){2,1,0}[i];
    case SYNTH:return (int[]){0,6,1,2,21,22,3,4,5}[i];
    case SOUND:return (int[]){1,0,2,3,4}[i];
    case VISION:return (int[]){0,4,5,1,2,3}[i];
    default:return i;
    }
}

static int choice_count(void){
    if(screen_id==PARAM){
        if(prev_screen==SONG&&prev_sel==3)return 0;
        return high-low+1;
    }
    if(screen_id!=TOOL||layer!=VALUE)return 0;
    if(page==CHORD||page==SCALE)return item==0?(page==CHORD?NUM(chords):NUM(scales)):item==1?12:item==2&&page==CHORD?key_count(lookup(0)):0;
    if(page==SYNTH)return item==2?11:item==3?3:item==1||item==4?4:0;
    if(page==SOUND)return item==1?5:item==2?3:0;
    if(page==VISION)return item==1?5:item==2?3:item==3?4:0;
    return 0;
}
static int length(void){
    int count=choice_count();if(count)return count;
    switch(screen_id){
    case SWITCH:return 8;case TRACKS:return 8;case SETLIST:return 8;case SONG:return 10;
    case STUDIO:return 7;case DEVICES:return count_peers+2;case DEVICE:return 3;
    case SYSTEM:return 9;case ASK:case TAPMENU:return 2;
    case TOOL:return layer==OPTIONS?(page==SYNTH?9:page==CHORD?6:page==SCALE?5:options_count()):0;
    default:return 0;}
}
static void exit_tool(void){
    silence();audio_page=0;note_end=0;practice_start=0;live_held=-1;
    if(page==VISION)jump(SWITCH,4);else jump(STUDIO,tool_at);
}
static void return_key(void){
    switch(screen_id){
    case LIVE:jump(SWITCH,1);break;
    case SWITCH:jump(LIVE,0);break;
    case TEMPO:release_dj();jump(SWITCH,2);break;
    case SONG:jump(SETLIST,slot_index);break;
    case DEVICE:jump(DEVICES,dev_at);break;
    case DIAG:jump(SYSTEM,7);break;
    case TAPPING:jump(STUDIO,0);break;
    case TAPMENU:jump(TAPPING,0);break;
    case TOOL:if(layer==VIEW)exit_tool();else{shape=cfg.wave;volume=cfg.volume;live_back();sel=option_row;}break;
    case ASK:case PARAM:jump(prev_screen,prev_sel);break;
    case NAME:if(reel.mode){reel.mode=0;reel.focus=reel.at;}else jump(prev_screen,prev_sel);break;
    default:jump(SWITCH,menu_at);break;
    }
}
static void begin_name(bool song){
    prev_screen=screen_id;prev_sel=sel;
    if(!song){edit_name(selected_addr);if(slot<0){notify("FULL");return;}}
    begin_reel(song);jump(NAME,0);
}
static int tap_value(void){return ratio==0?tapped*50:ratio==1?tapped*100:tapped*200;}
static void move_key(int d,int64_t now){
    int n=length();
    if(n){
        sel=wrap(sel+d,n);
        if(screen_id==PARAM)number=sel+low;
        if(screen_id==TOOL&&layer==VALUE){
            edit_value=sel;
            if(page==SYNTH&&item==1)shape=edit_value;
            if(page==SYNTH&&item==2)volume=edit_value;
        }
        return;
    }
    switch(screen_id){
    case LIVE:adjust(-d,false);break;
    case TEMPO:trim_dj(d<0?BSP_BTN_UP:BSP_BTN_DOWN);break;
    case PARAM:number=bound(number-d*step*(fast&&now-down_at>1200000&&high-low>500?10:1),low,high);break;
    case NAME:roll(d,now);break;
    case TAPPING:if(d<0)jump(TAPMENU,0);else ratio=wrap(ratio-1,3);break;
    case TOOL:
        if(page==DETECT&&layer==VIEW&&d<0){live_ok(now);sel=item;}
        else if(layer==VIEW&&(page==VISION||page==SOUND||page==DETECT))change_live(-d);
        else change_live(d);
        break;
    }
}
static void forget_peer(Status *u,bool forget){
    if(u->playing||u->joining){notify("STOP FIRST");return;}
    if(!forget&&u->count>=4&&link_id(u,selected_addr)<0){notify("4 / 4");return;}
    int k=link_id(u,selected_addr);
    portENTER_CRITICAL(&lock);
    int j=find_peer(selected_addr);
    if(j>=0){
        if(forget){known[j].state=0;seen_at[j]=0;if(chosen==j)chosen=-1;}
        else if(k>=0)known[j].state=3;
        else chosen=j;
    }
    portEXIT_CRITICAL(&lock);
    if(j<0){notify("OFFLINE");return;}
    if(forget){int a=find_name(selected_addr);if(a>=0)memset(book+a,0,sizeof *book);dirty=true;}
    if(k>=0)drop_serial=u->serial[k];
    else if(!forget){scan_window=10;scan_end=esp_timer_get_time()+10000000;}
    history_dirty=1;wake(NULL);jump(DEVICES,0);
}
static void confirm_action(Status *u){
    int yes=sel;jump(prev_screen,prev_sel);if(!yes)return;
    if(screen_id==TRACKS&&u->playing){align_request=sel==6?2:1;wake(NULL);}
    if(screen_id==DEVICE)forget_peer(u,true);
    if(screen_id==SETLIST){
        uint8_t initial[8]={19,15,14,7,0,28+slot_index,0,0};
        memcpy(cfg.title[slot_index],initial,8);songs[slot_index]=u->bpm;songs_dirty=true;jump(SONG,0);return;}
    if(screen_id==SONG){
        int i=slot_index;
        if(sel==9){songs[i]=cfg.bars[i]=0;memset(cfg.title[i],0,8);}
        if(sel==7){songs[move_step]=songs[i];cfg.bars[move_step]=cfg.bars[i];memcpy(cfg.title[move_step],cfg.title[i],8);}
        if(sel==4)songs[i]=u->bpm;
        songs_dirty=true;jump(SETLIST,i);
    }
    if(screen_id==SYSTEM){
        if(u->playing){notify("STOP FIRST");return;}
        pref=unpack(0);cfg=(preferences){.phrase=2,.warn=1,.volume=4,.ref=10,.octave=2};
        shape=0;volume=4;voice_key=60;grid=2;group_join=0;auto_link=1;monitor_enabled=0;fast=1;sleep_sec=0;
        dirty=songs_dirty=true;bsp_display_backlight(pref.light);set_speed(12000);jump(LIVE,0);
    }
}
static void apply_number(void){
    int v=number;jump(prev_screen,prev_sel);
    if(screen_id==TRACKS){grid=v;dirty=true;}
    if(screen_id==SYSTEM){
        if(sel==1){volume=cfg.volume=v;songs_dirty=true;}
        if(sel==2){pref.light=v*10;bsp_display_backlight(pref.light);}
        if(sel==3)sleep_sec=(int[]){0,15,30,60}[v];
        dirty=true;
    }
    if(screen_id==SONG){
        int i=slot_index;
        if(sel==3)songs[i]=v;
        if(sel==5)cfg.bars[i]=v;
        if(sel==6)cfg.beat_step=v;
        if(sel==7&&v!=i){move_step=v;ask();}
        if(sel==8){
            while(i!=v){
                int j=i+(v>i?1:-1);
                uint8_t tmp[8];memcpy(tmp,cfg.title[j],8);memcpy(cfg.title[j],cfg.title[i],8);memcpy(cfg.title[i],tmp,8);
                int b=cfg.bars[j],t=songs[j];cfg.bars[j]=cfg.bars[i];songs[j]=songs[i];cfg.bars[i]=b;songs[i]=t;i=j;
            }
            slot_index=v;jump(SETLIST,v);
        }
        songs_dirty=true;
    }
}
static void select_key(Status *u,int64_t now){
    int i=sel;
    switch(screen_id){
    case LIVE:
        if(!u->playing&&!u->count){notify(TXT("设备菜单连接 FM-1","Connect via Devices"));break;}
        toggle=1;wake(NULL);break;
    case SWITCH:
        if(i)menu_at=i;
        if(i==4){page=VISION;enter_app();}
        dj_mode=0;jump((int[]){LIVE,TRACKS,TEMPO,SETLIST,TOOL,STUDIO,DEVICES,SYSTEM}[i],i==3?slot_index:0);break;
    case TRACKS:
        if(i<4){if(u->interval[i]){request[i]=u->serial[i];wake(NULL);}else notify("OFFLINE");}
        else if(i==4)dialog(PARAM,grid,0,6,1);
        else if(i==7){group_join=!group_join;dirty=true;}
        else if(!u->playing)notify("STOP");
        else if(u->aligning){align_request=1;wake(NULL);}
        else ask();
        break;
    case TEMPO:release_dj();dj_mode=(dj_mode+1)%DJ_COUNT;break;
    case SETLIST:slot_index=i;if(songs[i])jump(SONG,0);else ask();break;
    case SONG:{
        int j=slot_index;
        switch(i){
        case 0:if(queued_speed>0||remaining){queued_speed=-1;wake(NULL);}else{item=0;slot_menu(u->playing,u->bpm);}jump(SETLIST,j);break;
        case 1:set_speed(songs[j]);jump(SETLIST,j);break;
        case 2:begin_name(true);break;
        case 3:dialog(PARAM,songs[j],4000,24000,stepsizes[cfg.beat_step]);break;
        case 4:case 9:ask();break;
        case 5:dialog(PARAM,cfg.bars[j],0,3,1);break;
        case 6:dialog(PARAM,cfg.beat_step,0,3,1);break;
        default:dialog(PARAM,j,0,7,1);break;
        }break;}
    case STUDIO:
        tool_at=i;
        if(!i){rhythm=(taps){0};tapped=0;ratio=1;jump(TAPPING,0);}
        else{page=(int[]){0,DETECT,SOUND,TUNE,SYNTH,CHORD,SCALE}[i];enter_app();jump(TOOL,0);}break;
    case TAPPING:{unsigned b=tap(&rhythm,tap_down);if(b||!rhythm.n)tapped=b;break;}
    case TAPMENU:
        if(i){rhythm=(taps){0};tapped=0;ratio=1;jump(TAPPING,0);}
        else if(tap_value()>=4000&&tap_value()<=24000){set_speed(tap_value());jump(STUDIO,0);}else notify("40 - 240 BPM");
        break;
    case TOOL:
        if(layer==OPTIONS){
            option_row=sel;
            item=action_at(sel);
            if(page==VISION&&item==5&&u->playing){notify("STOP FIRST");break;}
            if(item==20){
                int w=page==SCALE,n=key_count(lookup(w));
                silence();note=lookup_note(w,0);
                for(int j=0;j<n;j++)chord_notes[j]=lookup_note(w,j);
                chord_count=n;gate=1;audio_page=SYNTH;note_end=now+900000;layer=VIEW;break;
            }
            if(item==21||item==22){
                voice_key=bound(voice_key+(item==21?12:-12),36,84);note=voice_key;
                cfg.octave=bound(voice_key/12-3,0,3);songs_dirty=true;layer=VIEW;break;
            }
            if(page==SYNTH&&item==6){gate=1;note_end=now+600000;layer=VIEW;break;}
            if(page==SYNTH&&item==0)note_end=0;
            if(page==DETECT&&item==0&&!detected_tempo()){notify("-- BPM");break;}
        }
        bool accepting=layer==VALUE;
        live_ok(now);
        if(layer==OPTIONS)sel=0;
        if(layer==VALUE){sel=initial_value=edit_value;}
        if(accepting){layer=OPTIONS;sel=option_row;}
        if(page==HOME)jump(STUDIO,1);
        break;
    case DEVICES:
        if(i==0){
            if(u->playing)notify("STOP FIRST");
            else{scan_window=10;scan_end=now+10000000;wake(NULL);}
        }else if(i==count_peers+1){auto_link=!auto_link;dirty=true;}
        else{dev_at=i;selected_peer=indices[i-1];selected_addr=roster[selected_peer].a;jump(DEVICE,0);}
        break;
    case DEVICE:if(i==0)forget_peer(u,false);else if(i==1)begin_name(false);else ask();break;
    case SYSTEM:
        if(!i){pref.en=!pref.en;jump(LIVE,0);}
        if(i==1)dialog(PARAM,cfg.volume,0,10,1);
        if(i==2)dialog(PARAM,pref.light/10,2,10,1);
        if(i==3)dialog(PARAM,sleep_sec==60?3:sleep_sec/15,0,3,1);
        if(i==4)pref.beat=!pref.beat;
        if(i==5){fast=!fast;dirty=true;}
        if(i==6){monitor_enabled=!monitor_enabled;dirty=true;}
        if(i==7)jump(DIAG,0);
        if(i==8)ask();
        break;
    case DIAG:return_key();break;
    case ASK:confirm_action(u);break;
    case PARAM:apply_number();break;
    case NAME:{
        int r=reel_ok();if(!r)break;
        if(r>0){
            int used=0;for(int j=0;j<8;j++)used|=reel.data[j];
            if(!used){notify(TXT("名称不能为空","Empty name"));break;}
            if(reel.song){memcpy(cfg.title[slot_index],reel.data,8);songs_dirty=true;}
            else{title_text(draft.name,reel.data);commit_name();}
        }
        jump(prev_screen,prev_sel);break;}
    }
}
static void key_event(press k,Status *u){
    int b=k.b;touched=k.at;
    if(asleep){asleep=false;bsp_display_backlight(pref.light);discard=b;}
    if(discard==b){if(k.event==BSP_BTN_RELEASE)discard=-1;return;}
    if(b==BSP_BTN_OK){
        if(k.event==BSP_BTN_PRESS){long_ok=false;tap_down=k.at;}
        if(k.event==BSP_BTN_LONG){long_ok=true;return_key();}
        if(k.event==BSP_BTN_RELEASE&&!long_ok)select_key(u,k.at);
    }else if(screen_id==TEMPO&&dj_mode<DJ_ONE)dispatch_key(k);
    else if(k.event==BSP_BTN_PRESS){
        down_at=k.at;hold=b;next_key=k.at+380000;
        move_key(b==BSP_BTN_UP?-1:1,k.at);
        if(screen_id==TAPPING||screen_id==ASK||screen_id==TAPMENU||(screen_id==TOOL&&page==DETECT))hold=-1;
    }else if(k.event==BSP_BTN_RELEASE)hold=-1;
}
static void tick_shell(int64_t now){
    periodic(now);live_repeat(now);
    if(note_end&&now>=note_end){gate=0;chord_count=0;note_end=0;if(page==CHORD||page==SCALE)audio_page=0;}
    if(hold>=0&&now>=next_key){
        if(!bsp_button_still_down(hold))hold=-1;
        else{move_key(hold==BSP_BTN_UP?-1:1,now);next_key=now+(fast&&now-down_at>1200000?45000:85000);}
    }
    if(sleep_sec&&!asleep&&hold<0&&now-touched>sleep_sec*1000000LL){asleep=true;bsp_display_backlight(0);}
}
static void load_shell(void){
    uint8_t flags=3;
    if(store){
        size_t n=sizeof known;
        if(nvs_get_blob(store,"mc_peers",known,&n)!=ESP_OK||n!=sizeof known)memset(known,0,sizeof known);
        nvs_get_u8(store,"mc_flags",&flags);
    }
    monitor_enabled=(flags>>4)&1;fast=flags&1;auto_link=(flags>>1)&1;sleep_sec=(int[]){0,15,30,60}[(flags>>2)&3];
    touched=esp_timer_get_time();scan_window=10;scan_end=touched+10000000;
}
static bool save_shell(void){
    portENTER_CRITICAL(&lock);memcpy(persistent,known,sizeof known);portEXIT_CRITICAL(&lock);
    for(int i=0;i<16;i++)if(persistent[i].state<2)memset(persistent+i,0,sizeof(identity));
    return nvs_set_blob(store,"mc_peers",persistent,sizeof persistent)==ESP_OK&&
        nvs_set_u8(store,"mc_flags",fast|(monitor_enabled<<4)|(auto_link<<1)|((sleep_sec==60?3:sleep_sec/15)<<2))==ESP_OK;
}


