#include "../game.h"
#include <cstdio>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f)return 3;play::State s;bool ok=fread(&s,sizeof s,1,f)==1&&fgetc(f)==EOF;fclose(f);if(!ok||!play::valid(s))return 4;
 const int edit=play::findEdit(s,0,2,0); if(edit<0)return 5;
 printf("player=%d,%d depth=%u hp=%u wood=%u planks=%u steps=%u turn=%u edits=%u tile(0,2,0)=%d\n",s.x,s.y,s.depth,s.hp,s.items[play::Iwood],s.items[play::Iplank],s.steps,s.turn,s.count,s.edits[edit].tile);
 return s.x==0&&s.y==1&&s.items[play::Iplank]==2&&s.turn>=7&&s.edits[edit].tile==world::grass?0:1;
}
