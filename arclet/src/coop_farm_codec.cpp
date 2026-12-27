#include "coop/farm_codec.h"
namespace coop {
// Retain the short mask when possible. A full low mask followed by
// anchor zero (invalid for an occupied plot) introduces the wide mask.
void writePlots(Write &w, const State &s) {
    static_assert(MAX_PLOTS>64 && MAX_PLOTS<=96);
    uint32_t mask[3]{};
    for (unsigned i=0;i<MAX_PLOTS;++i)
        if (s.plots[i].anchor) mask[i/32] |= 1u<<(i%32);
    if (mask[1] || mask[2]) {
        w.u32(UINT32_MAX);
        w.u8(0);
        for (auto part:mask) w.u32(part);
    } else w.u32(mask[0]);
    for (const auto &p : s.plots) if (p.anchor) {
        w.u8(p.anchor);
        w.u16(p.data);
    }
}
bool readPlots(Read &r, State &s) {
    uint32_t mask[3]={r.u32(),0,0};
    if (mask[0]==UINT32_MAX && r.pos<r.n && !r.p[r.pos]) {
        ++r.pos;
        for (auto &part:mask) part=r.u32();
        if ((!mask[1] && !mask[2]) || (mask[2]>>(MAX_PLOTS-64))) return false;
    }
    for (unsigned i=0;i<MAX_PLOTS;++i)
        if (mask[i/32] & (1u<<(i%32))) {
            s.plots[i].anchor=r.u8();
            s.plots[i].data=r.u16();
            if (!s.plots[i].anchor) return false;
        }
    return r.ok && validPlots(s);
}
} // namespace coop
