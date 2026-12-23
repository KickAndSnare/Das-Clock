from pathlib import Path
import sys,subprocess
src=Path('test_live.py').read_text(encoding='utf8')
exec(src[:src.rindex("unit+=r'''")])
unit=unit.replace("bool playing;unsigned pulse;","bool playing,joining,aligning,active[4],pending[4];unsigned id[4],pulse,live_bpm,count,worst,span,missed;")
unit+=r'''
#define N 4
#define TXT(z,e) (pref.en?(e):(z))
static int64_t clock_us=2000000;
#define esp_timer_get_time() clock_us
typedef struct {ble_addr_t a;uint8_t state;} identity;
static identity known[16];
static int64_t seen_at[16];
static int find_peer(ble_addr_t a){return 0;}
static int chosen=-1;
static atomic_int history_dirty,scan_window,auto_link,drop_serial;
#define nvs_get_u8(...) 0
#define nvs_get_blob(...) 1
#define nvs_set_u8(...) 0
#define nvs_set_blob(...) 0
#define ESP_OK 0
#define DIM 1
#define WHITE 2
#define GOLD 3
#define MINT 4
#define DARK 5
#define TILE 6
#define TRACK 7
#define box(...) ((void)0)
#define lv_obj_add_flag(...) ((void)0)
#define lv_obj_set_style_text_font(...) ((void)0)
#define lv_label_set_text(...) ((void)0)
#include "menus.inc"
static void line(int i,int y,unsigned c,const char *fmt,...){}
#include "options.inc"
#include "shell.inc"
'''
unit+=Path('main/display.inc').read_text(encoding='utf8').split('#define PICK')[1].split('\n',1)[1].split('static void place')[0]
unit+=r'''
static void press_button(int b,int longpress){
 key_event((press){b,0,clock_us},&ui);
 if(longpress)key_event((press){b,1,clock_us+=390000},&ui);
 key_event((press){b,2,clock_us+=50000},&ui);
}
#define ok() press_button(2,0)
#define backkey() press_button(2,1)
#define down() press_button(1,0)
#define up() press_button(0,0)
int main(void){
 ui.bpm=12000;ui.playing=true;ui.serial[0]=77;ui.interval[0]=8;
 load_shell();backkey();assert(screen_id==SWITCH&&!toggle);ok();ok();assert(request[0]==77);
 backkey();down();ok();assert(screen_id==TEMPO);up();assert(!nudge);backkey();down();ok();ok();assert(screen_id==ASK);down();ok();fprintf(stderr,"id=%d song=%d bpm=%d prev=%d sel=%d\n",screen_id,songs[0],ui.bpm,prev_screen,sel);assert(screen_id==SONG&&songs[0]==12000);
 assert(cfg.title[0][0]==19);down();down();ok();ok();down();ok();assert(reel.data[0]==20);up();up();up();ok();assert(cfg.title[0][0]==20);
 ok();ok();down();backkey();backkey();assert(cfg.title[0][0]==20);
 sel=8;ok();down();ok();assert(songs[1]==12000&&cfg.title[1][0]==20&&songs[0]==0);
 backkey();down();ok();assert(page==VISION);backkey();down();ok();ok();ok();clock_us+=450000;ok();assert(tapped==120);down();assert(tap_value()==6000);up();backkey();assert(ui.bpm==12000);
 backkey();assert(screen_id==STUDIO);
 for(int i=1;i<=6;i++){sel=i;ok();assert(screen_id==TOOL);backkey();assert(screen_id==STUDIO&&!audio_page&&!gate);}
 legacy_name prior[16]={0};prior[0].addr.val[0]=42;strcpy(prior[0].name,"OLD123");
 import_names(prior);assert(valid_name(book[0].name)&&!strcmp(book[0].name,"OLD123"));
 selected_addr=prior[0].addr;jump(DEVICE,1);ok();assert(reel.len==8&&!reel.song);
 for(int j=0;j<6;j++)down();
 ok();ok();ok();down();ok();assert(reel.at==7);down();down();down();down();ok();
 assert(!strcmp(book[0].name,"OLD123AB")&&cfg.title[1][0]==20);
 ok();for(int j=0;j<8;j++)reel.data[j]=40+j;reel.focus=11;ok();
 assert(valid_name(book[0].name)&&strlen(book[0].name)==24);
 ok();for(int j=0;j<8;j++)assert(reel.data[j]==40+j);backkey();
 assert(!valid_name("123456789"));assert(valid_name("AB_CD+12"));
 puts("PASS six-to-eight migration, UTF-8 alias round trip and isolated song");
 jump(STUDIO,5);ok();ok();ok();assert(chord_count==3&&gate);tick_shell(clock_us+1000000);assert(!gate);
 ok();down();ok();assert(length()==17);down();ok();assert(cfg.kind[0]==1&&layer==OPTIONS);
 backkey();backkey();sel=4;ok();ok();sel=4;ok();assert(voice_key==72);ok();sel=5;ok();assert(voice_key==60);
 backkey();sel=3;ok();ok();int oldflat=cfg.flat;ok();assert(cfg.flat!=oldflat);
 backkey();sel=2;ok();ok();assert(frozen);up();assert(frozen&&meter_view==1);ok();assert(!frozen);backkey();
 for(int w=0;w<2;w++){
    pref.en=w;
    for(page=VISION;page<=SCALE;page++){
        screen_id=TOOL;layer=OPTIONS;int n=length();
        for(int j=0;j<n;j++){
            char a[48]={0},b[48]={0};row_text(j,&ui,a,b);assert(*a);
            item=action_at(j);if(item>=20)continue;
            layer=VALUE;
            for(int k=0;k<choice_count();k++){a[0]=b[0]=0;row_text(k,&ui,a,b);assert(*a);}
            layer=OPTIONS;
        }
    }
 }
 puts("PASS audition, type picker, transpose, flats, frozen frame and dual-language menus");
 for(int l=0;l<2;l++){
 pref.en=l;
 for(screen_id=0;screen_id<=NAME;screen_id++){
 if(screen_id==TOOL){page=SYNTH;layer=OPTIONS;}
 assert(*heading());for(int j=0;j<length();j++){char a[48]={0},b[48]={0};row_text(j,&ui,a,b);assert(*a);}
 }}
 for(int len=6;len<=8;len+=2)for(int cat=0;cat<(len==6?3:4);cat++){
 begin_reel(len==8);reel.group=cat;reel.mode=2;
 for(int i=0;i<100;i++){roll(1,clock_us);for(int j=-2;j<=2;j++)assert(glyph(j)>=0&&glyph(j)<NUM(letters));}}
 int16_t pcm[160];int gain=0;shape=0;chord_count=3;chord_notes[0]=60;chord_notes[1]=64;chord_notes[2]=67;
 chord_block(pcm,3,10,&gain);int peak=0;for(int i=0;i<160;i++)if(abs(pcm[i])>peak)peak=abs(pcm[i]);
 assert(peak>0&&peak<20000);monitor_block(pcm,1,0);for(int i=0;i<160;i++)assert(!pcm[i]);
 assert(!toggle);puts("PASS alpha3 shell: switch, tracks, nudge, create, wheel commit/cancel, reorder, tap isolation, tools, bilingual menus, bounds");
}
'''
Path('build/shell.c').write_text(unit,encoding='utf8')
subprocess.run([*sys.argv[1:],'-std=c11','-Imain','build/shell.c','-o','build/shell.exe'],check=True)
subprocess.run(['build/shell.exe'],check=True)


