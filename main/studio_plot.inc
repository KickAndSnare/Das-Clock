// Coordinates are relative to a 216 x 176 dirty region at (12, 78).
static lv_obj_t *graph;
static int graph_mode=-1,marker,points[96];
static void segment(lv_layer_t *c,int x,int y,int xx,int yy,int w,unsigned col){
    lv_draw_line_dsc_t d;lv_draw_line_dsc_init(&d);
    d.p1=(lv_point_precise_t){12+x,78+y};d.p2=(lv_point_precise_t){12+xx,78+yy};
    d.width=w;d.color=lv_color_hex(col);lv_draw_line(c,&d);
}
static void paint(lv_event_t *e){
    lv_layer_t *c=lv_event_get_layer(e);
    int m=marker;
    if(graph_mode==7){
        for(int pass=0;pass<2;pass++){
            int n=0;
            for(int i=0;i<12;i++){
                bool black=(0x54a>>i)&1;
                if(black==pass){
                    int x=black?3+n*30:17+n*30;
                    unsigned col=i==m?WHITE:points[i]==2?GOLD:points[i]?MINT:black?DARK:0x687779;
                    segment(c,x,65,x,black?112:143,black?19:29,col);
                }
                if(!black)n++;
            }
        }
    }else if(graph_mode==4){
        for(int i=-10;i<=10;i++){int h=i%5?6:14;segment(c,108+i*10,113-h,108+i*10,113+h,2,i?DIM:MINT);}
        if(m>=-50&&m<=50)segment(c,108+2*m,94,108+2*m,132,4,abs(m)<=5?MINT:GOLD);
    }else if(graph_mode==0){
        for(int i=0;i<36;i++)segment(c,2+i*6,125,2+i*6,149,4,i<m?(i>=33?GOLD:MINT):TRACK);
    }else if(graph_mode==1||graph_mode==2||graph_mode==6){
        if(graph_mode!=6)for(int i=0;i<7;i++)segment(c,0,12+i*24,215,12+i*24,1,TRACK);
        if(graph_mode==2){
            for(int i=0;i<32;i++)if(points[i])segment(c,3+27*i/4,160,3+27*i/4,160-2*points[i],5,i==m?GOLD:MINT);
        }else for(int i=1;i<96;i++)segment(c,(i-1)*215/95,points[i-1],i*215/95,points[i],2,MINT);
    }else if(graph_mode==8){
        for(int i=0;i<points[0];i++){
            int x=216*i/points[0],w=216*(i+1)/points[0]-x-1;
            segment(c,x+w/2,133,x+w/2,151,w,i<m?MINT:TRACK);
        }
    }
}
static void setup_plot(lv_obj_t *screen){
    graph=surface(screen);lv_obj_set_pos(graph,12,78);lv_obj_set_size(graph,216,176);
    lv_obj_set_style_bg_opa(graph,LV_OPA_TRANSP,0);
    lv_obj_add_event_cb(graph,paint,LV_EVENT_DRAW_MAIN,NULL);
}
static void hide_plot(void){graph_mode=-1;lv_obj_add_flag(graph,LV_OBJ_FLAG_HIDDEN);}
static void plot(int mode,int mark,const int *v,int count){
    if(graph_mode==mode&&marker==mark&&(!count||!memcmp(points,v,count*sizeof(int))))return;
    if(count)memcpy(points,v,count*sizeof(int));
    graph_mode=mode;marker=mark;lv_obj_remove_flag(graph,LV_OBJ_FLAG_HIDDEN);lv_obj_invalidate(graph);
}
