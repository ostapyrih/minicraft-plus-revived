#include <initializer_list>
#include "coop/wire.h"
#include "domain/food.h"
#include "domain/husbandry.h"
#include "domain/construction.h"
#include <cassert>
#include <cstdio>
using namespace coop;

int main(int argc,char **argv) {
    Session s{};
    s.open(256);
    assert(s.join(0,100));
    auto &g=s.g;
    auto &v=g.s;
    for(auto &m:v.mobs) m=Mob{};
    for(int y=-2;y<=2;++y) for(int x=-4;x<=4;++x) assert(set(v,x,y,0,grass));
    auto use=[&](Item i) {
        give(v,i,1);
        assert(g.useItem(i));
        assert(v.pack.sync(v.items,v.wear));
    };
    v.mobs[0]={0,1,0,Sheep,8};
    assert(g.walk(0,1) && g.walk(0,1) && g.walk(0,1));
    use(Ireddye);
    assert(g.walk(0,-1) && g.walk(0,-1) && g.walk(0,-1));
    v.dy=1;
    assert(fleece(v.mobs[0])==Iredwool);
    v.mobs[0].x=-3;
    use(Ipurpleclothes);
    assert(v.effects.shirt==Ipurpleclothes && v.items[Iregclothes]);
    use(Isnakearmor);
    assert(v.armor.rank==2 && v.armor.points==40 && v.stamina==1);
    use(Ienergypotion);
    use(Ispeedpotion);
    use(Ilightpotion);
    use(Iregenpotion);
    assert(v.items[Iglassbottle]==4);
    use(Ibluebed);
    assert(bedTile(g.tile(0,1,0)));
    v.dx=1; v.dy=0;
    assert(set(v,1,0,0,hole));
    use(Istonebrick);
    use(Istonedoor);
    assert(g.action() && g.tile(1,0,0)==openstonegate);
    assert(g.action() && g.tile(1,0,0)==stonedoortile);
    v.dx=-1;
    use(Ipoppy);
    v.dx=0; v.dy=-1;
    use(Itnt);
    assert(g.action());
    assert(set(v,2,1,0,redwooltile));
    assert(set(v,3,1,0,greenwooltile));
    assert(set(v,4,1,0,bluewooltile));
    for(Item id:{Ihealthpotion,Iescapepotion,Iswimpotion,Ilavapotion,Ihastepotion,Iwateringcan}) give(v,id,1);
    if (argc==3) {
        give(v,Iantidious,1);
        assert(equipSlot(v,v.pack.count-1) && v.pack.hand.item==Iantidious);
    }
    s.players[0].read(v);
    uint8_t bytes[MAX_IMAGE];
    int n=encode(s,bytes,sizeof bytes);
    View w{};
    assert(n && decode(bytes,n,w) && w.state.effects.shirt==Ipurpleclothes);
    assert(w.state.effects.ticks[Effects::Speed]==4200 && w.state.effects.ticks[Effects::Energy]==8400);
    assert(w.state.mobs[0].kindClock==14 && w.state.armor.rank==2);
    assert(!decode(bytes,n-1,w));
    if(argc>=2) {
        auto f=fopen(argv[1],"wb");
        assert(f && fwrite(bytes,1,n,f)==unsigned(n) && !fclose(f));
    }
    v.x=5;v.hp=4;v.hunger=0;
    for(int i=0;i<61;++i)g.tick();
    assert(v.hp==5 && v.effects.ticks[Effects::Energy]==8339);
    for(int i=61;i<90;++i)g.tick();
    assert(g.tile(0,-1,0)==blastcentertile);
    s.players[0].read(v);
    n=encode(s,bytes,sizeof bytes);
    assert(n && decode(bytes,n,w));
    for(int i=0;i<19;++i)g.tick();
    assert(g.tile(0,-1,0)==hole);
    v.depth=Sky;
    v.wizard.phase=WizardPhase::Beaten;
    use(Itotemofair);
    assert(v.wizard.phase==WizardPhase::Active && v.wizard.hp==WizardHealth);
    s.players[0].read(v);
    n=encode(s,bytes,sizeof bytes);
    assert(n && decode(bytes,n,w) && w.state.wizard.defeated());
    assert(w.state.wizard.phase==WizardPhase::Active);
    assert(g.useItem(Iescapepotion) && v.depth==Surface);
    puts("PASS catalog actions, cold decode, potion clock, armor, dyed sheep, TNT and summoning");
}
