// Generate a disclosed mid-game fixture; never use real player saves.
#include "coop/wire.h"
#include <cstdio>
#include <cstring>
int main(int argc,char**argv){
 if(argc!=3)return 2;using namespace play;using namespace coop;
 uint8_t bytes[2+KEEP_IMAGE]{};Session s;s.open(0x100);
 if(!strcmp(argv[1],"seed")){
  set(s.g.s,0,1,0,furnacestation);s.g.s.items[Iironore]=3;s.g.s.items[Icoal]=1;s.players[0].read(s.g.s);
  int n=encode(s,bytes+2,KEEP_IMAGE);bytes[0]=n&255;bytes[1]=n>>8;FILE*f=fopen(argv[2],"wb");if(!f)return 3;bool ok=fwrite(bytes,sizeof bytes,1,f)==1;fclose(f);if(!ok)return 4;
  for(int i=0;i<NR;i++)if(recipes[i].out==Iiron){printf("%d\n",i);return 0;}return 5;
 }
 FILE*f=fopen(argv[2],"rb");if(!f)return 3;bool ok=fread(bytes,sizeof bytes,1,f)==1;fclose(f);View v;
 if(!ok||!decode(bytes+2,bytes[0]+256*bytes[1],v))return 4;
 auto& a=v.players[0];return a.items[Iiron]==1&&!a.items[Icoal]&&!a.items[Iironore]?0:1;
}
