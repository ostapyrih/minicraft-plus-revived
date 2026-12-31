#include "collect_fixture.h"
// Play the survival rules on controlled, reachable deposits. This is not a seed-to-finale run.
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace play;
int recipe(Item out){for(int i=0;i<NR;i++)if(recipes[i].out==out)return i;assert(false);return -1;}
int main(){
 Game g;g.start(0x100);for(auto&m:g.s.mobs)m.hp=0;
 // Station interaction and ore below are real. Fixed positions/deposits isolate
 // resource progression from world generation and unrelated hostile spawns.
 auto face=[&](int dx,int dy){g.s.x=g.s.y=0;g.s.dx=dx;g.s.dy=dy;};
 auto harvest=[&](Tile material){face(0,1);set(g.s,0,1,g.s.depth,material);g.s.damage=0;
  for(int n=0;n<150&&g.tile(0,1,g.s.depth)==material;n++){
   if(auto*m=g.mob(0,1))m->hp=0;if(material!=tree && g.best(rules::Pickaxe)==ITEM_COUNT){
      Item pick=g.s.items[Iironpickaxe]?Iironpickaxe:Iwoodpickaxe;
      if(!g.s.items[pick])assert(g.make(recipe(pick)));
      equipFixture(g.s,pick);
   }
   g.action();for(int i=0;i<10;i++)g.tick();face(0,1);
  }if(g.tile(0,1,g.s.depth)==material)fprintf(stderr,"unmined tile=%d depth=%d hp=%d stamina=%d notice=%d woodpick=%d ironpick=%d wood=%d\n",int(material),g.s.depth,g.s.hp,g.s.stamina,int(g.notice),g.s.items[Iwoodpickaxe],g.s.items[Iironpickaxe],g.s.items[Iwood]);assert(g.tile(0,1,g.s.depth)!=material);
  collectFixture(g);assert(stow(g.s));
 };
 int trees=0;while(g.s.items[Iwood]<50&&trees<45){harvest(tree);trees++;}assert(g.s.items[Iwood]>=50);
 assert(!g.make(recipe(Iwoodpickaxe)));assert(g.make(recipe(Iworkbench)));face(-1,0);set(g.s,-1,0,0,grass);assert(g.useItem(Iworkbench));
 assert(g.make(recipe(Iwoodpickaxe)));auto pickCount=g.s.items[Iwoodpickaxe];assert(pickCount==1);
 int rocks=0;while((g.s.items[Istone]<20||g.s.items[Icoal]<10)&&rocks<120){
  if(g.s.items[Iwoodpickaxe]==0){while(g.s.items[Iwood]<10)harvest(tree);assert(g.make(recipe(Iwoodpickaxe)));}
  harvest(rock);rocks++;
 }
 assert(g.s.items[Istone]>=20&&g.s.items[Icoal]>=10);assert(g.make(recipe(Ifurnace)));assert(!g.make(recipe(Iiron)));face(1,0);set(g.s,1,0,0,grass);if(auto*m=g.mob(1,0))m->hp=0;assert(g.useItem(Ifurnace));
 if(!g.s.items[Iwoodpickaxe]){while(g.s.items[Iwood]<10)harvest(tree);assert(g.make(recipe(Iwoodpickaxe)));}
 for(int i=0;i<70&&g.s.items[Iironore]<30;i++){
  if(!g.s.items[Iwoodpickaxe]){while(g.s.items[Iwood]<10)harvest(tree);assert(g.make(recipe(Iwoodpickaxe)));}harvest(ironore);
 }
 assert(g.s.items[Iironore]>=30);unsigned ore=g.s.items[Iironore],coal=g.s.items[Icoal];
 for(int i=0;i<10;i++)assert(g.make(recipe(Iiron)));assert(g.s.items[Iironore]==ore-30&&g.s.items[Icoal]==coal-10);
 assert(g.s.items[Iiron]==10);assert(!g.make(recipe(Iironpickaxe)));assert(g.make(recipe(Ianvil))&&g.s.items[Iiron]==5);
 face(0,-1);set(g.s,0,-1,0,grass);if(auto*m=g.mob(0,-1))m->hp=0;assert(g.useItem(Ianvil));while(g.s.items[Iwood]<5)harvest(tree);
 assert(g.make(recipe(Iironpickaxe))&&g.s.items[Iiron]==0);harvest(goldore);assert(g.s.wear[Iironpickaxe]>0);
 // A worn tool survives a world snapshot; final use consumes just this copy.
 coop::Session room;room.open(g.s.seed);room.g.s=g.s;room.players[0].read(g.s);uint8_t raw[coop::MAX_IMAGE];int n=coop::encode(room,raw,sizeof raw);
 coop::View v;assert(n&&coop::decode(raw,n,v)&&v.players[0].wear[Iironpickaxe]==g.s.wear[Iironpickaxe]);
 g.s.items[Iironpickaxe]=2;g.s.wear[Iironpickaxe]=rules::maxDur(rules::Pickaxe,2)-1;g.s.stamina=10;equipFixture(g.s,Iironpickaxe);face(0,1);set(g.s,0,1,0,ironore);g.action();assert(g.s.items[Iironpickaxe]==1&&g.s.wear[Iironpickaxe]==0);
 printf("PASS: %d trees / %d stone veins, workbench -> wood pick -> furnace -> 10 smelts -> anvil -> iron pick -> gold ore, tool wear/save/depletion.\n",trees,rocks);
}
