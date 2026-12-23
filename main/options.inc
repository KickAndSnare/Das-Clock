static const char *app_name(int i){
    static const char *zh[]={"时钟同步","演出歌单","乐句视图","节奏测速","声音分析","迷你合成器","调音器","和弦查询","调式查询"};
    static const char *en[]={"Clock","Setlist","Beat Vision","BPM Detector","Sound Meter","Mini Synth","Tuner","Chords","Scales"};
    return TXT(zh[i],en[i]);
}
static const char *wave_name(int w){
    const char *s[]={TXT("三角波","Triangle"),TXT("方波","Square"),TXT("锯齿波","Saw"),TXT("正弦波","Sine")};
    return s[w];
}
static const char *view_name(int w){
    const char *s[]={TXT("小节","Bars"),TXT("剩余拍数","Beats left"),TXT("倒计时","Time left")};
    return s[w];
}
static __attribute__((unused)) const char *meter_name(int w){
    const char *s[]={TXT("电平","Level"),TXT("示波器","Scope"),TXT("频谱","Spectrum"),TXT("主频","Peak Hz"),TXT("音高","Pitch"),TXT("分析设置","Settings")};
    return s[w];
}
static const char *option_name(int i){
    const char *song[]={queued_speed>0 || remaining?TXT("取消切速","Cancel fade"):songs[slot_index]?TXT("应用曲目","Cue song"):TXT("设置速度","Set BPM"),
        TXT("编辑曲名","Name"),TXT("目标速度","Target BPM"),TXT("渐变长度","Transition"),TXT("存入当前速度","Capture BPM"),TXT("编辑步长","Step"),TXT("复制到","Copy to"),TXT("清空曲目","Clear song")};
    const char *vision[]={TXT("标记首小节","Mark bar one"),TXT("乐句长度","Phrase"),TXT("显示内容","Readout"),TXT("提前提示","Warning"),TXT("跟随全局起点","Reset origin"),practice_start?TXT("停止练习","Stop preview"):TXT("停播时开始练习","Preview if stopped")};
    const char *detect[]={TXT("应用速度","Apply BPM"),TXT("重新检测","Restart"),TXT("恢复原倍率","Reset ratio")};
    const char *sound[]={TXT("手动校准","Offset"),TXT("波形放大","Gain"),TXT("时间窗口","Window"),TXT("重置峰值","Clear peak"),TXT("取消校准","Zero offset")};
    const char *synth[]={gate?TXT("停止发声","Stop"):TXT("开始发声","Play"),TXT("波形","Wave"),TXT("音量","Volume"),TXT("移调步长","Step"),TXT("八度","Octave"),TXT("回到中央音","Reset C4"),TXT("试听","Preview")};
    const char *tune[]={TXT("参考音","Reference"),TXT("恢复标准音","Reset A440"),TXT("切换升降号","Sharp / flat")};
    const char *theory[]={page==SCALE?TXT("调式","Scale"):TXT("和弦类型","Chord"),TXT("根音","Root"),TXT("转位","Inversion"),TXT("逐音试听","Audition"),TXT("切换升降号","Sharp / flat")};
    switch(page){
    case SONGS:return song[i];case VISION:return vision[i];case DETECT:return detect[i];
    case SOUND:return sound[i];case SYNTH:return synth[i];case TUNE:return tune[i];
    default:return theory[i+(page==SCALE && i>=2)];
    }
}
static void value_label(char *buf,int i,bool edit){
    int w=page==SCALE;
    buf[0]=0;
    #define VAL(x) (edit?edit_value:(int)(x))
    #define PUT(...) snprintf(buf,48,__VA_ARGS__)
    if(page==SONGS){
        int b=VAL(songs[slot_index]);
        if((i==2 || (i==0 && edit)) && b)PUT("%d.%02d",b/100,b%100);
        if(i==3){
            int bars=lengths[VAL(cfg.bars[slot_index])];
            if(bars)PUT(TXT("%d 小节","%d bars"),bars);
            else PUT("%s",TXT("直切","Cut"));
        }
        if(i==5){int d=stepsizes[VAL(cfg.beat_step)];PUT("%d.%02d",d/100,d%100);}
        if(i==6 && edit)PUT("%02d",edit_value+1);
    }else if(page==VISION){
        if(i==1)PUT("%d",phrases[VAL(cfg.phrase)]);
        if(i==2)PUT("%s",view_name(VAL(cfg.vision)));
        if(i==3)PUT(TXT("%d 拍","%d beats"),(int[]){0,4,8,16}[VAL(cfg.warn)]);
    }else if(page==SOUND){
        if(i==0)PUT("%+d dB",VAL(cfg.offset));
        if(i==1)PUT("x%d",1<<VAL(cfg.gain));
        if(i==2)PUT("%d ms",6*(1<<VAL(cfg.scope)));
    }else if(page==SYNTH){
        if(i==1)PUT("%s",wave_name(VAL(cfg.wave)));
        if(i==2)PUT("%d / 10",VAL(cfg.volume));
        if(i==3)PUT(TXT("%d 半音","%d st"),(int[]){1,7,12}[VAL(cfg.interval)]);
        if(i==4)PUT("%d",2+VAL(bound(voice_key/12-3,0,3)));
    }else if(page==TUNE && i==0)PUT("%d Hz",430+VAL(cfg.ref));
    else if(page==CHORD || page==SCALE){
        if(!i){const harmony *h=(w?scales:chords)+VAL(cfg.kind[w]);PUT("%s",TXT(h->zh,h->en));}
        if(i==1)PUT("%s",pitch(VAL(cfg.root[w])));
        if(i==2 && !w)PUT("%d",VAL(inversion));
    }
    #undef VAL
    #undef PUT
}
static void list_draw(int size,int chosen,int count,bool changed,bool launch){
    static int prev=-1;
    int first=bound(chosen-count/2,0,size-count),step=launch?36:41;
    for(int j=0;j<count;j++){
        int i=first+j,y=43+j*step;
        if(changed)box(tiles[j],12,y,216,step-5,TILE);
        unsigned color=i==chosen?GOLD:WHITE;
        if(launch)line(j+1,y+5,color,"%02d     %s",i+1,app_name(i));
        else{
            char val[48];value_label(val,i,false);
            line(j+1,y+7,color,"%s%s%s",option_name(i),*val?"   ":"",val);
        }
    }
    if(changed || prev!=chosen)box(cursor,12,43+(chosen-first)*step,216,step-5,0x304565);
    prev=chosen;
}
static __attribute__((unused)) void render_options(bool changed){
    char buf[48];

    if(layer==OPTIONS){
        list_draw(options_count(),item,options_count()<5?options_count():5,changed,false);
        line(8,274,DIM,TXT("OK 选择   长按返回","OK select   Hold back"));
        return;
    }
    if(changed)box(tiles[0],12,82,216,90,TILE);
    line(2,48,WHITE,"%s",option_name(item));
    if(layer==TITLE){
        title_text(buf,draft_title);
        line(1,78,WHITE,"%s",*buf?buf:"-");
        int c=draft_title[letter_index];
        for(int j=-2;j<=2;j++){
            int k=wrap(c-j,NUM(letters));
            line(5+j,180+28*j,j==0?MINT:(abs(j)==1?WHITE:DIM),j?"%s":"<   %s   >",k?letters[k]:"_");
        }
        line(8,273,GOLD,"%d / 8     OK >",letter_index+1);
    }else if(layer==CONFIRM){
        line(1,100,GOLD,"%s",item==7?TXT("确认清空曲目","Clear song?"):TXT("确认覆盖已有内容","Overwrite saved data?"));
        line(3,138,WHITE,"%s",edit_value?TXT("确认","Confirm"):TXT("取消","Cancel"));
        line(4,202,DIM,TXT("上下切换   OK 确认","Choose   OK confirm"));
    }else{
        value_label(buf,item,true);
        line(1,113,GOLD,"<   %s   >",buf);
        line(4,192,WHITE,TXT("长按连续调整","Hold to scroll"));
        if(page==SOUND && !item)line(5,226,MINT,"RMS   %d  +  (%d) dB",screen_sample.level,edit_value);
        if(page==SONGS && item==6)line(5,226,DIM,"%s",songs[edit_value]?TXT("已使用","Occupied"):TXT("空位置","Empty"));
    }
    line(8,274,DIM,TXT("OK 确认   长按取消","OK save   Hold cancel"));
}


