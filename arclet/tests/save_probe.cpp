#include "coop/wire.h"
#include <cstdio>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f)return 3;uint8_t raw[2+coop::MAX_IMAGE];auto count=fread(raw,1,sizeof raw,f);bool ok=count>=4&&count>=2u+raw[0]+256u*raw[1]&&fgetc(f)==EOF;fclose(f);coop::View v;if(!ok||!coop::decode(raw+2,unsigned(raw[0])+(unsigned(raw[1])<<8),v))return 4;play::State s=v.state;v.players[0].apply(s);
 const int edit=play::findEdit(s,0,2,0); if(edit<0)return 5;
 printf("player=%d,%d depth=%u hp=%u wood=%u planks=%u steps=%u turn=%u edits=%u tile(0,2,0)=%d\n",s.x,s.y,s.depth,s.hp,s.items[play::Iwood],s.items[play::Iplank],s.steps,s.turn,s.count,s.edits[edit].tile);
 return s.x==0&&s.y==1&&s.items[play::Iplank]==2&&s.turn>=7&&s.edits[edit].tile==world::grass?0:1;
}
