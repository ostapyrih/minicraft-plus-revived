#include "collect_fixture.h"
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s{}; View restored{};
    s.open(256);
    assert(s.join(0,100) && s.join(1,101));
    auto &v=s.g.s;
    give(v,Iironpickaxe,2);
    v.pack.slots[1].wear=7;
    assert(equipSlot(v,1) && v.wear[Iironpickaxe]==7);
    assert(stow(v) && !v.wear[Iironpickaxe] && v.pack.slots[1].wear==7);
    assert(equipSlot(v,1));
    give(v,Iwood,205);
    assert(discard(v,2,true) && v.pack.slots[2].qty==99 && v.items[Iwood]==204);
    s.players[0].read(v);
    uint8_t bytes[MAX_IMAGE];
    int n=encode(s,bytes,sizeof bytes);
    assert(n && !decode(bytes,n-1,restored) && decode(bytes,n,restored));
    auto &p=restored.players[0].pack;
    assert(p.hand.wear==7 && p.count==4 && !p.slots[0].wear &&
           p.slots[1].qty==100 && p.slots[2].qty==99 && p.slots[3].qty==5);
    assert(restored.state.ground.count==1 && restored.state.ground.entries[0].stack.qty==1);
    assert(s.cmd(0,1,DropHeld,Iironpickaxe) && !s.cmd(0,1,DropHeld,Iironpickaxe));
    assert(v.ground.count==2 && v.ground.entries[1].stack.wear==7);
    assert(s.cmd(0,2,DropStack,Iwood) && v.ground.count==2);
    assert(s.cmd(0,3,Action(DropStack+1),Iwood) && v.ground.entries[2].stack.qty==100);
    v.ground.entries[0]=v.ground.entries[2];
    v.ground.count=1;
    auto d=v.ground.entries[0];
    d.age=31;
    auto pos=dropPose(d);
    auto &peer=s.players[1];
    peer.x=(pos.x+1024)/16-64; peer.y=(pos.y+1024)/16-64;
    peer.pixelX=pos.x-16*peer.x-8; peer.pixelY=pos.y-16*peer.y-8;
    s.players[0].x+=20;
    s.advance(30);
    assert(v.ground.count==1 && !peer.items[Iwood]);
    s.advance(1);
    assert(v.ground.count==1 && !peer.items[Iwood]);
    collectFixture(s,1);
    assert(!v.ground.count && peer.items[Iwood]==100 && peer.pack.slots[0].qty==100);
    assert(s.cmd(1,1,DropOne,Iwood) && peer.items[Iwood]==99);
    v.ground.entries[0].age=v.ground.entries[0].lifetime()-1;
    s.advance(1);
    assert(!v.ground.count && peer.items[Iwood]==99);

    State bag{};
    give(bag,Iwood,3);
    give(bag,Iworkbench,26);
    assert(craft(bag,recipes[2]) && bag.ground.count==2 && bag.items[Iwood]==2);
    assert(!bag.items[Iplank] && bag.ground.entries[1].stack.item==Iplank);
    while (bag.ground.count<GroundSlots) assert(dropAt(bag,{Iwood,1,0}));
    assert(!craft(bag,recipes[2]) && !discard(bag,0,true) && bag.items[Iwood]==2);
    Game vat{};
    vat.start(256);
    auto &a=vat.s;
    a.dx=1; a.dy=0;
    assert(set(a,a.x+1,a.y,a.depth,grass));
    give(a,Idyevat,1);
    give(a,Icoal,1);
    unsigned dye=0;
    while (dye<195 && recipes[dye].out!=Iblackdye) ++dye;
    assert(dye<195 && !vat.make(dye));
    assert(vat.useItem(Idyevat) && vat.station(7) && vat.make(dye));
    assert(a.items[Iblackdye]==1 && !a.items[Icoal]);
    while (a.ground.count<GroundSlots) assert(dropAt(a,{Iwood,1,0}));
    assert(a.ground.queue(Iblackdye,76,a.x,a.y,a.depth));
    a.ground.entries[0].age=a.ground.entries[0].lifetime()-1;
    s.g.s=a;
    s.players[0].read(a);
    n=encode(s,bytes,sizeof bytes);
    assert(n && !decode(bytes,n-1,restored) && decode(bytes,n,restored));
    assert(restored.players[0].items[Iblackdye]==1);
    tickDrops(vat,1u<<a.depth);
    assert(a.ground.count==GroundSlots && a.ground.pending[0].amount==75);
    assert(a.ground.entries[GroundSlots-1].stack.item==Iblackdye);
    give(a,Iworkbench,BagSlots-a.pack.count);
    while(a.ground.waiting<PendingSlots)
        assert(a.ground.queue(Iwood,1,a.ground.waiting+1,0,a.depth));
    assert(!rewardRoom(a,1));
    Mob target{};
    target.hp=1;
    vat.damageMob(target,100,1,0);
    assert(target.hp==1 && a.ground.waiting==PendingSlots);
    a.ground.waiting-=4;
    assert(rewardRoom(a,4));
    vat.damageMob(target,100,1,0);
    assert(!target.hp);
    // Settled drops must neither move nor replay their flight after a cold read.
    Session resting{};
    resting.open(256);
    assert(resting.join(0,123));
    for(unsigned i=0;i<GroundSlots;++i)
        assert(spawnDrop(resting.g.s,{Istone,1,0},4,4,Surface));
    for(int i=0;i<180;i++) tickDrops(resting.g,1);
    n=encode(resting,bytes,sizeof bytes);
    assert(n && decode(bytes,n,restored));
    for(unsigned i=0;i<GroundSlots;++i) {
        auto &before=resting.g.s.ground.entries[i];
        auto &after=restored.state.ground.entries[i];
        auto a=dropPose(before),b=dropPose(after);
        assert(before.resting && after.resting && after.age==180);
        assert(a.x==b.x && a.y==b.y && b.z==0);
    }
    printf("PASS independent wear, stacks, save, overflow, replay, peer pickup and expiry. State %zu Session %zu\n",sizeof(State),sizeof(Session));
}
