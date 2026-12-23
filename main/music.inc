// A title holds eight selectable glyphs. Index zero represents a space.
static const char *letters[]={" ","A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9","-",".","/","前","奏","主","歌","副","间","桥","尾","声","场","开","返","安","可","夜","梦","光","风","雨","星","海","山","月","日","一","二","三","四","五","六","七","八","九","十","+","_"};
#define NUM(a) ((int)(sizeof(a)/sizeof((a)[0])))
static const char *pitches[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static const char *flats[]={"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
typedef struct {const char *zh,*en,*formula;uint8_t keys[9];} harmony;
static const harmony chords[]={
 {"大三","Major","1 3 5",{0,4,7}},{"小三","Minor","1 b3 5",{0,3,7}},
 {"减三","Dim","1 b3 b5",{0,3,6}},{"增三","Aug","1 3 #5",{0,4,8}},
 {"挂二","Sus2","1 2 5",{0,2,7}},{"挂四","Sus4","1 4 5",{0,5,7}},
 {"属七","7","1 3 5 b7",{0,4,7,10}},{"大七","Maj7","1 3 5 7",{0,4,7,11}},
 {"小七","Min7","1 b3 5 b7",{0,3,7,10}},{"半减七","m7b5","1 b3 b5 b7",{0,3,6,10}},
 {"减七","Dim7","1 b3 b5 bb7",{0,3,6,9}},{"大六","6","1 3 5 6",{0,4,7,9}},
 {"小六","m6","1 b3 5 6",{0,3,7,9}},{"加九","Add9","1 3 5 9",{0,4,7,14}},
 {"大九","Maj9","1 3 5 7 9",{0,4,7,11,14}},{"小九","Min9","1 b3 5 b7 9",{0,3,7,10,14}},
 {"属九","Dom9","1 3 5 b7 9",{0,4,7,10,14}}};
static const harmony scales[]={
 {"自然大调","Major","1 2 3 4 5 6 7",{0,2,4,5,7,9,11}},
 {"自然小调","Natural minor","1 2 b3 4 5 b6 b7",{0,2,3,5,7,8,10}},
 {"多利亚","Dorian","1 2 b3 4 5 6 b7",{0,2,3,5,7,9,10}},
 {"弗里几亚","Phrygian","1 b2 b3 4 5 b6 b7",{0,1,3,5,7,8,10}},
 {"利底亚","Lydian","1 2 3 #4 5 6 7",{0,2,4,6,7,9,11}},
 {"混合利底亚","Mixolydian","1 2 3 4 5 6 b7",{0,2,4,5,7,9,10}},
 {"洛克里亚","Locrian","1 b2 b3 4 b5 b6 b7",{0,1,3,5,6,8,10}},
 {"和声小调","Harmonic minor","1 2 b3 4 5 b6 7",{0,2,3,5,7,8,11}},
 {"旋律小调上行","Melodic minor","1 2 b3 4 5 6 7",{0,2,3,5,7,9,11}},
 {"大调五声","Major pent.","1 2 3 5 6",{0,2,4,7,9}},
 {"小调五声","Minor pent.","1 b3 4 5 b7",{0,3,5,7,10}},
 {"布鲁斯","Blues","1 b3 4 b5 5 b7",{0,3,5,6,7,10}},
 {"全音阶","Whole tone","1 2 3 #4 #5 b7",{0,2,4,6,8,10}}};
static int key_count(const harmony *h){int n=1;while(n<9 && h->keys[n])n++;return n;}
static const int lengths[]={0,4,8,16};
static const int phrases[]={4,8,16,32,64};
static const int stepsizes[]={100,10,1,1000};
typedef struct {
    uint8_t title[8][8],bars[8],phrase,vision,warn,beat_step;
    uint8_t wave,volume,interval,scope,gain,ref,kind[2],flat,root[2],octave;
    int16_t offset;
} preferences;
static preferences cfg={.phrase=2,.warn=1,.volume=4,.ref=10,.octave=2};
static int wrap(int v,int n){return ((v%n)+n)%n;}
static int bound(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static int selector(int v,int n){return v>=0 && v<n?v:0;}
static void sanitize(preferences *p){
    for(int i=0;i<8;i++){
        p->bars[i]%=4;
        for(int j=0;j<8;j++)p->title[i][j]%=NUM(letters);
    }
    p->phrase%=5;p->vision%=3;p->warn%=4;p->beat_step%=4;p->wave%=4;
    p->volume=bound(p->volume,0,10);p->interval%=3;p->scope%=3;p->gain%=5;p->ref%=21;
    p->kind[0]%=NUM(chords);p->kind[1]%=NUM(scales);
    p->root[0]%=12;p->root[1]%=12;p->octave%=4;p->flat%=2;
    p->offset=bound(p->offset,-120,120);
}
static void title_text(char *out,const uint8_t *a){
    int n=8;
    while(n && !a[n-1])n--;
    out[0]=0;
    for(int i=0;i<n;i++)strcat(out,letters[selector(a[i],NUM(letters))]);
}
static const char *pitch(int n){return (cfg.flat?flats:pitches)[wrap(n,12)];}
static const harmony *lookup(int which){return which?scales+cfg.kind[1]:chords+cfg.kind[0];}
static int inversion;
static int lookup_note(int which,int i){
    const harmony *h=lookup(which);
    int n=key_count(h),k=i+(which?0:inversion);
    int note=48+cfg.root[which]+h->keys[k%n]+12*(k/n);
    if(k>=n && !which && h->keys[n-1]>=12)note+=12;
    return note;
}



