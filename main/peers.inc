// Discovery and history. BLE callbacks and UI exchange fixed snapshots under lock.
typedef struct {ble_addr_t a; uint8_t state;} identity;
static identity known[16];
static int64_t seen_at[16];
static int chosen=-1;
static atomic_int scan_window,auto_link=1,drop_serial,history_dirty;
static int64_t until_scan;
static int find_peer(ble_addr_t a){
    for(int i=0;i<16;i++)if(known[i].state&&!ble_addr_cmp(&a,&known[i].a))return i;
    return -1;
}
static bool observe(ble_addr_t a){
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    int j=find_peer(a);
    if(j<0)for(int i=0;i<16;i++)if(!known[i].state||(known[i].state==1&&now-seen_at[i]>15000000&&chosen!=i)){
        known[i]=(identity){a,1};j=i;break;
    }
    if(j>=0)seen_at[j]=now;
    bool accept=j>=0&&(chosen==j||(chosen<0&&auto_link&&known[j].state==2));
    if(j==chosen&&j>=0)chosen=-1;
    portEXIT_CRITICAL(&lock);
    return accept;
}
static void trusted(ble_addr_t a){
    portENTER_CRITICAL(&lock);
    int i=find_peer(a);
    if(i>=0&&known[i].state!=2){known[i].state=2;history_dirty=1;}
    portEXIT_CRITICAL(&lock);
}
static void link_work(void){
    int id=atomic_exchange(&drop_serial,0);
    if(!playing&&id)for(int i=0;i<N;i++)if(devices[i].attr&&devices[i].serial==id)
        ble_gap_terminate(devices[i].conn,BLE_ERR_REM_USER_CONN_TERM);
    int span=atomic_exchange(&scan_window,0);
    if(span&&!playing)until_scan=esp_timer_get_time()+span*1000000LL;
    if(until_scan&&esp_timer_get_time()>until_scan){
        until_scan=0;
        portENTER_CRITICAL(&lock);chosen=-1;portEXIT_CRITICAL(&lock);
    }
}
