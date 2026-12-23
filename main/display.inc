extern const lv_font_t muse84,muse34,muse30;
#define INK 0x203132
#define PICK(z,e) (pref.en?(e):(z))
static const char *grid_text[]={"1/24","1 beat","1 bar","2 bars","4 bars","8 bars","16 bars"};
static const char *onoff(int yes){return yes?"ON":"OFF";}
static const char *heading(void){
    switch(screen_id){
    case LIVE:return "Das Clock";case SWITCH:return TXT("切换器","Switch");
    case TRACKS:return TXT("分路","Tracks");case TEMPO:return TXT("对速","Tempo");
    case SETLIST:return TXT("曲序","Setlist");case SONG:{static char title[32];title_text(title,cfg.title[slot_index]);return *title?title:TXT("曲目","Song");}
    case STUDIO:return TXT("听音","Studio");case SYSTEM:return TXT("系统","System");
    case DEVICES:return TXT("设备","Devices");case DEVICE:return "CLOCK OUT";
    case NAME:return reel.mode==2?TXT("选择字符","Character"):TXT("编辑名称","Name");case PARAM:return TXT("调整","Adjust");
    case ASK:return prev_screen==TRACKS?(prev_sel==6?TXT("活动机同起","Restart"):TXT("归零重启","Reset bar")):
        prev_screen==DEVICE?TXT("忘记设备","Forget"):prev_screen==SYSTEM?TXT("重置设置","Defaults"):
        prev_screen==SETLIST?TXT("新建曲目","Create"):prev_sel==9?TXT("删除曲目","Delete"):TXT("覆盖曲目","Overwrite");
    case TOOL:return layer==VALUE?option_name(item):app_name(page-LAUNCH);case DIAG:return TXT("系统信息","System");
    default:return "Tap Tempo";}
}
static void row_text(int i,Status *u,char *a,char *v){
    const char *sw[]={TXT("返回现场","Live"),TXT("分路","Tracks"),TXT("对速","Tempo"),TXT("曲序","Setlist"),TXT("乐句","Phrase"),TXT("听音","Studio"),TXT("设备","Devices"),TXT("系统","System")};
    const char *studio[]={"Tap Tempo",TXT("麦克风测速","Auto BPM"),TXT("声音分析","Analyzer"),TXT("调音器","Tuner"),TXT("合成器","Synth"),TXT("和弦","Chords"),TXT("音阶","Scales")};
    const char *sys[]={"Language",TXT("主音量","Volume"),TXT("亮度","Light"),TXT("休眠秒数","Sleep sec"),TXT("节拍闪烁","Pulse"),TXT("加速滚动","Accelerate"),TXT("分路试听","FM monitor"),TXT("系统信息","System info"),TXT("恢复设置","Defaults")};
    const char *song[]={queued_speed>0||remaining?TXT("取消切速","Cancel ramp"):TXT("应用曲目","Apply"),TXT("立即切换","Now"),TXT("修改名称","Rename"),TXT("目标速度","Target BPM"),TXT("保存当前速度","Capture BPM"),TXT("渐变小节","Ramp bars"),TXT("编辑步长","Step"),TXT("复制到","Copy to"),TXT("移动至","Move to"),TXT("删除","Delete")};
    char tmp[32]={0};int k;
    #define LABEL(...) snprintf(a,48,__VA_ARGS__)
    #define VALSTR(...) snprintf(v,48,__VA_ARGS__)
    if(choice_count()){
        if(screen_id==TOOL){
            int old=edit_value;edit_value=i;value_label(a,item,true);edit_value=old;
            if(i==initial_value)VALSTR("*");
        }else{
            int val=i+low;
            if(prev_screen==TRACKS)LABEL("%s",grid_text[i]);
            else if(prev_screen==SYSTEM&&prev_sel==2)LABEL("%d%%",val*10);
            else if(prev_screen==SYSTEM&&prev_sel==3)LABEL("%d s",(int[]){0,15,30,60}[i]);
            else if(prev_screen==SONG&&prev_sel==5)LABEL("%d bars",lengths[i]);
            else if(prev_screen==SONG&&prev_sel==6)LABEL("%d.%02d",stepsizes[i]/100,stepsizes[i]%100);
            else if(prev_screen==SONG){title_text(tmp,cfg.title[i]);LABEL("%02d   %.24s",i+1,tmp);}
            else LABEL("%d",val);
            if(val==initial_value)VALSTR("*");
        }
        return;
    }
    switch(screen_id){
    case SWITCH:LABEL("%s",sw[i]);break;
    case STUDIO:LABEL("%s",studio[i]);break;
    case SYSTEM:
        LABEL("%s",sys[i]);
        if(i==0)VALSTR("%s",TXT("中文","English"));
        if(i==1)VALSTR("%d",cfg.volume);
        if(i==2)VALSTR("%u%%",pref.light);
        if(i==3)VALSTR("%d",sleep_sec);
        if(i>=4&&i<=6)VALSTR("%s",onoff(i==4?pref.beat:i==5?fast:monitor_enabled));
        break;
    case TRACKS:
        if(i<4){const char *name=device_name(i,tmp,u);if(strlen(name)>18)LABEL("%s",name);else LABEL("%02d  %s",i+1,name);VALSTR("%s",!u->interval[i]?"--":u->pending[i]?u->active[i]?"- WAIT":"+ WAIT":u->active[i]?"PLAY":"STOP");if(u->active[i]&&!u->pending[i])VALSTR("> %02u",local_beat[i]);}
        if(i==4){LABEL("%s",TXT("量化","Grid"));VALSTR("%s",grid_text[grid]);}
        if(i==5||i==6){LABEL("%s",i==5?TXT("重对齐并归零","Reset bar 1"):TXT("活动机同起","Restart active"));if(u->aligning)VALSTR("CANCEL");}
        if(i==7){LABEL("%s",TXT("加入时同起","Group join"));VALSTR("%s",onoff(group_join));}
        break;
    case SETLIST:
        title_text(tmp,cfg.title[i]);if(strlen(tmp)>18)LABEL("%s",tmp);else LABEL("%02d  %s",i+1,songs[i]?tmp:"+");
        if(songs[i])VALSTR("%d.%02d",songs[i]/100,songs[i]%100);
        break;
    case SONG:
        LABEL("%s",song[i]);k=songs[slot_index];
        if(i==0||i==3)VALSTR("%d.%02d",k/100,k%100);
        if(i==5)VALSTR("%d",lengths[cfg.bars[slot_index]]);
        if(i==6){k=stepsizes[cfg.beat_step];VALSTR("%d.%02d",k/100,k%100);}
        break;
    case DEVICES:
        if(!i){LABEL("%s",TXT("扫描附近","Scan nearby"));if(esp_timer_get_time()<scan_end&&!u->playing)VALSTR("...");}
        else if(i>count_peers){LABEL("%s",TXT("启动重连","Reconnect"));VALSTR("%s",onoff(auto_link));}
        else{
            identity x=roster[indices[i-1]];int b=find_name(x.a);
            if(b>=0&&book[b].name[0])LABEL("%s",book[b].name);else LABEL("FM-1 %02X%02X",x.a.val[1],x.a.val[0]);
            VALSTR("%s",link_id(u,x.a)>=0?"OUT":x.state==1?"NEW":x.state==3?"OFF":"HIST");
        }break;
    case DEVICE:
        k=link_id(u,selected_addr);
        LABEL("%s",i==0?(k<0?TXT("连接","Connect"):TXT("断开","Disconnect")):i==1?TXT("别名","Alias"):TXT("忘记设备","Forget"));
        if(!i)VALSTR("%02X%02X",selected_addr.val[1],selected_addr.val[0]);
        if(i==1){k=find_name(selected_addr);if(k>=0&&book[k].name[0])LABEL("%s   %s",TXT("别名","Alias"),book[k].name);}
        break;
    case TOOL:{
        int aidx=action_at(i);
        if(aidx==20)LABEL("%s",TXT("齐奏试听","Listen"));
        else if(aidx>=21)LABEL("%s",aidx==21?"+ 12":"- 12");
        else{LABEL("%s",option_name(aidx));value_label(v,aidx,false);}
        break;}
    case ASK:LABEL("%s",i?TXT("确认执行","Confirm"):TXT("取消","Cancel"));break;
    case TAPMENU:LABEL("%s",i?TXT("重新检测","Reset"):TXT("应用速度","Apply"));break;
    }
    #undef LABEL
    #undef VALSTR
}
static void place(lv_obj_t *o,int x,int y,int w,const lv_font_t *f,int align,unsigned color,const char *text){
    if(lv_obj_get_style_x(o,0)!=x||lv_obj_get_style_y(o,0)!=y)lv_obj_set_pos(o,x,y);
    if(lv_obj_get_style_width(o,0)!=w)lv_obj_set_width(o,w);
    if(lv_obj_get_style_text_font(o,0)!=f)lv_obj_set_style_text_font(o,f,0);
    if(lv_obj_get_style_text_align(o,0)!=align)lv_obj_set_style_text_align(o,align,0);
    if(lv_color_to_u32(lv_obj_get_style_text_color(o,0))!=lv_color_to_u32(lv_color_hex(color)))lv_obj_set_style_text_color(o,lv_color_hex(color),0);
    if(strcmp(lv_label_get_text(o),text))lv_label_set_text(o,text);
    if(lv_obj_has_flag(o,LV_OBJ_FLAG_HIDDEN))lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);
}
#define LEFT LV_TEXT_ALIGN_LEFT
#define RIGHT LV_TEXT_ALIGN_RIGHT
#define MID LV_TEXT_ALIGN_CENTER
static lv_obj_t *extra(int i){return cells[i/2][i%2];}
static void header(Status *u){
    char buf[40];
    if(screen_id==LIVE&&battery>=0&&battery<=100)snprintf(buf,sizeof buf,"%d%%",battery);
    else snprintf(buf,sizeof buf,"%s %u.%02u",u->playing?">":"-",u->live_bpm/100,u->live_bpm%100);
    if(!(screen_id==TOOL&&page==SOUND&&layer==VIEW))place(lines[0],12,7,133,&fm_font,LEFT,MINT,heading());
    place(lines[9],146,9,82,&lv_font_montserrat_14,RIGHT,u->playing?MINT:DIM,buf);
}
static void rows(Status *u,bool changed,int n){
    static int y0,target;static int64_t start;
    int first=bound(sel-2,0,n>6?n-6:0),y=43+41*(sel-first);
    int64_t now=esp_timer_get_time();
    if(changed||target!=y){y0=changed||abs(y-target)>45?y:target;target=y;start=now;}
    int m=bound((now-start)/1000,0,90);
    int yy=y+(y0-y)*(90-m)*(90-m)/8100;
    if(changed||lv_obj_get_style_y(cursor,0)!=yy)box(cursor,9,yy,218,37,MINT);
    if(changed||lv_obj_get_style_y(trail,0)!=43+242*first/n||lv_obj_get_style_height(trail,0)!=242*(n<6?n:6)/n)box(trail,232,43+242*first/n,2,242*(n<6?n:6)/n,DIM);
    for(int j=0;j<6;j++){
        int i=first+j;char a[48]={0},v[48]={0};
        if(i<n)row_text(i,u,a,v);
        if(i==sel&&!v[0])strcpy(v,">");
        int top=43+j*41;bool dark=abs(top-yy)<19;
        place(lines[1+j],17,top+8,v[0]&&strcmp(v,">")&&strcmp(v,"*")?129:181,&fm_font,LEFT,dark?DARK:WHITE,a);
        place(extra(j),147,top+8,74,&fm_font,RIGHT,dark?DARK:DIM,v);
    }
    line(8,295,DIM,"%d/%d   %s",sel+1,n,TXT("OK 选择  长按返回","OK Select / Back"));
}
static void draw_name(int64_t now){
    static const char *cats[]={"ABC","123","-./", "中文"};
    const char *ops[]={TXT("字符类别","Category"),TXT("删除一位","Delete"),TXT("插入空格","Insert"),TXT("保存名称","Save"),TXT("取消编辑","Cancel")};
    for(int i=0;i<reel.len;i++){
        int k=i==reel.at&&reel.mode==2?glyph(0):reel.data[i];
        place(extra(i),12+(8-reel.len)*13+i*27,52,26,&fm_font,MID,i==reel.at?MINT:WHITE,k?letters[k]:"_");
    }
    static int from,to;static int64_t move_at;
    int dest=15+reel.at*27;
    if(dest!=to){from=abs(dest-to)==27?to:dest;to=dest;move_at=now;}
    int left=90-bound((now-move_at)/1000,0,90);
    int x=dest+(from-dest)*left*left/8100;
    if(lv_obj_has_flag(trail,LV_OBJ_FLAG_HIDDEN)||lv_obj_get_style_x(trail,0)!=x)box(trail,x,81,20,2,MINT);
    if(reel.mode==2){
        int dt=bound((now-reel.moved)/1000,0,90),dy=reel.dir*28*(90-dt)*(90-dt)/8100;
        for(int j=-2;j<=2;j++){
            int k=glyph(j),yy=186+j*36+dy;
            int distance=abs(yy-186);
            const lv_font_t *f=distance<18?&muse30:distance<54&&strlen(letters[k])==1?&lv_font_montserrat_20:&fm_font;
            place(lines[j+3],77,yy-f->line_height/2,86,f,MID,distance<18?DARK:distance>=54?DIM:WHITE,k?letters[k]:"_");
        }
    }else{
        if(reel.mode==1)line(3,149,MINT,"<  %s  >",cats[reel.group]);
        else if(reel.focus<reel.len)line(3,149,MINT,"<  %d / %d  >",reel.focus+1,reel.len);
        else line(3,149,MINT,"%s",ops[reel.focus-reel.len]);
        line(5,214,DIM,"%s",TXT("移到两端查看操作","Scroll past ends"));
    }
    line(8,295,DIM,"%s",reel.mode==2?TXT("OK 写入   长按取消","OK Write / Back"):TXT("OK 选择   长按返回","OK Select / Back"));
}
static void paint_live(Status *u,bool changed){
    unsigned b=u->live_bpm,p=u->pulse?u->pulse-1:0;
    char t[40];
    snprintf(t,sizeof t,"%u",b/100);place(lines[1],10,47,151,&muse84,RIGHT,WHITE,t);
    snprintf(t,sizeof t,".%02u",b%100);place(lines[2],162,77,65,&muse34,LEFT,b==u->bpm?MINT:GOLD,t);
    place(lines[3],171,54,53,&fm_font,LEFT,DIM,"BPM");
    static int prev=-9;
    int beat=pref.beat&&u->playing?(int)(p/24%4):-1;
    static int intensity=-1;
    int glow=beat>=0&&p%24<4?4-p%24:0;
    if(changed||beat!=prev||intensity!=glow)for(int i=0;i<4;i++){
        unsigned color=beat==i?(i?MINT:GOLD):INK;
        box(tiles[i],12+i*55,131-(i==beat?glow/2:0),51,6+(i==beat?glow:0),color);
    }
    intensity=glow;
    prev=beat;
    if(screen_id==TEMPO){
        const char *m[]={"+/- 4","+/- 1","+/- 8","1.00","0.10","0.01","INT","x 10"};
        place(lines[4],4,154,232,&lv_font_montserrat_48,MID,GOLD,m[dj_mode]);
        line(5,230,WHITE,"BASE %u.%02u   %+d",u->bpm/100,u->bpm%100,(int)nudge/100);
        line(8,295,DIM,"%s",TXT("OK 换档   上下调速","OK Mode / Tempo"));return;
    }
    place(lines[4],12,148,72,&fm_font,LEFT,u->playing?MINT:DIM,u->playing?"> PLAY":"STOP");
    // Separate the proportional beat glyph so it cannot shift the BAR label.
    snprintf(t,sizeof t,"BAR %03u /",p/96+1);
    place(lines[5],80,148,132,&fm_font,RIGHT,WHITE,t);
    char beat_text[2]={(char)('1'+p/24%4),0};
    place(lines[7],217,148,11,&fm_font,LEFT,WHITE,beat_text);
    int count=0;
    for(int i=0;i<4;i++){
        int x=12+i%2*111,y=183+i/2*39;
        unsigned col=u->pending[i]?GOLD:u->active[i]?MINT:u->interval[i]?WHITE:DIM;
        if(changed)box(tiles[i+4],x,y,104,33,INK);
        static unsigned stripe[4];
        if(changed||stripe[i]!=col){box(accents[i],x,y,3,33,col);stripe[i]=col;}
        snprintf(t,sizeof t,"%02d",i+1);place(extra(i*2),x+6,y+7,24,&fm_font,LEFT,col,t);
        const char *nm=u->pending[i]?(u->active[i]?"- WAIT":"+ WAIT"):device_name(i,t,u);
        place(extra(i*2+1),x+29,y+7,73,&fm_font,LEFT,col,nm);
        if(changed)lv_label_set_long_mode(extra(i*2+1),LV_LABEL_LONG_SCROLL_CIRCULAR);
        count+=u->active[i];
    }
    int q=queued_speed,r=remaining,v=q>0?q&65535:destination;
    if(q>0)line(6,263,GOLD,"> %d.%02d   NEXT",v/100,v%100);
    else if(r)line(6,263,GOLD,"> %d.%02d   BAR %d",v/100,v%100,(r+95)/96);
    else line(6,263,DIM,"OUT %d / %d   %s",count,u->count,u->joining?"LINK":u->playing?"LIVE":esp_timer_get_time()<scan_end?"SCAN":"IDLE");
    line(8,295,u->missed?GOLD:DIM,"%s",u->missed?TXT("连接或时钟异常","Clock / Link error"):TXT("OK 启停   长按切换器","OK Start/Stop  Hold menu"));
}
static void phrase_view(Status *u,int64_t now,bool changed){
    if(u->playing)practice_start=0;
    bool active=u->playing||practice_start;
    unsigned p=u->playing&&u->pulse?u->pulse-1:practice_pulse(now,u->bpm);
    if(!active||phrase_origin>p/96)phrase_origin=0;
    int len=phrases[cfg.phrase],bar=(p/96-phrase_origin)%len,beat=(p/24)%4;
    int left=len*96-(bar*96+p%96),sec=seconds_left(left,u->live_bpm);
    int warn=(int[]){0,4,8,16}[cfg.warn];
    char buf[40];
    if(practice_start)line(2,48,MINT,"PRACTICE");
    else line(2,48,DIM,"PHRASE %u",1+(p/96-phrase_origin)/len);
    if(cfg.vision==2)snprintf(buf,sizeof buf,"%d:%02d",sec/60,sec%60);
    else if(cfg.vision)snprintf(buf,sizeof buf,"%d",(left+23)/24);
    else snprintf(buf,sizeof buf,"%02d / %d",bar+1,beat+1);
    place(lines[1],6,94,228,&lv_font_montserrat_48,MID,left<=warn*24?GOLD:WHITE,buf);
    static int last=-1;
    int state=len*1024+bar*10+beat+active*4;
    if(changed||last!=state){
        for(int i=0;i<4;i++)box(tiles[i],12+55*i,181,51,6,active&&i==beat?(i?MINT:GOLD):INK);
        plot(8,bar+1,&len,1);last=state;
    }
    line(3,250,WHITE,"%d BAR    -%d    %d s",len,(left+23)/24,sec);
    line(8,295,DIM,"%s",TXT("上下长度  OK 练习","Bars / OK Practice"));
}
#include "studio.inc"
static void render_muse(Status u,int64_t now){
    static int last=-1;
    int n=length(),key=screen_id*10000+page*100+layer*10+(screen_id==NAME?reel.mode:screen_id==TOOL&&page==SOUND?meter_view:0);
    bool changed=last!=key;last=key;
    if(changed){
        hide_plot();
        for(int i=0;i<4;i++)lv_obj_add_flag(accents[i],LV_OBJ_FLAG_HIDDEN);
        for(int i=0;i<9;i++)lv_obj_add_flag(tiles[i],LV_OBJ_FLAG_HIDDEN);
        for(int i=0;i<8;i++){lv_label_set_long_mode(extra(i),LV_LABEL_LONG_CLIP);lv_obj_add_flag(extra(i),LV_OBJ_FLAG_HIDDEN);}
        lv_obj_add_flag(cursor,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(trail,LV_OBJ_FLAG_HIDDEN);
        for(int i=0;i<10;i++)place(lines[i],6,0,228,&fm_font,MID,WHITE,"");
        box(edges[0],12,33,216,1,INK);box(edges[1],12,288,216,1,INK);
        if(screen_id==NAME&&reel.mode==2)box(cursor,75,166,90,41,MINT);
    }
    header(&u);
    if(n)rows(&u,changed,n);
    else if(screen_id==LIVE||screen_id==TEMPO)paint_live(&u,changed);
    else if(screen_id==NAME)draw_name(now);
    else if(screen_id==TOOL&&page==VISION&&layer==VIEW)phrase_view(&u,now,changed);
    else if(screen_id==PARAM){
        char b[40];snprintf(b,sizeof b,"%d",number);
        if(prev_screen==TRACKS)snprintf(b,sizeof b,"%s",grid_text[number]);
        if(prev_screen==SYSTEM&&prev_sel==2)snprintf(b,sizeof b,"%d%%",number*10);
        if(prev_screen==SYSTEM&&prev_sel==3)snprintf(b,sizeof b,"%d s",(int[]){0,15,30,60}[number]);
        if(prev_screen==SONG){
            int v=prev_sel==6?stepsizes[number%4]:number;
            if(prev_sel==3||prev_sel==6)snprintf(b,sizeof b,"%d.%02d",v/100,v%100);
            if(prev_sel==5)snprintf(b,sizeof b,"%d bars",lengths[number]);
            if(prev_sel>=7)snprintf(b,sizeof b,"%02d",number+1);
        }
        line(2,73,MINT,"+");line(3,215,MINT,"-");
        place(lines[1],6,124,228,&lv_font_montserrat_48,MID,WHITE,b);
        line(8,295,DIM,"%s",TXT("OK 保存   长按取消","OK Save / Back"));
    }else if(screen_id==TAPPING){
        int v=tap_value();char b[24]="--";if(v)snprintf(b,sizeof b,"%d.%02d",v/100,v%100);
        line(2,63,DIM,"TAP   x %u",rhythm.n);
        place(lines[1],6,99,228,&lv_font_montserrat_48,MID,MINT,b);
        line(3,175,WHITE,"BPM   x%s",ratio==0?"0.5":ratio==1?"1":"2");
        unsigned lo=2000000,hi=0;
        for(int i=0;i<rhythm.n;i++){unsigned g=rhythm.gap[i];if(g>hi)hi=g;if(g<lo)lo=g;}
        int q=rhythm.n<2?0:bound(100-(int)((hi-lo)*tapped/600000),0,100);
        stability(q,changed);
        line(8,295,DIM,"%s",TXT("上应用  下倍率  OK 敲击","Up apply / Down ratio"));
    }else if(screen_id==DIAG){
        for(int i=0;i<4;i++)line(i+1,45+27*i,WHITE,"%02d   %u.%02u ms",i+1,u.interval[i]*5/4,u.interval[i]*25%100);
        line(5,161,GOLD,"LATE %u / TX %u us",u.worst,u.span);
        line(6,193,WHITE,"ERR %u   HEAP %u",u.missed,(unsigned)esp_get_free_heap_size());
        line(7,229,MINT,"Das Clock 1.0 Beta 1");
        line(8,256,WHITE,"DAS / 李淼 / GPT Astra");
    }else if(screen_id==TOOL){
        if(layer==VALUE){
            char b[48];value_label(b,item,true);
            center(2,76,&fm_font,DIM,option_name(item));
            center(1,155,pref.en&&strlen(b)<10?&lv_font_montserrat_20:&fm_font,MINT,b);
            line(8,295,DIM,"%s",TXT("OK 保存   长按取消","OK Save / Back"));
        }else studio_view(now,changed);
    }
    if(save_error||now<message_end)line(8,295,GOLD,"%s",save_error?"SAVE ERROR":message);
}

