#include "domain/village_containers.h"

namespace world::village {
bool validLedger(const Plan &p,const VillageLedger &l){
    if(p.nChest>Limit)return false;
    for(unsigned i=0;i<Limit;++i){
        unsigned n=i<p.nChest?p.chests[i].initial.size:0;
        if(n>8||(i<p.nChest&&!n))return false;
        for(unsigned j=0;j<8;++j){
            if(j>=n){if(l.taken[i][j])return false;continue;}
            const auto &s=p.chests[i].initial.slots[j];
            if(!s.count||unsigned(s.item)>=play::ITEM_COUNT||l.taken[i][j]>s.count)return false;
        }
    }
    return true;
}
int firstLive(const Plan &p,const VillageLedger &l,int x,int y){
    if(!validLedger(p,l))return -1;
    for(unsigned i=0;i<p.nChest;++i){const auto &c=p.chests[i];
        if(c.pos.x!=x||c.pos.y!=y)continue;
        for(unsigned j=0;j<c.initial.size;++j)if(l.taken[i][j]<c.initial.slots[j].count)return int(i);
    }
    return -1;
}
unsigned count(const Plan &p,const VillageLedger &l,unsigned i,play::Item item){
    if(!validLedger(p,l)||i>=p.nChest||unsigned(item)>=play::ITEM_COUNT)return 0;
    const auto &bag=p.chests[i].initial;unsigned n=0;
    for(unsigned j=0;j<bag.size;++j)if(bag.slots[j].item==item)n+=bag.slots[j].count-l.taken[i][j];
    return n;
}
bool take(const Plan &p,VillageLedger &l,unsigned i,play::Item item,uint16_t &actorQuantity){
    if(!validLedger(p,l)||i>=p.nChest||unsigned(item)>=play::ITEM_COUNT||actorQuantity==UINT16_MAX)return false;
    const auto &c=p.chests[i];
    // Do not allow direct index access to a second, obscured chest on the same tile.
    if(firstLive(p,l,c.pos.x,c.pos.y)!=int(i))return false;
    for(unsigned j=0;j<c.initial.size;++j){const auto &slot=c.initial.slots[j];
        if(slot.item!=item||l.taken[i][j]>=slot.count)continue;
        ++l.taken[i][j];++actorQuantity;return true;
    }
    return false;
}
} // namespace world::village
