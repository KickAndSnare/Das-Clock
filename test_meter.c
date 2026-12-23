#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
typedef struct {int x,y,w;bool hidden;char text[24];} lv_obj_t;
static lv_obj_t controls[11];
static unsigned created;
static lv_obj_t *lv_label_create(lv_obj_t *screen){return &controls[created++];}
#define lv_obj_set_pos(o,a,b) ((o)->x=a,(o)->y=b)
#define lv_obj_set_width(o,a) ((o)->w=a)
#define lv_label_set_long_mode(o,a)
#define lv_obj_set_style_text_font(o,a,b)
#define lv_obj_set_style_text_align(o,a,b)
#define lv_obj_set_style_text_color(o,a,b)
#define lv_obj_add_flag(o,a) ((o)->hidden=true)
#define lv_obj_remove_flag(o,a) ((o)->hidden=false)
#define lv_label_get_text(o) ((o)->text)
#define lv_label_set_text(o,a) strcpy((o)->text,a)
#include "main/meter.inc"
int main(void){
    meter_layout(NULL);
    unsigned bars[]={1,9,10,11,18,88,99,100,111,888,999,1000,9999,10000,44739242};
    for(int en=0;en<2;en++){
        for(int j=0;j<sizeof bars/sizeof bars[0];j++){
            for(int k=0;k<4;k++){
                meter_draw(true,(bars[j]-1)*96+1+24*k,en);
                assert(!strcmp(meter[0]->text,en?"BAR":"小节"));
                assert(!strcmp(meter[9]->text,en?"BEAT":"拍"));
                assert(meter[10]->text[0]=='1'+k);
                char s[10]="",expect[12];
                for(int i=1;i<=8;i++)strcat(s,meter[i]->text);
                snprintf(expect,sizeof expect,"%03u",bars[j]);
                assert(!strncmp(s,expect,strlen(expect)));
                for(int i=0;i<11;i++){
                    assert(!meter[i]->hidden && meter[i]->y==139);
                    assert(meter[i]->x==(i==0?15:i==9?150:i==10?209:57+(i-1)*11));
                    if(i)assert(meter[i-1]->x+meter[i-1]->w<=meter[i]->x);
                }
            }
        }
        meter_draw(false,0,en);
        for(int i=0;i<11;i++)assert(meter[i]->hidden);
    }
    puts("PASS: 120 meter layouts, anchor coordinates, digits, language, hide/show");
}
