#include "options.inc"
static void track(int w,unsigned color,bool changed){
    static int old=-1;static unsigned ink;
    w=bound(w,0,200);
    if(changed)box(tiles[1],20,152,200,7,TRACK);
    if(changed || w!=old || ink!=color){
        if(w)box(cursor,20,152,w,7,color);
        else lv_obj_add_flag(cursor,LV_OBJ_FLAG_HIDDEN);
        old=w;ink=color;
    }
}
static void show_pitch(int f,int reference,bool meter){
    int cents=f?(int)lroundf(1200*log2f(f/(10.f*reference)))+6900:6900;
    int n=(cents+50)/100,d=cents-100*n;
    if(f){
        line(1,36,abs(d)<=5?MINT:GOLD,"%s%d",pitch(n),n/12-1);
        line(2,180,WHITE,"%d.%d Hz    %+d ct",f/10,f%10,d);
    }else{line(1,36,DIM,"--");line(2,180,DIM,TXT("等待单音","Play one note"));}
    if(meter)plot(4,f?96+d*18/10:-1,NULL,0);
    else{
        static int spin;
        static int64_t last;
        int64_t now=esp_timer_get_time();
        if(now-last>=40000 || !f || abs(d)<=5){
            last=now;
            spin=f && abs(d)>5?wrap(spin+(d>0?1:-1)*(1+abs(d)/9),144):0;
        }
        int data[]={spin,f?d:100};
        plot(9,spin,data,2);
    }
    if(!meter){
        line(3,208,WHITE,"A4    %d Hz",reference);
        line(4,236,DIM,TXT("上下调整参考音","UP / DOWN reference"));
    }
}
static void draw_meter(bool changed){
    static int last=-1;
    if(changed || last!=meter_view){
        for(int i=1;i<8;i++)lv_label_set_text(lines[i],"");
        lv_obj_set_style_text_font(lines[1],meter_view==5?&fm_font:&lv_font_montserrat_48,0);
        hide_plot();last=meter_view;
    }
    reading *m=&screen_sample;
    int v[96]={0};

    if(meter_view==0){
        int n=m->level+cfg.offset;
        line(1,36,m->level>-6?GOLD:WHITE,"%d",n);
        v[0]=bound((90+m->level)*24/90,0,24);
        plot(0,bound((90+m->peak)*190/90,1,190),v,1);
        line(2,180,WHITE,"RMS %d dBFS   MAX %d",m->level,m->peak);
        line(3,209,DIM,TXT("校准偏移   %+d dB","Offset   %+d dB"),cfg.offset);
    }else if(meter_view==1){
        line(1,36,WHITE,"%d",m->level);
        for(int i=0;i<96;i++)v[i]=38-bound((int)m->trace[i<<cfg.scope]*36*(1<<cfg.gain)/16384,-36,36);
        plot(1,0,v,96);
        line(2,180,WHITE,"%d ms    x%d    dBFS",6<<cfg.scope,1<<cfg.gain);
        line(3,209,DIM,TXT("上升沿触发","Rising edge"));
    }else if(meter_view==3){
        if(m->dominant)line(1,36,WHITE,"%d",m->dominant);
        else line(1,36,DIM,"--");
        int center=bound(m->dominant/250,0,31);
        for(int i=0;i<32;i++)v[i]=m->bands[i];
        plot(3,center,v,32);
        line(2,180,WHITE,TXT("主频   %d Hz","Peak   %d Hz"),m->dominant);
        if(m->hz10)line(3,209,DIM,TXT("基频   %d.%d Hz","Fundamental   %d.%d Hz"),m->hz10/10,m->hz10%10);
        else line(3,209,DIM,TXT("无稳定基频","No steady pitch"));
    }else if(meter_view==2){
        if(m->dominant)line(1,36,WHITE,"%d",m->dominant);
        else line(1,36,DIM,"--");
        for(int i=0;i<32;i++)v[i]=m->bands[i];
        plot(meter_view,m->dominant?m->dominant/250:-1,v,32);
        line(2,180,WHITE,"0      2      4      6      8 kHz");
        line(3,209,DIM,TXT("主频 Hz   每格 250 Hz","Peak Hz   250 Hz / band"));
    }else if(meter_view==4){
        show_pitch(m->hz10,430+cfg.ref,true);
        line(3,209,DIM,"A4   %d Hz",430+cfg.ref);
    }else{
        line(1,66,GOLD,TXT("OK 打开设置","OK settings"));
        line(2,111,WHITE,TXT("校准   %+d dB","Offset   %+d dB"),cfg.offset);
        line(3,155,WHITE,TXT("示波   x%d    %d ms","Scope   x%d    %d ms"),1<<cfg.gain,6<<cfg.scope);
    }
    line(4,238,MINT,"%s",meter_view==5?TXT("可重置峰值","Peak reset available"):frozen?TXT("OK 恢复实时","OK resume"):TXT("OK 冻结画面","OK freeze"));

}
static void theory_draw(void){
    int w=page==SCALE,n=cfg.root[w];
    const harmony *h=lookup(w);
    int keys[12]={0};char notes[64]={0};
    for(int i=0;i<key_count(h);i++){
        int k=lookup_note(w,i)%12;
        keys[k]=k==n?2:1;
        if(i)strcat(notes," ");
        strcat(notes,pitch(k));
    }
    plot(7,preview>0?(int)note%12:-1,keys,12);
    line(1,36,WHITE,"%s",pitch(n));
    line(2,178,GOLD,"%s   %s",TXT(h->zh,h->en),preview>=0?TXT("试听","PLAY"):"");
    line(3,205,WHITE,"%s",notes);
    if(w)line(4,235,DIM,"%s",h->formula);
    else line(4,235,DIM,TXT("%s   转位 %d","%s   Inv %d"),h->formula,inversion);
}
static void live_draw(__typeof__(ui) u,bool changed){
    if(page==LAUNCH){
        line(0,14,WHITE,"PASSPORT   /   LIVE");
        line(1,57,row?DIM:MINT,"01     CLOCK");
        line(2,82,row?DIM:WHITE,TXT("时钟同步","Clock"));
        line(3,107,row?DIM:MINT,TXT("对速   歌单   乐句   测速","DJ   SET   BAR   BPM"));
        line(4,161,row?0xd6a5ff:DIM,"02     STUDIO");
        line(5,186,row?WHITE:DIM,TXT("音乐工具","Music tools"));
        line(6,211,row?0xd6a5ff:DIM,TXT("声音   合成   调音   乐理","Audio   Synth   Theory"));
        line(8,274,u.playing?MINT:DIM,"%s   %u.%02u   %d/4",u.playing?TXT("播放","PLAY"):TXT("同步","SYNC"),u.bpm/100,u.bpm%100,u.count);
        return;
    }
    if(page==SOUND && !frozen)xQueueReceive(snapshots,&screen_sample,0);
    if(layer!=VIEW){render_options(changed);return;}
    if(changed){
        lv_obj_set_style_text_font(lines[1],&lv_font_montserrat_48,0);
        if(page==SONGS || page==DETECT)box(tiles[0],12,43,216,97,TILE);
    }


    if(page==SONGS || page==VISION)
        line(8,274,u.playing?MINT:DIM,"%s  %d/4    %s",u.playing?"PLAY":"STOP",u.count,TXT("OK 菜单","OK menu"));
    if(page>=DETECT && page<=TUNE && audio_status!=1){
        line(1,40,DIM,"--");
        line(2,181,GOLD,"%s",audio_status<0?TXT("音频不可用","Audio error"):TXT("正在启动","Starting"));
        return;
    }
    if(page==SONGS){
        char title[32];title_text(title,cfg.title[slot_index]);
        int v=songs[slot_index],q=queued_speed,r=remaining,dest=destination;
        int bars=lengths[cfg.bars[slot_index]];
        line(0,14,MINT,"%02d    /    %s",slot_index+1,*title?title:app_name(1));
        if(v)line(1,48,WHITE,"%d.%02d",v/100,v%100);
        else line(1,48,DIM,"--");
        if(bars)line(2,110,DIM,TXT("渐变   %d 小节","Fade   %d bars"),bars);
        else line(2,110,DIM,TXT("下一小节直切","Cut on next bar"));
        track(q>0?(u.pulse%96)*200/96:r?200-r*200/(duration_ticks?duration_ticks:1):(slot_index+1)*25,MINT,changed);
        line(3,175,WHITE,TXT("当前   %u.%02u BPM","Now   %u.%02u BPM"),u.bpm/100,u.bpm%100);
        if(q>0)line(4,206,GOLD,TXT("待切   %d.%02d","Queued   %d.%02d"),(q&65535)/100,(q&65535)%100);
        else if(r)line(4,206,GOLD,TXT("到 %d.%02d   剩 %d 拍","To %d.%02d   %d beats"),dest/100,dest%100,(r+23)/24);
        else line(4,206,MINT,"%s",v?TXT("上下选择曲目","Select song"):TXT("OK 新建曲目","OK create song"));
        line(5,236,DIM,"%s",save_error?TXT("保存失败","Save failed"):songs_dirty?TXT("停播后保存","Save on stop"):TXT("演出歌单","SETLIST"));
    }else if(page==VISION){
        if(u.playing)practice_start=0;
        bool active=u.playing || practice_start;
        unsigned p=u.playing && u.pulse?u.pulse-1:practice_pulse(esp_timer_get_time(),u.bpm);
        if(!active || p/96<phrase_origin)phrase_origin=0;
        int len=phrases[cfg.phrase],bar=(p/96-phrase_origin)%len+1,beat=p%96/24;
        int left=len*96-((bar-1)*96+p%96);
        int warn=(int[]){0,4,8,16}[cfg.warn];
        unsigned color=left<=warn*24?GOLD:WHITE;
        if(cfg.vision==2){
            int sec=seconds_left(left,u.live_bpm);
            line(1,36,color,"%d:%02d",sec/60,sec%60);
        }else line(1,36,color,"%02d",cfg.vision?(left+23)/24:bar);
        plot(8,active?beat:-1,NULL,0);
        line(2,179,color,TXT("小节 %d / %d    拍 %d","Bar %d / %d   Beat %d"),bar,len,beat+1);
        line(3,207,MINT,"%s",u.playing?view_name(cfg.vision):practice_start?TXT("独立练习","Practice"):TXT("OK 可选独立练习","OK for practice"));
        line(4,235,DIM,TXT("%u.%02u BPM   剩 %d 拍","%u.%02u BPM   %d left"),u.live_bpm/100,u.live_bpm%100,(left+23)/24);
    }else if(page==DETECT){
        int v=detected_tempo();
        if(v)line(1,48,WHITE,"%d.%02d",v/100,v%100);
        else line(1,48,DIM,"--");
        line(2,110,DIM,"BPM   x%s",scale_index==0?"0.5":scale_index==1?"1":"2");
        track(quality*2,MINT,changed);
        line(3,178,GOLD,"%s",v?TXT("OK 确认后应用","OK for actions"):detected?TXT("超出速度范围","Out of range"):TXT("等待稳定鼓点","Listening"));
        line(4,209,WHITE,TXT("上下切换倍率","Change ratio"));
        line(5,237,DIM,"SYNC   %u.%02u",u.bpm/100,u.bpm%100);
    }else if(page==SOUND)draw_meter(changed);
    else if(page==SYNTH){
        int v[96];for(int i=0;i<96;i++)v[i]=38-wave_at(cfg.wave,(uint32_t)i*89478485u)/480;
        plot(6,0,v,96);
        line(1,36,gate?MINT:WHITE,"%s%d",pitch(voice_key),voice_key/12-1);
        line(2,179,GOLD,"%s   %d Hz",wave_name(cfg.wave),(int)lroundf(note_hz(voice_key)));
        line(3,207,WHITE,TXT("%s    音量 %d","%s    Vol %d"),gate?TXT("发声","PLAY"):TXT("静音","OFF"),cfg.volume);
        line(4,236,DIM,TXT("长按上下连续移调","Hold to transpose"));
    }else if(page==TUNE)show_pitch(hz10,430+cfg.ref,false);
    else theory_draw();
}

