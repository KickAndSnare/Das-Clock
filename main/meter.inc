// Fixed label anchors and decimal cells. uint32_t pulse / 96 fits eight digits.
static lv_obj_t *meter[11];
static void meter_layout(lv_obj_t *screen){
    for(int i=0;i<11;i++){
        int x=i==0?15:i==9?150:i==10?209:57+(i-1)*11;
        int width=i==0?38:i==9?52:11;
        lv_obj_t *o=meter[i]=lv_label_create(screen);
        lv_label_set_text(o,"");
        lv_obj_set_pos(o,x,139);
        lv_obj_set_width(o,width);
        lv_label_set_long_mode(o,LV_LABEL_LONG_CLIP);
        lv_obj_set_style_text_font(o,&fm_font,0);
        lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);
        lv_obj_set_style_text_color(o,lv_color_hex(GOLD),0);
        lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
    }
}
static void meter_draw(bool show,unsigned pulse,bool english){
    static bool visible,lang;
    static unsigned prior;
    if(show!=visible){
        for(int i=0;i<11;i++){
            if(show) lv_obj_remove_flag(meter[i],LV_OBJ_FLAG_HIDDEN);
            else lv_obj_add_flag(meter[i],LV_OBJ_FLAG_HIDDEN);
        }
        visible=show;
        prior=0;
    }
    if(!show) return;
    unsigned q=pulse?(pulse-1)/24:0;
    if(prior==q+1 && lang==english) return;
    lang=english;
    prior=q+1;
    char digits[16];
    int count=snprintf(digits,sizeof digits,"%03u",q/4+1);
    for(int i=count;i<8;i++) digits[i]=' ';
    digits[8]=(char)('1'+q%4);
    for(int i=0;i<11;i++){
        char ch[2]={digits[i==10?8:i?i-1:0],0};
        const char *v=i==0?(english?"BAR":"小节"):i==9?(english?"BEAT":"拍"):ch;
        if(strcmp(lv_label_get_text(meter[i]),v)) lv_label_set_text(meter[i],v);
    }
}


