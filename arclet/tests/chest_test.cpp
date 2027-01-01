#include "domain/chests.h"
#include "domain/food.h"
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace play;
using namespace coop;
int main() {
    Session s;
    s.open(256);
    assert(s.join(0, 100) && s.join(1, 101) && s.join(2, 102));
    auto &g = s.g;
    set(g.s, 1, 0, 0, workbench);
    g.s.items[Iwood] = 20;
    unsigned recipe = 0;
    while (recipe < NR && recipes[recipe].out != Ichest)
        ++recipe;
    assert(g.make(recipe) && !g.s.items[Iwood] && g.useItem(Ichest) && !g.s.items[Ichest]);
    auto *c = facingChest(g.s);
    assert(c);
    // Initial item exists only in actor 0's hand. No shared inventory or test-only authority path.
    s.players[0].read(g.s);
    s.players[0].items[Iironpickaxe] = 1;
    s.players[0].wear[Iironpickaxe] = 9;
    assert(s.cmd(0, 1, Deposit, Iironpickaxe) && countInChest(*c, Iironpickaxe) == 1 &&
           !s.players[0].items[Iironpickaxe]);
    assert(!s.cmd(0, 1, Deposit, Iironpickaxe));
    assert(s.cmd(1, 1, Withdraw, Iironpickaxe));
    assert(s.cmd(2, 1, Withdraw, Iironpickaxe) && !s.players[2].items[Iironpickaxe]);
    assert(s.players[1].items[Iironpickaxe] == 1 && s.players[1].wear[Iironpickaxe] == 9 &&
           countInChest(*c, Iironpickaxe) == 0);
    assert(s.cmd(1, 2, Deposit, Iironpickaxe) && s.cmd(2, 2, Withdraw, Iironpickaxe) &&
           s.players[2].wear[Iironpickaxe] == 9);
    assert(s.cmd(2, 3, Deposit, Iironpickaxe));
    assert(!set(g.s, 0, 1, 0, dirt)); // cannot silently delete loot
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, sizeof bytes);
    View v;
    assert(n && decode(bytes, n, v));
    assert(countInChest(v.state.chests[0], Iironpickaxe) == 1 && v.state.chests[0].slots[0].wear == 9);
    // An inexperienced decoder must not acknowledge partially valid chest data or orphaned anchors.
    assert(!decode(bytes, n - 1, v));
    auto saved = bytes[n - 61];
    bytes[n - 61] = 255;
    assert(!decode(bytes, n, v));
    bytes[n - 61] = saved;
    s.players[0].x = 4;
    s.players[0].items[Iwood] = 5;
    assert(s.cmd(0, 2, Deposit, Iwood) && s.players[0].items[Iwood] == 5);
    // Entire bounded legal state should fit, not just normal sparse fixtures.
    for (unsigned i = 1; i < MAX_CHESTS; i++) {
        int x = 4 + i;
        set(g.s, x, 1, 0, chesttile);
        g.s.chests[i].anchor = findEdit(g.s, x, 1, 0) + 1;
    }
    for (auto &ch : g.s.chests)
        for (auto &slot : ch.slots) {
            slot.item = Iironpickaxe;
            slot.wear = 9;
            slot.quantity = 1;
        }
    for(unsigned i=0;i<MAX_PLOTS;i++){
        assert(set(g.s,-9,int(i),0,wheatcrop));
        g.s.plots[i]={uint8_t(findEdit(g.s,-9,int(i),0)+1),uint16_t(0x7f3f)};
    }
    for (int i = 0; g.s.count < MAX_EDITS; i++)
        assert(set(g.s, 50 + i, 50, 0, rock));
    for (auto &p : s.players)
        for (int i = 0; i < ITEM_COUNT; i++) {
            p.items[i] = 2;
            p.wear[i] = wearLimit(Item(i)) > 1 ? 1 : 0;
        }
    for(auto&a:s.players){a.home={-30000,30000,true};a.fishingLine={1,3,4};a.archery.equipped=5;a.archery.shot={0,0,1,0,Surface,4,ShotLife};}
    for(auto&p:g.s.enemyShots)p={0,0,1,0,Surface,1,ShotLife};
    g.s.wizard.phase=WizardPhase::Active;
    g.s.wizard.hp=WizardHealth;
    for(auto &p:g.s.wizard.sparks) p={12345,-12345,1,-1,180};
    for(unsigned i=0;i<PATCHES;i++)assert(recordHarvestChange(g.s,8*i,96,IronCave,dirt));
    for(auto &m:g.s.mobs){m={0,0,Surface,Slime,2};m.kindClock=9;m.slimeHeading=8;m.slimeWander=60;}
    for(unsigned i=0;i<LampLimit;i++)g.s.lamps.entries[g.s.lamps.count++]={int16_t(i),12,IronCave,Lamp::Gold};
    for(auto &a:s.players)a.heldLamp=Lamp::Gold;
    n = encode(s, bytes, sizeof bytes);
    assert(n && decode(bytes, n, v));
    // A v3 world adds a 4-byte high seed and at most 73 sparse ledger bytes; the physical
    // core must still fit into the network snapshot even with every lamp.
    assert(n+4+73<=MAX_IMAGE);
    // Upper-bound the village sparse ledger separately (some chest seeds have fewer than 8 actual entries).
    // Fill every recoverable stack and all four markers with both armor and an extra carried lamp.
    g.s.recoverOnDeath=true;
    for(unsigned i=0;i<recovery::Graves;i++) {
        auto&m=g.s.graves.markers[i];m.open=true;m.at={int16_t(i),12,IronCave};m.held=Lamp::Iron;m.armor={1,9,0,0};
    }
    for(unsigned i=0;i<recovery::Entries;i++)g.s.graves.stacks[i]={65535,0,uint8_t(i),uint8_t(i%4)};
    int grave=encode(s,bytes,sizeof bytes);
    assert(grave && decode(bytes,grave,v) && grave+4+73<=MAX_IMAGE && MAX_PAGE<64 && sizeof(Subscriber::mask)*8>=MAX_PAGE);
    printf("PASS full recovery ledger: %d bytes; +4 seed and <=73 village ledger = <=%d/%d.\n",grave,grave+77,MAX_IMAGE);

    // Retain every other pool and replace the artificial all-ID totals with
    // four legal bags, each carrying 28 distinct worn tools including the hand.
    for (auto &p:s.players) {
        for (auto &q:p.items) q=0;
        for (auto &q:p.wear) q=0;
        p.pack=Pack{};
        p.effects.shirt=Iblackclothes; for(auto &t:p.effects.ticks)t=1;
        for (int i=ITEM_COUNT-1;i>=0 && p.pack.count<BagSlots;--i) {
            if (wearLimit(Item(i))<2) continue;
            p.items[i]=p.wear[i]=1;
            if (!p.pack.hand.qty) p.pack.hand={Item(i),1,1};
            else assert(!p.pack.add(Item(i),1,1));
        }
        assert(p.pack.count==BagSlots);
    }
    for (unsigned i=0;i<GroundSlots;++i) assert(dropAt(g.s,{Iironpickaxe,1,7}));
    for (unsigned i=0;i<PendingSlots;i++) assert(g.s.ground.queue(Iwood,100,i,1,Surface));
    int packed=encode(s,bytes,sizeof bytes);
    assert(packed && packed+77<=MAX_IMAGE && decode(bytes,packed,v));
    assert(v.players[3].effects.shirt==Iblackclothes && v.players[3].effects.ticks[Effects::Haste]==1);
    assert(v.state.ground.waiting==PendingSlots && v.state.ground.count==GroundSlots && v.players[3].pack.count==BagSlots);
    Publisher pub{};
    Subscriber sub{};
    uint8_t page[230];
    unsigned sent=0;
    do {
        int length=pub.next(s,page);
        assert(length>0);
        ++sent;
        assert(sub.recv(page,length)==(pub.page==0));
        assert(!sub.recv(page,length));
    } while(pub.page);
    assert(sent>32 && sub.view.state.ground.count==GroundSlots);
    assert(sub.view.players[3].effects.shirt==Iblackclothes);
    printf("PASS full worn inventories, floor and recovery ledger %d/%d bytes.\n",packed,MAX_IMAGE);
    printf("PASS: chest conservation, durability, conflict/replay, bounds, invalid records; maximum snapshot "
           "%d/%d bytes.\n",
           n, MAX_IMAGE);
}
