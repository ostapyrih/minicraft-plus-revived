#include "coop/farm_codec.h"
namespace coop {
void writePlots(Write &w, const State &s) {
    unsigned used = 0;
    for (unsigned i = 0; i < MAX_PLOTS; i++)
        if (s.plots[i].anchor)
            used |= 1u << i;
    w.u32(used);
    for (const auto &p : s.plots)
        if (p.anchor) {
            w.u8(p.anchor);
            w.u16(p.data);
        }
}
bool readPlots(Read &r, State &s) {
    unsigned mask = r.u32();
    for (unsigned i = 0; i < MAX_PLOTS; i++)
        if (mask & (1u << i)) {
            s.plots[i].anchor = r.u8();
            s.plots[i].data = r.u16();
            if (!s.plots[i].anchor)
                return false;
        }
    return r.ok && validPlots(s);
}
} // namespace coop
