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
            auto tool = gear(stack.item);
            if (stack.wear && ((stack.quantity != 1) || stack.wear >= rules::maxDur(tool.t, tool.level)))
                return false;
        }
    }
    for (int i = 0; i < s.count; i++)
        if (s.edits[i].tile == chesttile && !seen[i])
            return false;
    return true;
}
Chest *facingChest(State &s) {
    int edit = findEdit(s, s.x + s.dx, s.y + s.dy, s.depth);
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
    if (!c || unsigned(item) >= ITEM_COUNT)
        return false;
    if (withdraw) {
        if (s.items[item] == UINT16_MAX)
            return false;
        for (auto &t : c->slots)
            if (t.quantity && t.item == item && (!s.wear[item] || !t.wear)) {
                if (t.wear)
                    s.wear[item] = t.wear;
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
        if (!s.wear[item] && t.quantity && t.item == item && !t.wear && t.quantity < UINT16_MAX) {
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
    s.wear[item] = 0;
    g.dirty = true;
    return true;
}
} // namespace play
