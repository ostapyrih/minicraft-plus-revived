#include "domain/game.h"
#include "domain/chests.h"
#include "domain/village_world.h"
namespace play {
bool validVillageState(const State &s) {
    // When untouched no generation is needed; no seed can have a negative starting supply.
    for(const auto &row:s.villages.taken)for(auto n:row)if(n) {
        if(!withVillages(s.generator))return false;
        const auto *plan=village::planFor(s.fullSeed(),s.generator);
        return plan && village::validLedger(*plan,s.villages);
    }
    return true;
}
int villageChestAt(const State &s,int x,int y,int d) {
    if(!withVillages(s.generator) || d!=Surface || !village::inReach(x+64,y+64))return -1;
    const auto *p=village::planFor(s.fullSeed(),s.generator);
    if(p)for(unsigned i=0;i<p->nChest;++i) {
        if(p->chests[i].pos.x==x+64 && p->chests[i].pos.y==y+64)
            return village::firstLive(*p,s.villages,x+64,y+64);
    }
    return -1;
}
int facingVillage(Game &g) {
    const auto &s=g.s;
    if(!withVillages(s.generator) || s.depth!=Surface)return -1;
    const int x=s.targetX(),y=s.targetY();
    // Explicit edits (including handmade chests), starter landmarks and stairs outrank this overlay.
    if(findEdit(s,x,y,s.depth)>=0 || g.tile(x,y,s.depth)!=chesttile)return -1;
    return villageChestAt(s,x,y,s.depth);
}
village::Loot villageOffers(const Game &g,unsigned i) {
    village::Loot offers{};
    if(!withVillages(g.s.generator))return offers;
    const auto *p=village::planFor(g.s.fullSeed(),g.s.generator);
    if(!p||i>=p->nChest||!village::validLedger(*p,g.s.villages))return offers;
    const auto &bag=p->chests[i].initial;
    for(unsigned j=0;j<bag.size;j++) {
        const auto &stack=bag.slots[j];
        const uint8_t n=stack.count-g.s.villages.taken[i][j];
        if(n)offers.slots[offers.size++]={stack.item,n};
    }
    return offers;
}
bool takeVillage(Game &g,Item item) {
    if(unsigned(item)>=ITEM_COUNT)return false;
    int i=facingVillage(g);if(i<0)return false;
    const auto *p=village::planFor(g.s.fullSeed(),g.s.generator);
    if(!p||!village::take(*p,g.s.villages,unsigned(i),item,g.s.items[item]))return false;
    g.dirty=true;return true;
}
} // namespace play
