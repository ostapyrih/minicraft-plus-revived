#include "domain/husbandry.h"
#include <cstdio>
struct C {int wool,roll,wear,creative;};
int main(){
 int cut,kind;C c;
 while(scanf("%d%d%d%d%d",&cut,&kind,&c.wear,&c.roll,&c.creative)==5){
   bool clipped=cut;c.wool=0;
   bool out=play::shearWhiteSheep(clipped,kind==2,{&c,[](void*ctx){auto*c=static_cast<C*>(ctx);c->wool+=1+c->roll%3;},[](void*ctx){auto*c=static_cast<C*>(ctx);rules::spend(c->wear,c->creative);}});
   printf("%d %d %d %d\n",out,clipped,c.wool,c.wear);
 }
}
