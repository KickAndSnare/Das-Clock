from pathlib import Path
import sys,subprocess,re
src=Path('components/bsp/src/bsp_button.c').read_text(encoding='utf8')
pins=Path('components/bsp/include/bsp_pins.h').read_text(encoding='utf8')
unit=r'''
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <assert.h>
typedef int bsp_btn_t;
enum {BSP_BTN_PRESS,BSP_BTN_LONG,BSP_BTN_RELEASE};
static int events[16],n;
static void *s_user;
static void s_cb(int key,int event,void *arg){assert(n<16);events[n++]=key*10+event;}
'''
unit+='\n'.join(re.findall(r'^#define BSP_BTN_.*',pins,re.M))+'\n'
unit+='static const int BTN_MV[3][2]=BSP_BTN_MV_TABLE;\n'
unit+=src[src.index('// Key lock'):src.index('static void sample_keys')]
unit+=r'''
static int64_t t;
static void sample(int mv,int count){
 while(count--){feed_key(mv,t);t+=5000;}
}
int main(){
 decoder_reset(&s_decoder);
 sample(80,3);assert(!n);sample(80,1);assert(n==1 && events[0]==0);
 sample(2900,4);assert(n==1 && !bsp_button_still_down(0));
 sample(2900,1);assert(n==2 && events[1]==2);
 sample(80,5);sample(2900,5);assert(n==4 && events[2]==0 && events[3]==2);
 sample(900,40);sample(300,2);sample(900,150);sample(2900,6);
 assert(n==7 && events[4]==20 && events[5]==21 && events[6]==22);
 sample(300,79);sample(2900,6);assert(n==9 && events[7]==10 && events[8]==12);
 puts("PASS 15/20 ms, two rapid presses, glitch, single hold event, threshold release");
}
'''
Path('build/keys_test.c').write_text(unit,encoding='utf8')
subprocess.run([*sys.argv[1:],'-std=c11','build/keys_test.c','-o','build/keys_test.exe'],check=True)
subprocess.run(['build/keys_test.exe'],check=True)
