#include "domain/villages.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace world::village;
int main(){
    WorldId a{},b{};b.bytes[5]=77;
    Plan p; p.nChest=3;
    p.chests[0].pos={33,54,0};p.chests[1].pos={33,54,1};p.chests[2].pos={88,18,0};
    for(auto &c:p.chests){c.initial.size=1;c.initial.slots[0]={play::Iwood,7};}
    Claims committed(a);uint8_t buf[Claims::Bytes],original[Claims::Bytes];Loot loot{};
    assert(committed.encode(original,sizeof original));
    // Simulated aborted save: prepare a grant & a receipt in a draft. Neither is committed.
    auto draft=committed;
    assert(draft.stage(a,p,p.chests[0].pos,loot)&&loot.slots[0].count==7);
    assert(!draft.stage(a,p,p.chests[0].pos,loot));
    assert(!committed.used(p.chests[0].pos));
    Claims recovered(a);
    assert(recovered.decode(original,sizeof original)&&recovered.stage(a,p,p.chests[0].pos,loot));
    assert(recovered.encode(buf,sizeof buf));
    Claims resumed(a);assert(resumed.decode(buf,sizeof buf));
    loot.size=0;
    assert(!resumed.stage(a,p,p.chests[0].pos,loot)&&loot.size==0);
    assert(!resumed.stage(b,p,p.chests[1].pos,loot)&&loot.size==0);
    assert(!resumed.stage(a,p,{1,2,0},loot));
    assert(resumed.stage(a,p,p.chests[1].pos,loot)); // distinct entity even on same tile
    assert(!Claims(b).decode(buf,sizeof buf));assert(!resumed.decode(buf,sizeof buf-1));
    buf[2]=1;assert(!resumed.decode(buf,sizeof buf)&&resumed.used(p.chests[1].pos));
    buf[2]=0;buf[20]=2;std::memcpy(buf+26,buf+21,5);
    assert(!resumed.decode(buf,sizeof buf)&&resumed.used(p.chests[1].pos));
    assert(sizeof(Plan)<=256);std::printf("PASS: village receipts, retry/restart, wrong worlds, malformed data, duplicate guards; plan %zu B, record %u B.\n",sizeof(Plan),Claims::Bytes);
}
