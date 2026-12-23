// All surfaces are allocated once, below the fixed text layer.
static lv_obj_t *edges[2],*accents[4];
static lv_obj_t *tiles[9],*cursor,*trail;
#define TILE 0x203132
#define TRACK 0x2c4058
static lv_obj_t *surface(lv_obj_t *screen){
    lv_obj_t *o=lv_obj_create(screen);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
    lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
    return o;
}
static void surface_init(lv_obj_t *screen){
    for(int i=0;i<9;i++) tiles[i]=surface(screen);
    for(int i=0;i<2;i++)edges[i]=surface(screen);
    for(int i=0;i<4;i++)accents[i]=surface(screen);
    cursor=surface(screen);
    trail=surface(screen);
}
static void box(lv_obj_t *o,int x,int y,int w,int h,unsigned c){
    lv_obj_set_pos(o,x,y);
    lv_obj_set_size(o,w,h);
    lv_obj_set_style_radius(o,2,0);
    lv_obj_set_style_bg_color(o,lv_color_hex(c),0);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);
}
