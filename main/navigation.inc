enum {VIEW,OPTIONS,VALUE,TITLE,CONFIRM};
static int layer,item,slot_index,edit_value,letter_index,meter_view;
static int live_held=-1,preview=-1,voice_key=60,move_step;
static int64_t repeat_at,repeat_from,preview_at;
static unsigned phrase_origin;
static int64_t practice_start;
static unsigned practice_pulse(int64_t now,unsigned bpm){
    if(!practice_start || now<practice_start)return 0;
    return (unsigned)(((uint64_t)(now-practice_start)*bpm)/250000000ULL);
}
static unsigned seconds_left(unsigned pulses,unsigned bpm){
    return bpm?(pulses*250u+bpm-1)/bpm:0;
}
static uint8_t draft_title[8];

static int options_count(void){
    switch(page){
    case SONGS:return 8;
    case VISION:return 6;
    case SYNTH:return 7;
    case SOUND:return 5;
    case TUNE:case DETECT:return 3;
    case CHORD:return 5;
    default:return 4;
    }
}
static void silence(void){
    gate=0;chord_count=0;preview=-1;
    if(page==CHORD || page==SCALE)audio_page=0;
}
static void live_back(void){
    live_held=-1;
    if(layer==VALUE || layer==TITLE || layer==CONFIRM){layer=OPTIONS;return;}
    if(layer==OPTIONS){
        if(page==SOUND)meter_view=0;
        layer=VIEW;return;
    }
    silence();audio_page=0;practice_start=0;
    if(page==LAUNCH)go(HOME,0);
    else if(page==DETECT)go(SOURCE,1);
    else if(page==VISION || page==SONGS)go(MENU,page==VISION?2:1);
    else go(BANK,page-SOUND);
}
static void audition(int64_t now){
    silence();audio_page=SYNTH;
    preview=0;preview_at=now;
}
static void enter_app(void){
    item=layer=inversion=0;
    if(page==SOUND){
        meter_view=0;frozen=false;
        screen_sample=(reading){.level=-90,.peak=-90};
        xQueueReset(snapshots);
    }
    if(page==SYNTH)note=voice_key;
    if(page>=DETECT && page<=TUNE){
        gate=0;detected=hz10=quality=0;
        scale_index=1;reset_audio=1;audio_page=page;
    }
}
static void change_live(int dir){
    int which=page==SCALE;
    if(page==LAUNCH){row=wrap(row+dir,2);return;}
    if(layer==OPTIONS){item=wrap(item+dir,options_count());return;}
    if(layer==TITLE){
        draft_title[letter_index]=wrap(draft_title[letter_index]-dir,NUM(letters));return;
    }
    if(layer==CONFIRM){edit_value=!edit_value;return;}
    if(layer==VALUE){
        if(page==SONGS){
            if(item==2)edit_value=bound(edit_value-dir*stepsizes[cfg.beat_step],4000,24000);
            else if(item==6)edit_value=wrap(edit_value+dir,8);
            else edit_value=wrap(edit_value+dir,4);
        }else if(page==VISION)edit_value=wrap(edit_value+dir,item==1?5:item==2?3:4);
        else if(page==SOUND){
            if(item==0)edit_value=bound(edit_value-dir,-120,120);
            else edit_value=wrap(edit_value+dir,item==1?5:3);
        }else if(page==SYNTH){
            if(item==1)edit_value=wrap(edit_value+dir,4);
            if(item==2)edit_value=bound(edit_value-dir,0,10);
            if(item==3)edit_value=wrap(edit_value+dir,3);
            if(item==4)edit_value=bound(edit_value-dir,0,3);
            if(item==1)shape=edit_value;
            if(item==2)volume=edit_value;
        }else if(page==TUNE)edit_value=bound(edit_value-dir,0,20);
        else if(page==CHORD || page==SCALE){
            if(item==0)edit_value=wrap(edit_value+dir,which?NUM(scales):NUM(chords));
            else if(item==1)edit_value=wrap(edit_value-dir,12);
            else edit_value=wrap(edit_value+dir,key_count(lookup(0)));
        }
        return;
    }
    switch(page){
    case SONGS:slot_index=wrap(slot_index+dir,8);break;
    case VISION:cfg.phrase=wrap(cfg.phrase+dir,5);songs_dirty=true;break;
    case DETECT:scale_index=wrap(scale_index+dir,3);break;
    case SOUND:meter_view=wrap(meter_view+dir,6);break;
    case SYNTH:
        voice_key=bound(voice_key-dir*(cfg.interval==0?1:cfg.interval==1?7:12),36,84);
        note=voice_key;break;
    case TUNE:cfg.ref=bound(cfg.ref-dir,0,20);songs_dirty=true;break;
    case CHORD:case SCALE:
        silence();cfg.root[which]=wrap(cfg.root[which]-dir,12);songs_dirty=true;break;
    }
}
static void edit_field(int val){edit_value=val;layer=VALUE;}
static void accept_edit(void){
    int v=edit_value;
    if(page==SONGS){
        if(item==2)songs[slot_index]=v;
        if(item==3)cfg.bars[slot_index]=v;
        if(item==5)cfg.beat_step=v;
        if(item==6){
            if(v==slot_index){layer=OPTIONS;return;}
            if(songs[v]){move_step=v;edit_value=0;layer=CONFIRM;return;}
            songs[v]=songs[slot_index];cfg.bars[v]=cfg.bars[slot_index];
            memcpy(cfg.title[v],cfg.title[slot_index],8);
        }
    }else if(page==VISION){
        if(item==1)cfg.phrase=v;
        if(item==2)cfg.vision=v;
        if(item==3)cfg.warn=v;
    }else if(page==SOUND){
        if(item==0)cfg.offset=v;
        if(item==1)cfg.gain=v;
        if(item==2)cfg.scope=v;
        meter_view=item==0?0:1;
    }else if(page==SYNTH){
        if(item==1)cfg.wave=v;
        if(item==2)cfg.volume=v;
        if(item==3)cfg.interval=v;
        if(item==4){cfg.octave=v;voice_key=36+12*v+voice_key%12;note=voice_key;}
    }else if(page==TUNE)cfg.ref=v;
    else if(page==CHORD || page==SCALE){
        int w=page==SCALE;
        if(item==0){cfg.kind[w]=v;inversion=0;}
        if(item==1)cfg.root[w]=v;
        if(item==2)inversion=v;
    }
    songs_dirty=true;layer=VIEW;
}
static void slot_menu(bool running,unsigned base){
    int s=slot_index,v=songs[s];
    switch(item){
    case 0:
        if(v){
            if(running){atomic_store(&queued_speed,v|(lengths[cfg.bars[s]]<<16));wake(NULL);}
            else set_speed(v);
            layer=VIEW;
        }else edit_field(base);
        break;
    case 1:memcpy(draft_title,cfg.title[s],8);letter_index=0;layer=TITLE;break;
    case 2:edit_field(v?v:base);break;
    case 3:edit_field(cfg.bars[s]);break;
    case 4:
        if(v){edit_value=0;layer=CONFIRM;}
        else{songs[s]=base;songs_dirty=true;layer=VIEW;}
        break;
    case 5:edit_field(cfg.beat_step);break;
    case 6:edit_field((s+1)%8);break;
    case 7:edit_value=0;layer=CONFIRM;break;
    }
}
static void live_ok(int64_t now){
    portENTER_CRITICAL(&lock);
    unsigned base=ui.bpm,pulse=ui.pulse;
    bool running=ui.playing;
    portEXIT_CRITICAL(&lock);
    if(page==LAUNCH){go(row?BANK:HOME,0);return;}
    if(layer==VIEW){
        if(page==SOUND && meter_view<5){frozen=!frozen;return;}
        if(page==CHORD || page==SCALE)silence();
        item=page==SONGS && !songs[slot_index]?4:0;
        layer=OPTIONS;return;
    }
    if(layer==TITLE){
        if(++letter_index>=8){
            memcpy(cfg.title[slot_index],draft_title,8);
            songs_dirty=true;layer=VIEW;
        }
        return;
    }
    if(layer==VALUE){accept_edit();return;}
    if(layer==CONFIRM){
        if(edit_value){
            if(item==7){songs[slot_index]=cfg.bars[slot_index]=0;memset(cfg.title[slot_index],0,8);}
            if(item==4)songs[slot_index]=base;
            if(item==6){
                songs[move_step]=songs[slot_index];cfg.bars[move_step]=cfg.bars[slot_index];
                memcpy(cfg.title[move_step],cfg.title[slot_index],8);
            }
            songs_dirty=true;
        }
        layer=VIEW;return;
    }
    layer=VIEW;
    switch(page){
    case SONGS:
        if(item==0 && (queued_speed>0 || remaining)){
            atomic_store(&queued_speed,-1);wake(NULL);return;
        }
        layer=OPTIONS;slot_menu(running,base);break;
    case VISION:
        if(item==0)phrase_origin=running && pulse?(pulse-1)/96:practice_pulse(now,base)/96;
        else if(item==5){
            if(!running){practice_start=practice_start?0:now;phrase_origin=0;}
        }
        else if(item==4)phrase_origin=0;
        else edit_field(item==1?cfg.phrase:item==2?cfg.vision:cfg.warn);
        break;
    case DETECT:
        if(item==0){int v=detected_tempo();if(v){set_speed(v);audio_page=0;go(HOME,0);}}
        if(item==1){reset_audio=1;detected=0;}
        if(item==2)scale_index=1;
        break;
    case SOUND:
        if(item<3)edit_field(item==0?cfg.offset:item==1?cfg.gain:cfg.scope);
        else{
            if(item==3){reset_audio=1;frozen=false;}
            else {cfg.offset=0;songs_dirty=true;}
            meter_view=0;
        }
        break;
    case SYNTH:
        if(!item)gate=!gate;
        else if(item==5){voice_key=60;note=voice_key;cfg.octave=2;songs_dirty=true;}
        else edit_field(item==1?cfg.wave:item==2?cfg.volume:item==3?cfg.interval:bound(voice_key/12-3,0,3));
        break;
    case TUNE:
        if(item==0)edit_field(cfg.ref);
        if(item==1){cfg.ref=10;songs_dirty=true;}
        if(item==2){cfg.flat=!cfg.flat;songs_dirty=true;}
        break;
    case CHORD:case SCALE:{
        int w=page==SCALE;
        if(item==0)edit_field(cfg.kind[w]);
        else if(item==1)edit_field(cfg.root[w]);
        else if(!w && item==2)edit_field(inversion);
        else if(item==3-w)audition(now);
        else{cfg.flat=!cfg.flat;songs_dirty=true;}
        break;
    }}
}
static void live_key(press k){
    int b=k.b;
    if(k.event==BSP_BTN_PRESS)consumed[b]=false;
    if(b==BSP_BTN_OK){
        if(k.event==BSP_BTN_LONG){
            consumed[b]=true;shape=cfg.wave;volume=cfg.volume;
            live_back();return;
        }
        if(k.event==BSP_BTN_RELEASE && !consumed[b])live_ok(k.at);
    }else if(k.event==BSP_BTN_PRESS)change_live(b==BSP_BTN_UP?-1:1);
    else if(k.event==BSP_BTN_LONG && layer!=CONFIRM){
        live_held=b;repeat_at=repeat_from=k.at;
    }else live_held=-1;
}
static void dispatch_key(press k){
    int old=page;
    if(page>=LAUNCH)live_key(k);else handle(k);
    if(old!=page && page>LAUNCH)enter_app();
}
static void live_repeat(int64_t now){
    if(page<LAUNCH)return;
    if(live_held>=0 && now>=repeat_at && bsp_button_still_down(live_held)){
        change_live(live_held==BSP_BTN_UP?-1:1);
        repeat_at=now+(layer==OPTIONS || page==LAUNCH?155000:now-repeat_from>800000?55000:105000);
    }
    if(preview>=0 && now>=preview_at){
        int w=page==SCALE;
        if(preview>=key_count(lookup(w))+w)silence();
        else{
            note=lookup_note(w,preview++);gate=1;preview_at=now+290000;
        }
    }
}



