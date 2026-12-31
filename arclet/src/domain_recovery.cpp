#include "domain/recovery.h"
#include "domain/game.h"
#include <limits.h>
namespace play::recovery {
bool same(Position a, Position b) {
    return a.x == b.x && a.y == b.y && a.depth == b.depth;
}
namespace {
bool position(Position p) {
    return p.x >= -32000 && p.x <= 32000 && p.y >= -32000 && p.y <= 32000 && validLayer(p.depth);
}
bool worn(unsigned id, uint16_t w) {
    return !w || (unsigned(wearLimit(Item(id))) > w && wearLimit(Item(id)) > 0);
}
bool bagOK(Bag b) {
    if (!b.items || !b.wear || !b.armor || !validArmor(*b.armor) || (b.held && *b.held > Lamp::Gold))
        return false;
    for (unsigned i = 0; i < ITEM_COUNT; ++i)
        if (b.wear[i] && (!b.items[i] || !worn(i, b.wear[i])))
            return false;
    return true;
}
bool remaining(const Ledger &l, unsigned i) {
    if (l.markers[i].armor.rank || l.markers[i].held != Lamp::None)
        return true;
    for (const auto &e : l.stacks)
        if (e.quantity && e.grave == i)
            return true;
    return false;
}
} // namespace
bool valid(const Ledger &l) {
    for (unsigned i = 0; i < Graves; ++i) {
        auto &m = l.markers[i];
        if (m.held > Lamp::Gold || !validArmor(m.armor) || m.armor.invuln || m.open != remaining(l, i) ||
            (m.open && !position(m.at)))
            return false;
    }
    for (unsigned i = 0; i < Entries; ++i) {
        auto &e = l.stacks[i];
        if (!e.quantity)
            continue;
        if (e.grave >= Graves || !l.markers[e.grave].open || e.item >= ITEM_COUNT || !worn(e.item, e.wear))
            return false;
        for (unsigned j = 0; j < i; ++j)
            if (l.stacks[j].quantity && l.stacks[j].grave == e.grave && l.stacks[j].item == e.item)
                return false;
    }
    return true;
}
Transfer drop(Ledger &l, unsigned actor, Position p, Bag b) {
    if (actor >= Graves || !position(p) || !bagOK(b) || !valid(l))
        return Transfer::Invalid;
    if (l.markers[actor].open)
        return Transfer::Occupied;
    // A legacy grave stores only the first wear per ID. Keep the kit intact
    // when the grave cannot preserve an additional worn copy.
    if (b.pack) {
        b.pack->sync(b.items,b.wear);
        for (unsigned j=0;j<b.pack->count;j++) {
            auto slot=b.pack->slots[j];
            if (!slot.wear) continue;
            if (b.pack->hand.qty && b.pack->hand.item==slot.item) return Transfer::Full;
            for (unsigned k=0;k<j;k++)
                if (b.pack->slots[k].item==slot.item) return Transfer::Full;
        }
    }
    unsigned required = 0, available = 0;
    for (unsigned i = 0; i < ITEM_COUNT; ++i)
        required += bool(b.items[i]);
    if (!required && !b.armor->rank && (!b.held || *b.held == Lamp::None))
        return Transfer::Empty;
    for (auto &e : l.stacks)
        available += !e.quantity;
    if (available < required)
        return Transfer::Full;
    auto &m = l.markers[actor];
    m.at = p;
    m.open = true;
    m.armor = *b.armor;
    m.armor.invuln = 0;
    *b.armor = {};
    if (b.held) {
        m.held = *b.held;
        *b.held = Lamp::None;
    }
    unsigned j = 0;
    for (unsigned i = 0; i < ITEM_COUNT; ++i)
        if (b.items[i]) {
            while (l.stacks[j].quantity)
                ++j;
            l.stacks[j++] = {b.items[i], b.wear[i], uint8_t(i), uint8_t(actor)};
            b.items[i] = b.wear[i] = 0;
        }
    if (b.pack) *b.pack=Pack{};
    return Transfer::Done;
}
Transfer reclaim(Ledger &l, unsigned grave, Position toucher, Bag b) {
    if (grave >= Graves || !bagOK(b) || !valid(l))
        return Transfer::Invalid;
    auto &m = l.markers[grave];
    if (!m.open || !same(m.at, toucher))
        return Transfer::Empty;
    bool changed = false;
    if (b.pack) b.pack->sync(b.items,b.wear);
    for (auto &e : l.stacks)
        if (e.quantity && e.grave == grave) {
            auto i = e.item;
            if (!b.pack && e.wear && b.wear[i])
                continue; // two different worn tools cannot share the active-wear field
            unsigned room = UINT16_MAX - b.items[i];
            if (!room)
                continue;
            unsigned n = room < e.quantity ? room : e.quantity;
            if (b.pack) n-=b.pack->add(Item(i),n,e.wear);
            if (!n) continue;
            b.items[i] += n;
            if (e.wear) {
                b.wear[i] = b.pack?b.pack->wearOf(Item(i)):e.wear;
                e.wear = 0;
            }
            e.quantity -= n;
            if (!e.quantity)
                e = {};
            changed = true;
        }
    if (m.held != Lamp::None) {
        const auto item = lampItem(m.held);
        if (b.items[item] != UINT16_MAX && (!b.pack || !b.pack->add(item,1))) {
            ++b.items[item];
            m.held = Lamp::None;
            changed = true;
        }
        // A separate physical copy in the hand also fits when every bag stack is saturated.
        else if (b.held && *b.held == Lamp::None) {
            *b.held = m.held;
            m.held = Lamp::None;
            changed = true;
        }
    }
    if (m.armor.rank && !b.armor->rank) {
        const auto invuln = b.armor->invuln;
        *b.armor = m.armor;
        b.armor->invuln = invuln;
        m.armor = {};
        changed = true;
    }
    if (!remaining(l, grave)) {
        m = {};
        return Transfer::Done;
    }
    return changed ? Transfer::Partial : Transfer::Full;
}
} // namespace play::recovery

