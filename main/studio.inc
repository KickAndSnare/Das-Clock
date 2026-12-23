extern const lv_font_t muse60,muse72;
static void center(int id,int y,const lv_font_t *f,unsigned col,const char *text){
    place(lines[id],6,y-f->line_height/2,228,f,MID,col,text);
}
static void stability(int q,bool changed){
    q=bound(q,0,100);
    if(changed)box(tiles[0],24,221,192,6,INK);
    if(!q)lv_obj_add_flag(cursor,LV_OBJ_FLAG_HIDDEN);
    else if(changed||lv_obj_has_flag(cursor,LV_OBJ_FLAG_HIDDEN)||lv_obj_get_style_width(cursor,0)!=192*q/100)
        box(cursor,24,221,192*q/100,6,MINT);
    line(4,242,DIM,"STABILITY   %d%%",q);
}
static void studio_view(int64_t now,bool changed){
    char buf[84];int v[96]={0};
    const char *tip=TXT("OK 菜单   长按返回","OK Menu / Back");
    if(page>=DETECT&&page<=TUNE&&audio_status!=1){
        hide_plot();center(1,145,&fm_font,GOLD,audio_status<0?TXT("音频不可用","Audio error"):TXT("启动中","Starting"));return;
    }
    if(page==SOUND){
        reading *r=&screen_sample;
        if(!frozen)xQueueReceive(snapshots,r,0);
        place(lines[0],12,7,133,&fm_font,LEFT,frozen?GOLD:MINT,TXT("声音分析","Analyzer"));
        center(2,61,pref.en?&lv_font_montserrat_20:&fm_font,DIM,pref.en?(const char*[]){"RMS","SCOPE","FFT","DOMINANT","PITCH","SETUP"}[meter_view]:meter_name(meter_view));
        tip=meter_view==5?TXT("OK 分析设置","OK Setup"):frozen?TXT("冻结  OK 恢复","HOLD   OK Resume"):TXT("上下切换   OK 冻结","View / OK Freeze");
        switch(meter_view){
        case 0:
            snprintf(buf,sizeof buf,"%d",r->level+cfg.offset);
            center(1,129,&lv_font_montserrat_48,r->level>-6?GOLD:WHITE,buf);
            center(3,176,&fm_font,DIM,cfg.offset?"dB REL":"dBFS");
            plot(0,bound((90+r->level)*36/90,0,36),NULL,0);
            line(4,232,WHITE,"PEAK %d dBFS",r->sample_peak);
            line(5,256,DIM,"RMS %d  MAX %d dBFS",r->level,r->peak);break;
        case 1:
            for(int i=0;i<96;i++)v[i]=84-bound((int)r->trace[i<<cfg.scope]*66*(1<<cfg.gain)/16384,-66,66);
            plot(1,0,v,96);line(4,255,DIM,"%d ms      x%d",6<<cfg.scope,1<<cfg.gain);break;
        case 2:
            for(int i=0;i<32;i++)v[i]=r->bands[i];
            plot(2,r->dominant?r->dominant/250:-1,v,32);line(4,255,DIM,"0            4k            8k Hz");break;
        case 3:
            if(r->dominant)snprintf(buf,sizeof buf,"%d",r->dominant);
            center(1,139,&lv_font_montserrat_48,MINT,r->dominant?buf:"--");
            center(3,205,&lv_font_montserrat_20,WHITE,"Hz");break;
        case 4:{
            int f=r->hz10;
            if(f){
                int n=69+(int)lroundf(12*log2f(f/(10.f*(430+cfg.ref))));
                snprintf(buf,sizeof buf,"%s%d",pitch(n),n/12-1);
                line(3,196,WHITE,"%d.%d Hz",f/10,f%10);
            }else line(3,196,DIM,"%s",TXT("等待单音","No pitch"));
            center(1,139,&muse60,MINT,f?buf:"--");break;}
        default:
            snprintf(buf,sizeof buf,"x %d",1<<cfg.gain);
            center(1,135,&lv_font_montserrat_48,MINT,buf);line(3,192,WHITE,"OFFSET   %+d dB",cfg.offset);
        }
    }else if(page==TUNE){
        int f=hz10,ref=430+cfg.ref,d=100;
        line(2,49,DIM,"A4 = %d Hz",ref);
        if(f){
            int cents=6900+(int)lroundf(1200*log2f(f/(10.f*ref))),n=(cents+50)/100;
            d=cents-n*100;snprintf(buf,sizeof buf,"%s%d",pitch(n),n/12-1);
            line(3,239,abs(d)<=5?MINT:GOLD,"%d.%d Hz     %+d ct",f/10,f%10,d);
        }else line(3,239,DIM,"%s",TXT("等待单音","No pitch"));
        center(1,120,&muse72,WHITE,f?buf:"--");plot(4,d,NULL,0);tip=TXT("上下调 A4   OK 设置","A4 / OK Setup");
    }else if(page==SYNTH){
        line(2,51,DIM,"%s    %s",wave_name(cfg.wave),gate?"ON":"OFF");
        snprintf(buf,sizeof buf,"%s%d",pitch(voice_key),voice_key/12-1);
        center(1,123,&muse60,WHITE,buf);
        uint32_t phase=gate?(uint32_t)((now/50000%30)*143165576ULL):0;
        for(int i=0;i<96;i++)v[i]=128-wave_at(cfg.wave,phase+i*134217728u)/550;
        plot(6,0,v,96);tip=TXT("上下移调   OK 音色","Note / OK Sound");
    }else if(page==CHORD||page==SCALE){
        int w=page==SCALE,root=cfg.root[w];const harmony *h=lookup(w);
        snprintf(buf,sizeof buf,"%s   %s",pitch(root),TXT(h->zh,h->en));
        center(1,75,pref.en?&lv_font_montserrat_20:&fm_font,WHITE,buf);
        center(2,111,&fm_font,DIM,h->formula);buf[0]=0;
        for(int i=0;i<key_count(h);i++){
            int k=lookup_note(w,i)%12;v[k]=k==root?2:1;
            if(i)strcat(buf," ");
            strcat(buf,pitch(k));
        }
        plot(7,preview>0?note%12:-1,v,12);
        center(3,253,&fm_font,WHITE,buf);
        tip=TXT("上下根音   OK 试听","Root / OK Listen");
    }else if(page==DETECT){
        int b=detected_tempo();if(b)snprintf(buf,sizeof buf,"%d.%02d",b/100,b%100);
        center(2,68,&fm_font,DIM,detected&&!b?TXT("超出范围","Range"):"MIC");
        center(1,133,&lv_font_montserrat_48,MINT,b?buf:"--");
        line(3,175,WHITE,"BPM   x%s",scale_index==0?"0.5":scale_index==1?"1":"2");
        stability(quality,changed);tip=TXT("下倍率   OK 应用菜单","Ratio / OK Apply");
    }
    line(8,295,page==SOUND&&frozen?GOLD:DIM,"%s",tip);
}
