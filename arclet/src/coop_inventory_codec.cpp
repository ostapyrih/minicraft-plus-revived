#include "coop/inventory_codec.h"

namespace coop {
namespace {
bool sameStack(Stack a,Stack b) {
    return a.item==b.item && a.qty==b.qty && a.wear==b.wear;
}
bool validStack(Stack v) {
    return v.item<ITEM_COUNT && v.qty && v.qty<=stackLimit(v.item) &&
        (!v.wear || (v.qty==1 && v.wear<wearLimit(v.item)));
}
void putStack(Write &w,Stack v) {
    if (!validStack(v)) { w.ok=false; return; }
    w.u8(v.item);
    w.u8(v.qty|(v.wear?128:0));
    if (v.wear) w.u16(v.wear);
}
bool getStack(Read &r,Stack &v) {
    v.item=Item(r.u8());
    unsigned n=r.u8();
    v.qty=n&127;
    v.wear=n&128?r.u16():0;
    return r.ok && (!(n&128) || v.wear) && validStack(v);
}
}

unsigned inventoryMask(const Session &s) {
    unsigned mask=0;
    for (unsigned i=0;i<4;i++) {
        const auto &p=s.players[i];
        if (!p.pack.count && !p.pack.hand.qty) continue;
        Pack actual=p.pack;
        if (!actual.sync(p.items,p.wear)) continue;
        Pack canonical{};
        canonical.sync(p.items,p.wear);
        if (actual.hand.qty || canonical.count!=actual.count) mask|=1u<<i;
        else for (unsigned j=0;j<canonical.count;j++)
            if (!sameStack(actual.slots[j],canonical.slots[j])) { mask|=1u<<i; break; }
    }
    return mask;
}

void writeInventory(Write &w,const Session &s,unsigned mask) {
    w.u8(mask);
    for (unsigned i=0;i<4;i++) if (mask&(1u<<i)) {
        const auto &p=s.players[i];
        auto pack=p.pack;
        if (pack.count>BagSlots || !pack.sync(p.items,p.wear)) { w.ok=false; return; }
        w.u8(pack.count|(pack.hand.qty?128:0));
        if (pack.hand.qty) putStack(w,pack.hand);
        for (unsigned j=0;j<pack.count;j++) putStack(w,pack.slots[j]);
        if (!w.ok || !pack.matches(p.items,p.wear)) { w.ok=false; return; }
    }
    auto &ground=s.g.s.ground;
    w.u8(ground.count);
    if (ground.count>GroundSlots) { w.ok=false; return; }
    for (unsigned i=0;i<ground.count;i++) {
        auto &d=ground.entries[i];
        putStack(w,d.stack);
        w.u16(d.x); w.u16(d.y); w.u8(d.depth); w.u8(d.offset);
        w.u16(d.seed); w.u16(d.age);
    }
}

bool readInventory(Read &r,State &s,Actor (&actors)[4],bool extended) {
    unsigned mask=extended?r.u8():0;
    if (mask>15) return false;
    for (unsigned i=0;i<4;i++) {
        auto &p=actors[i];
        auto &pack=p.pack;
        pack=Pack{};
        if (!(mask&(1u<<i))) { pack.sync(p.items,p.wear); continue; }
        unsigned flags=r.u8();
        pack.count=flags&127;
        if (pack.count>BagSlots || ((flags&128) && !getStack(r,pack.hand))) return false;
        for (unsigned j=0;j<pack.count;j++) if (!getStack(r,pack.slots[j])) return false;
        if (!pack.matches(p.items,p.wear)) return false;
    }
    s.ground.count=extended?r.u8():0;
    if (s.ground.count>GroundSlots || (extended && !mask && !s.ground.count)) return false;
    for (unsigned i=0;i<s.ground.count;i++) {
        auto &d=s.ground.entries[i];
        if (!getStack(r,d.stack)) return false;
        d.x=int16_t(r.u16()); d.y=int16_t(r.u16());
        d.depth=r.u8(); d.offset=r.u8(); d.seed=r.u16(); d.age=r.u16();
        d.initDuration();
        if (!validLayer(d.depth) || d.age>=d.lifetime() || d.seed>=65520 ||
            d.x < -32000 || d.x>32000 || d.y < -32000 || d.y>32000) return false;
    }
    return r.ok;
}
}