namespace play {
void claimOnDefeat(Game &g, unsigned actor, Armor intact) {
    if (!g.s.recoverOnDeath)
        return;
    auto b = g.body(actor);
    if (!b.x || !b.items || !b.wear)
        return;
    auto res =
        recovery::drop(g.s.graves, actor, {*b.x, *b.y, *b.depth}, {b.items, b.wear, &intact, b.heldLamp, b.pack});
    if (res == recovery::Transfer::Done && b.archery)
        b.archery->equipped = 0;
    // A previous unrecovered grave or a full pool must NEVER silently take the new kit.
    if (intact.rank)
        *b.armor = intact;
}
bool collectFrom(Game &g, int x, int y) {
    auto &s = g.s;
    if (!s.recoverOnDeath || x < s.x - 1 || x > s.x + 1 || y < s.y - 1 || y > s.y + 1 ||
        (x != s.x && y != s.y))
        return false;
    bool changed = false;
    recovery::Position contact{int16_t(x), int16_t(y), s.depth};
    for (unsigned i = 0; i < recovery::Graves; ++i)
        if (s.graves.markers[i].open && recovery::same(s.graves.markers[i].at, contact)) {
            auto result = recovery::reclaim(s.graves, i, contact, {s.items, s.wear, &s.armor, &s.heldLamp, &s.pack});
            changed |= result == recovery::Transfer::Done || result == recovery::Transfer::Partial;
        }
    if (changed) {
        if (s.heldLamp != Lamp::None)
            s.archery.equipped = 0;
        g.dirty = true;
    }
    return changed;
}
void collectAtFeet(Game &g) {
    collectFrom(g, g.s.x, g.s.y);
}
} // namespace play
