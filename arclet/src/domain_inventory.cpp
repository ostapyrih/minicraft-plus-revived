#include "domain/game.h"
namespace play {
unsigned stackLimit(Item id) {
    if (wearLimit(id)) return 1;
    switch (id) {
    case Idyevat: case Iwateringcan: case Itnt:
    case Iblackbed: case Ibluebed: case Ibrownbed: case Icyanbed: case Igraybed: case Igreenbed: case Ilightbluebed: case Ilightgraybed: case Ilimebed: case Imagentabed: case Iorangebed: case Ipinkbed: case Ipurplebed: case Iredbed: case Iyellowbed:
    case Iworkbench: case Ioven: case Ianvil: case Ifurnace: case Ichest:
    case Iwhitebed: case Iloom: case Ienchanter: case Ilantern: case Iironlantern:
    case Igoldlantern: case Ibook: case Iantidious: return 1;
    default: return StackMax;
    }
}

unsigned Pack::add(Item item,unsigned qty,unsigned wear,bool pickup) {
    const unsigned max=stackLimit(item);
    auto fill=[&](Stack &slot) {
        if (slot.qty && slot.item==item && slot.qty<max) {
            unsigned room=max-slot.qty,n=qty<room?qty:room;
            slot.qty+=n;
            qty-=n;
        }
    };
    if (pickup) fill(hand);
    if (max>1) for (unsigned i=0;i<count && qty;i++) fill(slots[i]);
    while (count<BagSlots && qty) {
        unsigned n=qty<max?qty:max;
        slots[count++]={item,uint8_t(n),uint16_t(wear)};
        qty-=n;
        wear=0;
    }
    return qty;
}

Stack Pack::take(unsigned index,bool one) {
    if (index>=count && index!=BagSlots) return {};
    Stack &slot=index==BagSlots?hand:slots[index];
    Stack result=slot;
    if (one && slot.qty>1) {
        --slot.qty;
        result.qty=1;
    } else if (index==BagSlots) hand={};
    else {
        for (unsigned i=index+1;i<count;i++) slots[i-1]=slots[i];
        slots[--count]={};
    }
    return result;
}

unsigned Pack::remove(Item item,unsigned qty,bool heldFirst) {
    if (heldFirst && hand.qty && hand.item==item) {
        unsigned n=qty<hand.qty?qty:hand.qty;
        qty-=n;
        hand.qty-=n;
        if (!hand.qty) hand={};
    }
    for (unsigned i=0;i<count && qty;) {
        auto &slot=slots[i];
        if (slot.item!=item) { ++i; continue; }
        if (slot.qty>qty) { slot.qty-=qty; return 0; }
        qty-=take(i,false).qty;
    }
    return qty;
}

unsigned Pack::total(Item item) const {
    unsigned n=hand.item==item?hand.qty:0;
    for (unsigned j=0;j<count;j++) if (slots[j].item==item) n+=slots[j].qty;
    return n;
}
unsigned Pack::wearOf(Item item) const {
    if (hand.qty && hand.item==item) return hand.wear;
    for (unsigned j=0;j<count;j++) if (slots[j].item==item) return slots[j].wear;
    return 0;
}
bool Pack::matches(const uint16_t *items,const uint16_t *wear) const {
    for (int i=0;i<ITEM_COUNT;++i)
        if ((items[i] || wear[i]) && (total(Item(i))!=items[i] || wearOf(Item(i))!=wear[i])) return false;
    if (hand.qty && !items[hand.item]) return false;
    for (unsigned j=0;j<count;j++) if (!items[slots[j].item]) return false;
    return true;
}

// Legacy actions still consume totals. Reconcile decreases before increases
// so a transaction that frees a slot can put its output in that slot.
bool Pack::sync(const uint16_t *items,const uint16_t *wear) {
    if (hand.qty && !items[hand.item]) hand={};
    for (unsigned j=count;j>0;j--)
        if (!items[slots[j-1].item]) take(j-1,false);
    for (unsigned i=0;i<ITEM_COUNT;i++) if (items[i]) {
        unsigned have=total(Item(i));
        if (have>items[i]) remove(Item(i),have-items[i],true);
    }
    bool fits=true;
    for (unsigned i=0;i<ITEM_COUNT;i++) if (items[i]) {
        Item id=Item(i);
        unsigned have=total(id);
        if (have<items[i] && add(id,items[i]-have)) fits=false;
        if (hand.qty && hand.item==id) hand.wear=wear[i];
        else for (unsigned j=0;j<count;j++) if (slots[j].item==id) {
            slots[j].wear=wear[i];
            break;
        }
    }
    return fits;
}

bool equipSlot(State &s,unsigned index) {
    auto &bag=s.pack;
    if (!bag.sync(s.items,s.wear) || bag.hand.qty || index>=bag.count) return false;
    bag.hand=bag.take(index,false);
    s.wear[bag.hand.item]=bag.hand.wear;
    return true;
}

bool stow(State &s) {
    auto &bag=s.pack;
    bag.sync(s.items,s.wear);
    Stack held=bag.hand;
    if (!held.qty) return true;
    Pack next=bag;
    next.hand={};
    held.qty=next.add(held.item,held.qty,held.wear);
    if (held.qty && !dropAt(s,held)) return false;
    bag=next;
    s.items[held.item]-=held.qty;
    s.wear[held.item]=bag.wearOf(held.item);
    return true;
}

bool discard(State &s,unsigned index,bool one) {
    auto &bag=s.pack;
    // A pre-slot save can have surplus totals. Let the player drop a visible
    // stack and refill its slot from that surplus without losing the rest.
    bool complete=bag.sync(s.items,s.wear);
    if (s.ground.count>=GroundSlots) return false;
    Stack dropped=bag.take(index,one);
    if (!dropped.qty) return false;
    dropAt(s,dropped);
    if (index==BagSlots && s.fishingLine.active) s.fishingLine={};
    s.items[dropped.item]-=dropped.qty;
    s.wear[dropped.item]=bag.wearOf(dropped.item);
    if (!complete) bag.sync(s.items,s.wear);
    return true;
}
}
