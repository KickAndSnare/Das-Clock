static const char *device_name(int i,char *buf,__typeof__(ui) *u){
    if(!u->interval[i]) return "----";
    int a=find_name(u->addr[i]);
    if(a>=0 && book[a].name[0]) return book[a].name;
    snprintf(buf,8,"%04X",u->id[i]);return buf;
}

