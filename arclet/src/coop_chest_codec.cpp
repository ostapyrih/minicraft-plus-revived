#include "coop/chest_codec.h"
#include "domain/chests.h"
namespace coop {
void writeChests(Write &w, const State &s) {
    unsigned active = 0;
    for (auto &c : s.chests)
        if (c.anchor)
            ++active;
    w.u8(active);
    for (auto &c : s.chests)
        if (c.anchor) {
            w.u8(c.anchor);
            unsigned used = 0;
            for (auto &t : c.slots)
                if (t.quantity)
                    ++used;
            w.u8(used);
            for (auto &t : c.slots)
                if (t.quantity) {
                    w.u8(t.item);
                    w.u16(t.quantity);
                    w.u16(t.wear);
                }
        }
}
bool readChests(Read &r, State &s) {
    unsigned active = r.u8();
    if (active > MAX_CHESTS)
        return false;
    for (unsigned i = 0; i < active; i++) {
        auto &c = s.chests[i];
        c.anchor = r.u8();
        unsigned n = r.u8();
        if (!c.anchor || n > CHEST_SLOTS)
            return false;
        for (unsigned j = 0; j < n; j++) {
            auto &t = c.slots[j];
            t.item = Item(r.u8());
            t.quantity = r.u16();
            t.wear = r.u16();
            if (!t.quantity || unsigned(t.item) >= ITEM_COUNT)
                return false;
        }
    }
    return r.ok && validChests(s);
}
} // namespace coop
