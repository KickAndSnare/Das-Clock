from pathlib import Path
import sys,subprocess
src=Path('test_panel.py').read_text(encoding='utf8')
exec(src[:src.index("unit+=r'''")])
unit=unit.replace('bool playing;','bool playing;unsigned pulse;')
live=Path('main/live.inc').read_text(encoding='utf8')
unit+='''
#include "analyzer.h"
#include "music.inc"
static atomic_int queued_speed, remaining;
#define xQueueReset(q) ((void)0)
'''+live[live.index('static atomic_int audio_page'):live.index('static void load_live')]+live[live.index('static int detected_tempo'):]
unit+=r'''
static int64_t stamp=1000000;
static void event(int b,int e){
    press k={b,e,stamp};
    dispatch_key(k);
}
static void hit(int b,int hold){
    event(b,0);if(hold)event(b,1);event(b,2);stamp+=500000;
}
static void pick(int i){hit(2,0);assert(layer==OPTIONS);item=i;hit(2,0);}
int main(){
 assert(seconds_left(16*96,12000)==32 && seconds_left(64*96,4000)==384 && seconds_left(1,24000)==1);
 practice_start=1000000;assert(practice_pulse(33000000,12000)==16*96);practice_start=0;
 puts("PASS countdown, independent practice, 120 BPM / 16 bars = 32 seconds");
 ui.playing=true;ui.bpm=12785;ui.pulse=500;
 go(HOME,0);assert(page==HOME);
 hit(2,1);assert(page==MENU);hit(0,0);hit(2,0);
 assert(page==BANK && !toggle);
 for(int i=1;i<9;i++){
    if(i==1){hit(2,1);assert(page==MENU && row==6);hit(1,0);}
    if(i==4){hit(2,1);hit(0,0);hit(2,0);assert(page==BANK);}
    if(i!=4)hit(1,0);
    hit(2,0);
    if(i==3){assert(page==SOURCE);hit(1,0);hit(2,0);}
    assert(page==LAUNCH+i);
    if(i==1){
        hit(2,0);hit(2,0);assert(songs[0]==12785 && songs_dirty);
        pick(1);hit(0,0);for(int j=0;j<8;j++)hit(2,0);
        char name[32];title_text(name,cfg.title[0]);assert(!strcmp(name,"A"));
        pick(1);hit(0,0);hit(2,1);hit(2,1);assert(cfg.title[0][0]==1);
        pick(3);hit(1,0);hit(2,0);assert(cfg.bars[0]==1);
        ui.bpm=12000;pick(0);assert(queued_speed==12785+(4<<16) && ui.bpm==12000);
        pick(0);assert(queued_speed==-1);queued_speed=0;
        pick(6);hit(2,0);assert(songs[1]==12785 && cfg.title[1][0]==1);
        pick(7);hit(2,0);assert(songs[0]==12785);
    }
    if(i==2){pick(0);assert(phrase_origin==5);hit(1,0);assert(phrases[cfg.phrase]==32);}
    if(i==3){detected=14400;hit(0,0);pick(0);assert(ui.bpm==7200);}
    if(i==4){
      hit(2,0);assert(frozen);
      for(int j=0;j<5;j++)hit(1,0);
      assert(meter_view==5 && frozen);pick(0);hit(0,0);hit(2,0);assert(cfg.offset==1 && frozen);
      hit(2,0);assert(!frozen);
    }
    if(i==5){
      pick(0);assert(gate);event(0,0);event(0,1);
      for(int j=0;j<10;j++){live_repeat(stamp);stamp+=150000;}
      event(0,2);live_repeat(stamp);assert(note==71);
      pick(1);hit(1,0);hit(2,0);assert(shape==1);
      pick(1);hit(1,0);hit(2,1);assert(shape==1);hit(2,1);
    }
    if(i==6){pick(0);hit(0,0);hit(2,0);assert(cfg.ref==11);}
    if(i>=7){
       int w=i==8;
       for(int j=0;j<(w?NUM(scales):NUM(chords));j++){
          cfg.kind[w]=j;
          for(int k=0;k<(w?1:key_count(lookup(w)));k++){
             inversion=k;
             for(int n=1;n<key_count(lookup(w));n++)assert(lookup_note(w,n)>lookup_note(w,n-1));
          }
       }
       pick(w?2:3);live_repeat(stamp);assert(gate);
    }
    if(i!=3)hit(2,1);
    assert(page==(i<3?MENU:i==3?HOME:BANK) && !audio_page && !gate);
    assert(!toggle && !nudge && ui.playing && ui.pulse==500);
 }
 puts("PASS two sections, 9 apps, names, ramp settings, confirmation, copy, freeze, transpose hold, harmony, audition");
}
'''
Path('build/live_test.c').write_text(unit,encoding='utf8')
subprocess.run([*sys.argv[1:],'-std=c11','-Imain','build/live_test.c','-o','build/live_test.exe'],check=True)
subprocess.run(['build/live_test.exe'],check=True)

