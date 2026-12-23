from pathlib import Path
import sys,subprocess
s=Path('test_live.py').read_text(encoding='utf8')
exec(s[:s.rindex("unit+=r'''")])
unit=unit.replace('unsigned pulse;','unsigned pulse,live_bpm,count;')
unit+=r'''
#include <stdarg.h>
#define TXT(c,e) (pref.en?(e):(c))
#define DIM 1
#define WHITE 2
#define MINT 3
#define GOLD 4
#define TRACK 5
#define TILE 6
#define box(...) ((void)0)
#define lv_obj_add_flag(...) ((void)0)
#define lv_obj_set_style_text_font(...) ((void)0)
#define lv_label_set_text(...) ((void)0)
#define hide_plot() ((void)0)
#define esp_timer_get_time() 1000000
static int copied;
#define xQueueReceive(...) copied++
static atomic_int destination,duration_ticks;
static int labels;
static void line(int i,int y,int color,const char *fmt,...) __attribute__((format(printf,4,5)));
static void line(int i,int y,int color,const char *fmt,...){
    assert(i>=0 && i<10 && y>=0 && y<300);
    char buf[112];
    va_list ap;va_start(ap,fmt);int size=vsnprintf(buf,sizeof buf,fmt,ap);va_end(ap);
    assert(size>=0 && size<sizeof buf);labels++;
}
static void plot(int mode,int mark,const int *v,int count){
    assert(count<=96);
    if(mode==1 || mode==6 || mode==2 || mode==3)
        for(int i=0;i<count;i++)assert(v[i]>=0 && v[i]<76);
}
#include "apps.inc"
int main(void){
    ui.playing=1;ui.bpm=ui.live_bpm=12000;audio_status=1;
    for(int lang=0;lang<2;lang++){
        pref.en=lang;
        for(page=LAUNCH;page<=SCALE;page++){
            layer=VIEW;
            for(int j=0;j<9;j++){row=j;ui.pulse=j*96;live_draw(ui,true);}
            if(page==LAUNCH)continue;
            for(item=0;item<options_count();item++){
                layer=OPTIONS;live_draw(ui,true);
                layer=VALUE;edit_value=0;live_draw(ui,true);
            }
            if(page==SOUND){
                layer=VIEW;frozen=true;copied=0;
                for(int j=0;j<6;j++){meter_view=j;live_draw(ui,false);}
                assert(copied==0);frozen=false;live_draw(ui,false);assert(copied==1);
            }
        }
    }
    printf("PASS %d labels, bilingual views, plot bounds, frozen snapshot\n",labels);
}
'''
Path('build/view_test.c').write_text(unit,encoding='utf8')
subprocess.run([*sys.argv[1:],'-std=c11','-Werror=format','-Imain','build/view_test.c','-o','build/view_test.exe'],check=True)
subprocess.run(['build/view_test.exe'],check=True)

