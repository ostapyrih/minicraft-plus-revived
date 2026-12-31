#include "collect_fixture.h"
#include "domain/game.h"
#include "storage/legacy.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace play;
int main(){
 Game g;g.start(256);assert(valid(g.s));
 // Smallest console: blocked move still turns to face the target.
 assert(g.move(0,1));assert(!g.move(0,1));for(int i=0;i<5;i++)assert(g.action());
 assert(!g.s.items[Iwood] && g.s.ground.count);collectFixture(g);
 assert(g.tile(0,2,0)==grass&&g.s.items[Iwood]>=1);
 g.s.items[Iwood]=20;assert(g.make(0));assert(g.s.items[Iworkbench]==1);int pick=-1;for(int i=0;i<NR;i++)if(recipes[i].out==Iwoodpickaxe)pick=i;assert(pick>=0&&!g.make(pick));
 g.s.dx=0;g.s.dy=1;assert(g.useItem(Iworkbench));assert(g.station());assert(g.make(pick));assert(g.s.items[Iwoodpickaxe]==1);
 // A real slot matters: do not spend a stack when a tile cannot be changed.
 g.s.items[Iplank]=5;assert(!g.useItem(Iplank));assert(g.s.items[Iplank]==5);
 assert(g.takeStairs(stairsdown,2,0));assert(g.s.depth==1&&g.tile(2,0,1)==stairsup);
 assert(g.takeStairs(stairsup,2,0));assert(g.s.depth==0&&g.tile(2,0,0)==stairsdown);
 for(int x=-67;x<68;x+=7)for(int y=-67;y<68;y+=9){auto a=g.cache.read(256,x,y,0);
   g.cache.read(256,x+16,y+8,0);assert(g.cache.read(256,x,y,0)==a);}
 // Same array index and low tag, distinct page/layer. Include signed wrap.
 int edges[]={-32769,-32768,-2049,-2048,-1,0,2047,2048,32767,32768};
 for(int x:edges)for(int y:edges)for(int d=0;d<=KnightHall;++d){
   assert(g.cache.read(256,x,y,d)==natural(256,x,y,d));
   assert(g.cache.read(256,x+4096,y,d)==natural(256,x+4096,y,d));
   assert(g.cache.read(256,x,y+2048,d)==natural(256,x,y+2048,d));
   assert(g.cache.read(256,x,y,d)==natural(256,x,y,d));
 }
 State full=g.s;for(int i=0;full.count<MAX_EDITS;i++)assert(set(full,100+i,100,0,grass));
 State before=full;assert(!set(full,-100,-100,0,rock));assert(!memcmp(&before,&full,sizeof(full)));
 auto broken=g.s;broken.count=999;assert(!valid(broken));broken=g.s;broken.depth=9;assert(!valid(broken));
 V1State v{};v.version=1;v.seed=978;v.x=42;v.dy=1;v.hp=6;v.items[Iwood]=33;
 v.count=1;v.edits[0]={-65,64,1,dirt};v.mobs[0]={3,-3,1,1,5};State migrated{};
 assert(migrate(v,migrated)&&migrated.x==42&&migrated.items[Iwood]==33&&migrated.seed==978&&migrated.edits[0].x==-65&&migrated.mobs[0].hp==5&&migrated.hunger==10);
 v.count=999;assert(!migrate(v,migrated));V2State old{};old.version=2;old.dx=1;old.hp=7;old.hunger=3;old.stamina=4;old.items[Iwood]=25;assert(migrate(old,migrated)&&migrated.version==3&&migrated.hunger==3&&migrated.items[Iwood]==25&&migrated.wear[Iwoodpickaxe]==0);
 puts("PASS: harvest, workbench gating, placement, paired stairs, cache eviction, bounded edits, corrupt/legacy saves.");
}
