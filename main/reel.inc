typedef struct {ble_addr_t addr;char name[7];} legacy_name;
static bool valid_name(const char *s){
    if(!memchr(s,0,25))return false;
    for(int n=0;*s;n++){
        if(n==8)return false;
        int j=0;
        for(;j<NUM(letters);j++)if(!strncmp(s,letters[j],strlen(letters[j])))break;
        if(j==NUM(letters))return false;
        s+=strlen(letters[j]);
    }
    return true;
}
static void import_names(legacy_name *old){
    for(int i=0;i<16;i++){
        old[i].name[6]=0;
        if(strspn(old[i].name,alphabet)!=strlen(old[i].name))continue;
        book[i].addr=old[i].addr;
        memcpy(book[i].name,old[i].name,7);
    }
}
// UI-only draft. Stored song glyph indices remain compatible with live51.
static struct {bool song;int len,at,focus,mode,group,idx,dir;int64_t moved;uint8_t data[8];} reel;
static int group_size(void){return (int[]){26,10,6,NUM(letters)-42}[reel.group];}
static int glyph(int off){
    int n=wrap(reel.idx+off,group_size());
    if(reel.group==2)return (int[]){0,37,38,39,NUM(letters)-2,NUM(letters)-1}[n];
    return (int[]){1,27,0,40}[reel.group]+n;
}
static void begin_reel(bool song){
    memset(&reel,0,sizeof reel);reel.song=song;reel.len=8;
    if(song)memcpy(reel.data,cfg.title[slot_index],8);
    else{
        const char *p=draft.name;
        for(int i=0;i<8&&*p;i++){
            int j=0;
            for(;j<NUM(letters);j++)if(!strncmp(p,letters[j],strlen(letters[j])))break;
            if(j==NUM(letters))break;
            reel.data[i]=j;p+=strlen(letters[j]);
        }
    }
}
static void roll(int d,int64_t now){
    if(reel.mode==2){reel.idx=wrap(reel.idx+d,group_size());reel.dir=d;reel.moved=now;}
    else if(reel.mode==1)reel.group=wrap(reel.group+d,4);
    else{reel.focus=wrap(reel.focus+d,reel.len+5);if(reel.focus<reel.len)reel.at=reel.focus;}
}
static int reel_ok(void){
    int i=reel.at,n=reel.len;
    if(reel.mode==2){
        reel.data[i]=glyph(0);reel.mode=0;reel.at=reel.focus=bound(i+1,0,n-1);return 0;
    }
    if(reel.mode==1){reel.mode=2;reel.idx=0;reel.moved=0;return 0;}
    if(reel.focus<n){
        int c=reel.data[i];
        reel.group=c==0?0:c<=26?0:c<=36?1:c<=39||c>=NUM(letters)-2?2:3;
        reel.idx=0;reel.mode=2;reel.moved=0;
        for(int j=0;j<group_size();j++)if(glyph(j)==c){reel.idx=j;break;}
    }else switch(reel.focus-n){
        case 0:reel.group=0;reel.mode=1;break;
        case 1:memmove(reel.data+i,reel.data+i+1,n-i-1);reel.data[n-1]=0;reel.focus=i;break;
        case 2:memmove(reel.data+i+1,reel.data+i,n-i-1);reel.data[i]=0;reel.focus=i;break;
        case 3:return 1;
        case 4:return -1;
    }
    return 0;
}
