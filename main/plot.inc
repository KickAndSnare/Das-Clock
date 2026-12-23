// Legacy host fixture only. Firmware uses studio_plot.inc.
// LVGL owns the plotted copy. The audio worker only writes to the one-frame queue.
static lv_obj_t *graph;
static int graph_mode=-1,points[96],marker;
static void segment(lv_layer_t *canvas,int x,int y,int x2,int y2,int width,unsigned color){
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1=(lv_point_precise_t){x+24,y+95};d.p2=(lv_point_precise_t){x2+24,y2+95};
    d.width=width;d.color=lv_color_hex(color);
    lv_draw_line(canvas,&d);
}
static void paint(lv_event_t *event){
    lv_layer_t *c=lv_event_get_layer(event);
    if(graph_mode==7){
        const int dx[]={0,15,26,30,26,15,0,-15,-26,-30,-26,-15};
        const int dy[]={-30,-26,-15,0,15,26,30,26,15,0,-15,-26};
        int first=-1,prev=-1;
        for(int i=0;i<12;i++){
            int j=(i+1)%12;
            segment(c,39+dx[i],38+dy[i],39+dx[j],38+dy[j],1,TRACK);
            if(points[i]){
                if(first<0)first=i;
                if(prev>=0)segment(c,39+dx[prev],38+dy[prev],39+dx[i],38+dy[i],2,0xb6f65b);
                prev=i;
            }
        }
        if(prev>=0)segment(c,39+dx[prev],38+dy[prev],39+dx[first],38+dy[first],2,0xb6f65b);
        for(int i=0;i<12;i++){
            int x=39+dx[i],y=38+dy[i];
            segment(c,x,y-2,x,y+3,points[i]?6:3,i==marker?WHITE:points[i]==2?GOLD:points[i]?0xb6f65b:TRACK);
        }
        for(int pass=0;pass<2;pass++){
            int whites=0;
            for(int i=0;i<12;i++){
                bool black=(0x54a>>i)&1;
                if(black==pass){
                    int x=black?82+whites*15:89+whites*15;
                    segment(c,x,13,x,black?43:64,black?9:13,i==marker?GOLD:points[i]==2?GOLD:points[i]?MINT:black?DARK:0x687779);
                }
                if(!black)whites++;
            }
        }
        return;
    }
    if(graph_mode==9){
        int d=points[1];
        for(int i=0;i<24;i++){
            float a=(i*6+points[0])*6.2831853f/144;
            float x=cosf(a),y=sinf(a);
            unsigned col=d==100?TRACK:abs(d)<=5?MINT:i%3?0x73452b:GOLD;
            segment(c,96+x*26,38+y*26,96+x*34,38+y*34,4,col);
        }
        for(int i=-10;i<=10;i++)segment(c,96+i*9,4,96+i*9,i%5?8:14,1,i?DIM:MINT);
        if(d!=100)segment(c,96+d*9/5,1,96+d*9/5,17,3,abs(d)<=5?MINT:GOLD);
        segment(c,96,38,96+(d==100?0:d/3),18,2,d==100?TRACK:WHITE);
        return;
    }
    for(int i=0;i<5;i++)segment(c,0,2+i*18,191,2+i*18,1,0x2b4259);
    for(int i=0;i<6;i++)segment(c,1+i*38,1,1+i*38,75,1,0x2b4259);
    if(graph_mode==1 || graph_mode==6){
        for(int i=1;i<96;i++)segment(c,2*i-2,points[i-1],2*i,points[i],2,MINT);
    }else if(graph_mode==2){
        for(int i=0;i<32;i++)if(points[i])segment(c,3+6*i,74,3+6*i,74-points[i],4,i==marker?GOLD:MINT);
    }else if(graph_mode==3){
        for(int i=1;i<32;i++)segment(c,6*i-3,74-points[i-1],6*i+3,74-points[i],2,MINT);
        segment(c,3+marker*6,3,3+marker*6,74,2,GOLD);
    }else if(graph_mode==0){
        for(int i=0;i<24;i++)segment(c,4+i*8,56,4+i*8,20,5,i<points[0]?(i>20?GOLD:MINT):TRACK);
        segment(c,marker,15,marker,61,2,WHITE);
    }else if(graph_mode==4){
        segment(c,96,7,96,69,2,MINT);
        if(marker>=0)segment(c,marker,15,marker,61,4,GOLD);
    }else if(graph_mode==8){
        for(int i=0;i<4;i++)segment(c,24+48*i,60,24+48*i,16,39,i==marker?(i?MINT:GOLD):TRACK);
    }
}
static void setup_plot(lv_obj_t *screen){
    graph=surface(screen);
    lv_obj_set_pos(graph,24,95);lv_obj_set_size(graph,192,76);
    lv_obj_set_style_bg_color(graph,lv_color_hex(TILE),0);
    lv_obj_add_event_cb(graph,paint,LV_EVENT_DRAW_MAIN,NULL);
}
static void hide_plot(void){graph_mode=-1;lv_obj_add_flag(graph,LV_OBJ_FLAG_HIDDEN);}
static void plot(int mode,int mark,const int *v,int count){
    if(graph_mode==mode && mark==marker && (!count || !memcmp(points,v,count*sizeof(int))))return;
    if(count)memcpy(points,v,count*sizeof(int));
    marker=mark;graph_mode=mode;
    lv_obj_remove_flag(graph,LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(graph);
}

