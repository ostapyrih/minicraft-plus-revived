#pragma once
#include "coop/wire.h"
#include <cassert>
// Contact fixture for tests with controlled deposits. Advance real item physics,
// then enter each remaining item's hit box from outside. No inventory grants.
inline void collectFixture(play::Game &g) {
    using namespace play;
    auto &s=g.s;
    auto x=s.x,y=s.y;
    auto px=s.pixelX,py=s.pixelY;
    for(int i=0;i<31;i++)tickDrops(g,1u<<s.depth);
    while(s.ground.count){
        unsigned before=s.ground.count;
        auto &d=s.ground.entries[0];
        assert(d.depth==s.depth);
        auto p=dropPose(d);
        s.x=p.x>>4;s.y=p.y>>4;
        s.pixelX=(p.x&15)-8;s.pixelY=(p.y&15)-8;
        touchDrops(g,p.x-7,p.y);
        assert(s.ground.count<before);
    }
    s.x=x;s.y=y;s.pixelX=px;s.pixelY=py;
}
inline void collectFixture(coop::Session &session,unsigned seat) {
    session.bind(seat);
    auto &g=session.g;
    collectFixture(g);
    session.players[session.seatMap[seat]].read(g.s);
    for(auto &peer:g.peers)peer={};
    g.activeActor=0;
}
inline void equipFixture(play::State &s,play::Item id) {
    assert(play::stow(s));
    assert(s.pack.sync(s.items,s.wear));
    for(unsigned i=0;i<s.pack.count;i++) if(s.pack.slots[i].item==id) {
        assert(play::equipSlot(s,i));return;
    }
    assert(false);
}
