from pathlib import Path
import subprocess,sys
s=r'''
#include <stdint.h>
#include <stdatomic.h>
#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#define portENTER_CRITICAL(x)
#define portEXIT_CRITICAL(x)
#define N 4
#define BLE_ERR_REM_USER_CONN_TERM 0
typedef int ble_addr_t;
static int ble_addr_cmp(int*a,int*b){return *a-*b;}
static int64_t now;
static int64_t esp_timer_get_time(void){return now;}
static bool playing;
static int closed;
static void ble_gap_terminate(int c,int why){closed=c;}
static struct {int attr,serial,conn;}devices[4];
#include "peers.inc"
int main(){
 scan_window=10;link_work();assert(until_scan==10000000);
 assert(!observe(42));chosen=0;assert(!observe(41));assert(observe(42));
 trusted(42);assert(observe(42));auto_link=0;assert(!observe(42));
 known[0].state=3;auto_link=1;assert(!observe(42));
 chosen=0;now=11000000;link_work();assert(chosen<0&&!until_scan);
 devices[0].serial=2;devices[0].attr=1;devices[0].conn=9;
 drop_serial=1;link_work();assert(!closed);drop_serial=2;link_work();assert(closed==9);
 for(int i=100;i<150;i++)assert(!observe(i));
 assert(find_peer(42)==0);
 puts("PASS discovery, identity selection, reconnect, block, expiry, serial guard, capacity");
}
'''
Path('build/peers.c').write_text(s)
subprocess.run([*sys.argv[1:],'-std=c11','-Imain','build/peers.c','-o','build/peers.exe'],check=True)
subprocess.run(['build/peers.exe'],check=True)
