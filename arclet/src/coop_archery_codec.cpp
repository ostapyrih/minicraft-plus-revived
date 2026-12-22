#include "coop/archery_codec.h"
namespace coop {
void writeArchery(Write &w, const Archery &a) {
    w.u8(a.equipped);
    w.u8(a.shot.life);
    if (!a.shot.life)
        return;
    const auto &p = a.shot;
    w.u32(p.x);
    w.u32(p.y);
    w.u8(p.dx);
    w.u8(p.dy);
    w.u8(p.level);
    w.u8(p.depth);
}
bool readArchery(Read &r, Archery &a) {
    a = {};
    a.equipped = r.u8();
    auto &p = a.shot;
    p.life = r.u8();
    if (p.life) {
        p.x = int32_t(r.u32());
        p.y = int32_t(r.u32());
        p.dx = int8_t(r.u8());
        p.dy = int8_t(r.u8());
        p.level = r.u8();
        p.depth = r.u8();
    }
    return r.ok && validArchery(a);
}
} // namespace coop
