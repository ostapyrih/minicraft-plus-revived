#include "coop/recovery_codec.h"
namespace coop {
void writeRecovery(Write &w, const State &s) {
    w.u8(s.recoverOnDeath ? 1 : 0);
    if (!s.recoverOnDeath)
        return;
    auto &l = s.graves;
    unsigned mask = 0;
    for (unsigned i = 0; i < recovery::Graves; ++i)
        if (l.markers[i].open)
            mask |= 1u << i;
    w.u8(mask);
    for (unsigned i = 0; i < recovery::Graves; ++i)
        if (mask & (1u << i)) {
            auto &m = l.markers[i];
            w.u16(m.at.x);
            w.u16(m.at.y);
            w.u8(m.at.depth);
            w.u8(unsigned(m.held));
            w.u8(m.armor.rank);
            if (m.armor.rank) {
                w.u8(m.armor.points);
                w.u8(m.armor.buffer);
            }
            unsigned count = 0;
            for (auto &e : l.stacks)
                count += e.quantity && e.grave == i;
            w.u8(count);
            for (auto &e : l.stacks)
                if (e.quantity && e.grave == i) {
                    w.u8(e.item);
                    w.u16(e.quantity);
                    w.u16(e.wear);
                }
        }
}
bool readRecovery(Read &r, State &s) {
    auto enabled = r.u8();
    if (enabled > 1)
        return false;
    s.recoverOnDeath = enabled;
    auto &l = s.graves;
    l = recovery::Ledger{};
    if (!enabled)
        return r.ok;
    unsigned mask = r.u8(), n = 0;
    if (mask >= 1u << recovery::Graves)
        return false;
    for (unsigned i = 0; i < recovery::Graves; ++i)
        if (mask & (1u << i)) {
            auto &m = l.markers[i];
            m.open = true;
            m.at = {int16_t(r.u16()), int16_t(r.u16()), uint8_t(r.u8())};
            m.held = Lamp(r.u8());
            m.armor.rank = r.u8();
            if (m.armor.rank) {
                m.armor.points = r.u8();
                m.armor.buffer = r.u8();
            }
            unsigned count = r.u8();
            if (n + count > recovery::Entries)
                return false;
            while (count--) {
                auto &e = l.stacks[n++];
                e.grave = i;
                e.item = r.u8();
                e.quantity = r.u16();
                e.wear = r.u16();
                if (!e.quantity)
                    return false;
            }
        }
    return r.ok && recovery::valid(l);
}
} // namespace coop
