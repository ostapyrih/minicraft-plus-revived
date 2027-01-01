#include "domain/food.h"
#include "domain/husbandry.h"
#include <cstdio>
#include "domain/game.h"
using namespace play;
struct C {int wool,roll,wear,creative;};
int main(){
 int cut,kind;C c;
 while(scanf("%d%d%d%d%d",&cut,&kind,&c.wear,&c.roll,&c.creative)==5){
   if(kind>=3){
     constexpr Item colors[]={Iwhitedye,Iblackdye,Ibluedye,Ibrowndye,Icyandye,Igraydye,Igreendye,Ilightbluedye,
         Ilightgraydye,Ilimedye,Imagentadye,Iorangedye,Ipinkdye,Ipurpledye,Ireddye,Iyellowdye};
     Game g{};g.start(256);
     g.s.pixelY=3; // Sheep.interact is dispatched only after the 12-pixel reach check.
     auto &m=g.s.mobs[0];
     m={0,1,0,uint8_t(cut?ClippedSheep:Sheep),8};
     auto id=colors[kind-3];give(g.s,id,2);equipSlot(g.s,0);
     bool ok=g.useItem(id);
     printf("%d %d %d %d\n",ok,m.kind==ClippedSheep,m.kindClock,g.s.items[id]);
     continue;
   }
   bool clipped=cut;c.wool=0;
   bool out=play::shearWhiteSheep(clipped,kind==2,{&c,[](void*ctx){auto*c=static_cast<C*>(ctx);c->wool+=1+c->roll%3;},[](void*ctx){auto*c=static_cast<C*>(ctx);rules::spend(c->wear,c->creative);}});
   printf("%d %d %d %d\n",out,clipped,c.wool,c.wear);
 }
}
