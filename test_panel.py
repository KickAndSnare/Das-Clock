from pathlib import Path
import sys,subprocess
src=Path("main/actions.inc").read_text(encoding="utf8")
unit=r'''
#include "panel.h"
#include <stdatomic.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum { BSP_BTN_UP,BSP_BTN_DOWN,BSP_BTN_OK };
enum { BSP_BTN_PRESS,BSP_BTN_LONG,BSP_BTN_RELEASE };
typedef int bsp_btn_t,bsp_btn_ev_t,nvs_handle_t,QueueHandle_t;
typedef struct {unsigned char val[6];} ble_addr_t;
static int ble_addr_cmp(ble_addr_t*a,ble_addr_t*b){return memcmp(a,b,sizeof *a);}
static struct {bool playing; int bpm,interval[4],serial[4];ble_addr_t addr[4];} ui;
static atomic_int nudge,toggle,delta,grid,group_join,align_request,request[4];
#define BSP_BTN_MV_RELEASED_MIN 1900
static int mv;
static bool bsp_button_still_down(int key){return mv<1900;}
static int bsp_button_read_mv(void){return mv;}
#define portENTER_CRITICAL(x)
#define portEXIT_CRITICAL(x)
static void wake(void *p){ui.bpm+=atomic_exchange(&delta,0);}
static void bsp_display_backlight(int l){}
'''
unit+=src[:src.index('static void key(')]+src[src.index('typedef struct {ble_addr_t'):]
unit+=r'''
static int64_t tm=1000000;
static void hit(int b,bool hold){
 handle((press){b,BSP_BTN_PRESS,tm});
 if(hold){tm+=500000;handle((press){b,BSP_BTN_LONG,tm});periodic(tm);}
 tm+=100000;
 handle((press){b,BSP_BTN_RELEASE,tm});
 tm+=100000;
}
int main(void){
 for(int b=40;b<=240;b++){
   for(int l=20;l<=100;l+=20) for(int flags=0;flags<4;flags++){
     prefs p={b*100,l,flags&1,flags&2};
     assert(pack(unpack(pack(p)))==pack(p));
   }
   taps r={0};
   for(int j=1;j<=8;j++){
     unsigned v=tap(&r,1000000LL+j*60000000LL/b);
     assert(v==(j==1?0:b));
   }
 }
 prefs old=unpack(0x02000000u|123|(80<<8)|(1<<16));
 assert(old.bpm==12300 && old.light==80 && old.en && !old.beat);
 for(int v=4000;v<=24000;v++){prefs p={v,60,1,1};assert(unpack(pack(p)).bpm==v);}
 ui.bpm=7845;
 hit(0,0);assert(ui.bpm==7945);hit(0,0);assert(ui.bpm==8045);
 hit(0,0);hit(0,0);assert(ui.bpm==8245);
 hit(1,0);hit(1,0);assert(ui.bpm==8045);
 ui.bpm=7100;
 handle((press){0,BSP_BTN_PRESS,tm});
 handle((press){0,BSP_BTN_LONG,tm+=500000});
 for(int i=0;i<12;i++){periodic(tm);tm+=80000;assert(ui.bpm==7300+100*i);}
 handle((press){0,BSP_BTN_RELEASE,tm});periodic(tm+=400000);assert(ui.bpm==8400);
 hit(2,1);assert(!toggle && page==MENU);
 for(int j=0;j<4;j++)hit(1,0);hit(2,0);assert(page==TOOLS && !toggle);
 hit(2,0);assert(page==CONTROL);ui.interval[0]=1;ui.serial[0]=13;
 hit(2,0);assert(request[0]==13 && !toggle);
 hit(2,1);assert(page==TOOLS && row==0 && !toggle);
 hit(2,1);assert(page==MENU && row==4 && !toggle);
 hit(2,1);assert(page==HOME && !toggle);
 hit(2,0);assert(toggle);toggle=0;ui.playing=true;
 hit(2,1);assert(!toggle && page==MENU);
 hit(0,0);hit(0,0);hit(2,0);assert(page==SETUP);
 hit(2,0);assert(pref.en);
 hit(1,0);hit(1,0);hit(1,0);hit(2,0);assert(page==NAMES);
 ui.addr[0].val[0]=17;hit(2,0);assert(page==EDIT);
 hit(0,0);for(int i=0;i<8;i++)hit(2,0);
 assert(page==NAMES && !strcmp(book[find_name(ui.addr[0])].name,"A"));
 assert(find_name(ui.addr[1])!=find_name(ui.addr[0]));
 hit(2,0);assert(page==EDIT);
 handle((press){0,BSP_BTN_PRESS,tm});
 handle((press){0,BSP_BTN_LONG,tm+=500000});
 for(int i=0;i<10;i++){periodic(tm);tm+=85000;}
 assert(draft.name[0]=='L');
 mv=3000;periodic(tm);assert(draft.name[0]=='L');mv=100;
 handle((press){0,BSP_BTN_RELEASE,tm});periodic(tm+=500000);
 assert(draft.name[0]=='L' && repeating==-1);
 hit(1,1);assert(draft.name[0]=='J');
 hit(2,1);assert(page==NAMES && row==0 && !strcmp(book[0].name,"A"));
 hit(2,1);assert(page==SETUP && row==3);
 hit(2,1);assert(page==MENU && row==5);
 for(int i=MENU;i<=NAMES;i++){
   if(i==TAP||i==INFO) continue;
   go(i,0);handle((press){1,BSP_BTN_PRESS,tm});
   handle((press){1,BSP_BTN_LONG,tm+=500000});
   periodic(tm);periodic(tm+=165000);
   assert(row==3 && page==i);
   handle((press){1,BSP_BTN_RELEASE,tm});
   periodic(tm+=500000);assert(row==3 && repeating==-1);
 }
 go(TOOLS,4);hit(2,0);assert(group_join);hit(2,0);assert(!group_join);hit(1,0);hit(2,0);assert(page==MENU);
 go(CONTROL,4);hit(2,0);assert(align_request && !toggle);align_request=0;
 hit(1,0);hit(2,0);assert(page==TOOLS && row==0);
 go(MENU,0);hit(2,0);assert(page==DJ && !align_request);
 int steps[]={400,100,800};
 ui.bpm=12000;
 for(int i=0;i<3;i++){
   assert(dj_mode==i);
   for(int b=0;b<2;b++){
     ui.playing=false;hit(b,1);assert(!nudge && ui.bpm==12000);
     ui.playing=true;
     handle((press){b,BSP_BTN_PRESS,tm});
     assert(nudge==(b?-steps[i]:steps[i]));
     handle((press){b,BSP_BTN_LONG,tm+=380000});periodic(tm);
     assert(nudge==(b?-steps[i]:steps[i]) && ui.bpm==12000);
     handle((press){b,BSP_BTN_RELEASE,tm+=20000});assert(!nudge);
   }
   hit(2,0);
 }
 assert(dj_mode==DJ_ONE);
 for(int m=DJ_ONE;m<=DJ_HUNDREDTH;m++){
   ui.bpm=12000;
   handle((press){0,BSP_BTN_PRESS,tm});
   assert(ui.bpm==12000+increments[m]);
   handle((press){0,BSP_BTN_LONG,tm+=380000});
   for(int i=0;i<12;i++){periodic(tm);tm+=80000;}
   handle((press){0,BSP_BTN_RELEASE,tm});periodic(tm+=90000);
   assert(ui.bpm==12000+13*increments[m] && repeating<0);
   hit(2,0);
 }
 assert(dj_mode==DJ_SNAP);ui.bpm=12035;hit(0,0);assert(ui.bpm==12100);
 ui.bpm=12035;hit(1,0);assert(ui.bpm==12000);hit(2,0);
 assert(dj_mode==DJ_TEN);hit(2,0);assert(!dj_mode);ui.playing=true;mv=50;
 handle((press){0,BSP_BTN_PRESS,tm});assert(nudge==400);
 periodic(tm+=5000);handle((press){0,BSP_BTN_RELEASE,tm});assert(!nudge);
 handle((press){1,BSP_BTN_PRESS,tm});assert(nudge==-400);
 handle((press){1,BSP_BTN_LONG,tm+=500000});periodic(tm+=500000);assert(nudge==-400);
 mv=3000;periodic(tm+=5000);periodic(tm+=5000);assert(!nudge);
 handle((press){1,BSP_BTN_RELEASE,tm});mv=0;hit(0,0);hit(0,0);
 assert(!nudge && !toggle && ui.bpm==12000 && page==DJ);
 hit(2,0);hit(2,0);hit(2,0);hit(0,0);assert(dj_mode==DJ_ONE && ui.bpm==12100);
 hit(2,0);hit(0,0);assert(dj_mode==DJ_TENTH && ui.bpm==12110);
 hit(2,0);hit(1,0);assert(dj_mode==DJ_HUNDREDTH && ui.bpm==12109);
 hit(0,1);assert(ui.bpm==12111 && repeating<0);
 hit(2,0);assert(dj_mode==DJ_SNAP);hit(2,0);assert(dj_mode==DJ_TEN);hit(2,0);assert(!dj_mode);hit(0,0);assert(ui.bpm==12111 && !nudge);
 puts("PASS: first-level DJ, 1 / 0.1 / 0.01 steps, legacy config, two single presses");
 ui.playing=false;handle((press){0,BSP_BTN_PRESS,tm});assert(!nudge);
 ui.playing=true;handle((press){0,BSP_BTN_PRESS,tm});assert(nudge==400);
 hit(2,1);assert(page==MENU && row==0 && !nudge && !toggle);
 puts("PASS: resync in control, DJ short, long, rapid taps, release guard, exit, stopped lockout");
 go(INFO,0);hit(2,1);assert(page==TOOLS && row==3);
 go(SOURCE,0);hit(2,0);ui.bpm=9600;hit(2,0);tm+=300000;hit(2,0);assert(ui.bpm==9600 && tapped==120 && rhythm.n==1);
 hit(0,0);assert(page==HOME && ui.bpm==12000 && !toggle);go(TAP,0);
 hit(2,1);assert(page==SOURCE && row==0 && rhythm.n==1 && !toggle);
 puts("PASS: repeat scroll, release guard, back hierarchy, discard edit, tap isolation");
 go(SETUP,4);hit(2,0);assert(snap_hold);go(HOME,0);ui.bpm=7800;hit(0,1);assert(ui.bpm==8000);hit(0,1);assert(ui.bpm==9000);hit(1,1);assert(ui.bpm==8000); puts("PASS: tap, settings, single/rapid taps/hold, OK isolation, menus, per-address naming, control");
}
'''
Path('build/panel_test.c').write_text(unit,encoding='utf8')
subprocess.run([*sys.argv[1:],'-std=c11','-Imain','build/panel_test.c','-o','build/panel_test.exe'],check=True)
subprocess.run(['build/panel_test.exe'],check=True)


