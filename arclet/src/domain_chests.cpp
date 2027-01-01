#include "domain/chests.h"
#include "domain/game.h"
namespace play {
bool validChests(const State &s) {
    bool seen[MAX_EDITS]{};
    for (auto &c : s.chests) {
        if (!c.anchor)
            continue;
        unsigned e = c.anchor - 1;
        if (e >= s.count || seen[e] || s.edits[e].tile != chesttile)
            return false;
        seen[e] = true;
        for (auto &stack : c.slots) {
            if (!stack.quantity)
                continue;
            if (unsigned(stack.item) >= ITEM_COUNT)
                return false;

            if (stack.wear && ((stack.quantity != 1) || stack.wear >= wearLimit(stack.item)))
                return false;
        }
    }
    for (int i = 0; i < s.count; i++)
        if (s.edits[i].tile == chesttile && !seen[i])
            return false;
    return true;
}
Chest *facingChest(State &s) {
    int edit = findEdit(s, s.targetX(), s.targetY(), s.depth);
    if (edit < 0 || s.edits[edit].tile != chesttile)
        return nullptr;
    for (auto &c : s.chests)
        if (c.anchor == edit + 1)
            return &c;
    return nullptr;
}
bool placeChest(Game &g, int x, int y) {
    auto &s = g.s;
    Chest *free = nullptr;
    for (auto &c : s.chests)
        if (!c.anchor) {
            free = &c;
            break;
        }
    if (!free)
        return false;
    // The caller already checked terrain, mobs, stock and facing. Reserve the tile before spending the item.
    if (!set(s, x, y, s.depth, chesttile))
        return false;
    *free = {};
    free->anchor = findEdit(s, x, y, s.depth) + 1;
    return true;
}
unsigned countInChest(const Chest &c, Item item) {
    if (unsigned(item) >= ITEM_COUNT)
        return 0;
    unsigned n = 0;
    for (auto &t : c.slots)
        if (t.quantity && t.item == item)
            n += t.quantity;
    return n;
}
bool transferItem(Game &g, Item item, bool withdraw) {
    // Resolve the target in authoritative space, never from a client-provided chunk or chest index.
    auto &s = g.s;
    auto *c = facingChest(s);

    if (unsigned(item) >= ITEM_COUNT)
        return false;
    s.pack.sync(s.items,s.wear);
    if (!c) {
        Pack next=s.pack;
        if (!withdraw || next.add(item,1) || !takeVillage(g,item)) return false;
        s.pack=next;
        return true;
    }
    if (withdraw) {
        if (s.items[item] == UINT16_MAX)
            return false;
        for (auto &t : c->slots)
            if (t.quantity && t.item == item) {
                if (s.pack.add(item,1,t.wear)) return false;
                s.wear[item]=s.pack.wearOf(item);
                ++s.items[item];
                if (!--t.quantity)
                    t = {};
                g.dirty = true;
                return true;
            }
        return false;
    }
    if (!s.items[item])
        return false;
    ChestStack *target = nullptr;
    for (auto &t : c->slots) {
        if (!t.quantity && !target)
            target = &t;
        if (!s.wear[item] && t.quantity && t.item == item && !t.wear && t.quantity < stackLimit(item)) {
            target = &t;
            break;
        }
    }
    if (!target)
        return false;
    if (!target->quantity) {
        target->item = item;
        target->wear = s.wear[item];
    }
    ++target->quantity;
    --s.items[item];
    s.pack.remove(item,1,true);
    s.wear[item]=s.pack.wearOf(item);
    g.dirty = true;
    return true;
}
} // namespace play
