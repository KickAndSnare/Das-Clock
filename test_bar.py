from pathlib import Path
import sys,subprocess
src=Path('test_shell.py').read_text(encoding='utf8')
exec(src[:src.index("unit+=Path('main/display.inc')")])
unit=unit.replace('static void line(int i,int y,unsigned c,const char *fmt,...){}','''#include <stdarg.h>
static void line(int i,int y,unsigned c,const char *fmt,...){
 assert(i>=0&&i<10&&y>=0&&y+20<=320);
 char buf[112];va_list args;va_start(args,fmt);int n=vsnprintf(buf,sizeof buf,fmt,args);va_end(args);assert(n>=0&&n<112);
}''')
unit+=r'''
typedef int lv_obj_t;
typedef struct {int line_height;} lv_font_t;
const lv_font_t fm_font={20},lv_font_montserrat_14={17},lv_font_montserrat_20={24},lv_font_montserrat_48={58},muse84={72},muse34={32},muse30={36},muse60={58},muse72={66};
static int check_bar,beat_seen,bar_seen,objs[10];static lv_obj_t *cells[4][2],*lines[10];
static int count_frames,samples;
static atomic_int destination;
#define esp_get_free_heap_size() 100000
#define xQueueReceive(...) samples++
#define LV_TEXT_ALIGN_LEFT 0
#define LV_TEXT_ALIGN_CENTER 1
#define LV_TEXT_ALIGN_RIGHT 2
#define lv_label_set_long_mode(...) ((void)0)
#define lv_obj_has_flag(...) 0
#define lv_obj_get_style_x(...) 0
#define lv_obj_get_style_y(...) 0
#define lv_obj_get_style_height(...) 0
#define lv_obj_get_style_width(...) 0
#undef box
#define box(o,x,y,w,h,c) assert((x)>=0&&(y)>=0&&(w)>0&&(h)>0&&(x)+(w)<=240&&(y)+(h)<=320)
typedef int lv_layer_t,lv_event_t;
#define lv_event_get_layer(e) NULL
static int graph_mode,marker,points[96];
static void segment(int*c,int x,int y,int a,int b,int w,unsigned col){
 assert(x>=0&&a>=0&&x<216&&a<216&&y>=0&&b>=0&&y<176&&b<176&&w>0);
}
'''
plot=Path('main/studio_plot.inc').read_text()
unit+=plot[plot.index('static void paint'):plot.index('static void setup_plot')]
unit+=r'''
static void plot(int m,int k,const int *v,int n){
 assert(n<=96);graph_mode=m;marker=k;if(n)memcpy(points,v,n*sizeof(int));paint(NULL);
}
static void hide_plot(void){}
'''
display=Path('main/display.inc').read_text(encoding='utf8')
unit+=display[:display.index('    if(lv_obj_get_style_x(o')]+'''    if(check_bar&&o==lines[5]){assert(x==80&&y==148&&w==132&&align==2&&strcmp(text,"BAR 001 /")==0);bar_seen++;}
    if(check_bar&&o==lines[7]){assert(x==217&&y==148&&w==11&&align==0&&text[0]==48+check_bar&&!text[1]);beat_seen++;}
    assert(x>=0&&x+w<=240&&y>=0&&y+f->line_height<=320&&strlen(text)<112);
}
'''+display[display.index('#define LEFT'):]
unit+=r'''
static void frame(void){clock_us+=15000;render_muse(ui,clock_us);count_frames++;}
int main(void){
 for(int i=0;i<10;i++)lines[i]=objs+i;
 jump(LIVE,0);frame();
 for(int i=0;i<96;i++){check_bar=i/24+1;ui.pulse=i+1;frame();}
 check_bar=0;assert(beat_seen==96&&bar_seen==96);puts("PASS fixed BAR and beat anchors for 96 clocks");
 ui.bpm=ui.live_bpm=24000;ui.playing=1;audio_status=1;hz10=4401;screen_sample.hz10=4401;
 spectrum_init();
 for(int lang=0;lang<2;lang++){
 pref.en=lang;
 for(int id=LIVE;id<=NAME;id++){
 if(id==TOOL||id==PARAM||id==NAME)continue;
 jump(id,0);frame();for(int i=0;i<length();i++){sel=i;frame();clock_us+=100000;frame();}
 }
 for(int p=VISION;p<=SCALE;p++){
 page=p;enter_app();jump(TOOL,0);audio_status=1;hz10=4401;
 for(int i=0;i<72;i++){ui.pulse=i*96+1;meter_view=i%6;frame();}
 layer=OPTIONS;for(int i=0;i<length();i++){sel=i;frame();item=action_at(i);if(item>=20)continue;
 layer=VALUE;if(choice_count())for(int j=0;j<length();j++){sel=j;frame();}layer=OPTIONS;}
 }
 page=SOUND;layer=VIEW;frozen=true;int before=samples;
 for(int j=0;j<6;j++){meter_view=j;frame();}assert(samples==before);
 jump(NAME,0);begin_reel(true);frame();reel.mode=2;
 for(int g=0;g<4;g++){reel.group=g;for(int d=-1;d<=1;d+=2)for(int i=0;i<group_size();i++){roll(d,clock_us);for(int j=0;j<7;j++)frame();}}
 }
 printf("PASS %d simulated Beta 1 display frames, bounds, frozen snapshot, keyboard and wheel\n",count_frames);
}
'''
Path('build/render.c').write_text(unit,encoding='utf8')
subprocess.run([*sys.argv[1:],'-std=c11','-Imain','build/render.c','-o','build/render.exe'],check=True)
subprocess.run(['build/render.exe'],check=True)
