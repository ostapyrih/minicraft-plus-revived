#include "coop/knight_codec.h"
namespace coop {
void writeKnight(Write &w, const Knight &k) {
    // Empty default statue, custom/restored statue, awake, defeated.
    unsigned tag = k.phase == KnightPhase::Active                      ? 2
                   : k.phase == KnightPhase::Beaten                    ? 3
                   : (k.x || k.y || k.touches || k.hp != KnightHealth) ? 1
                                                                       : 0;
    w.u8(tag);
    if (!tag || tag == 3)
        return;
    w.u16(k.hp);
    w.u8(k.x);
    w.u8(k.y);
    if (tag == 1) {
        w.u8(k.touches);
        return;
    }
    w.u8(unsigned(k.stance));
    w.u16(k.change);
    w.u16(k.dashCool);
    w.u8(k.dash);
    w.u8(k.delay);
    w.u8(k.burst);
    w.u8(k.hurt);
    unsigned mask = 0;
    for (unsigned i = 0; i < FlameLimit; i++)
        if (k.fire[i].life)
            mask |= 1u << i;
    w.u8(mask);
    for (const auto &p : k.fire)
        if (p.life) {
            w.u16(p.x);
            w.u16(p.y);
            w.u8(p.vx);
            w.u8(p.vy);
            w.u8(p.life);
        }
}
bool readKnight(Read &r, Knight &k) {
    k = {};
    unsigned tag = r.u8();
    if (tag > 3)
        return false;
    if (tag == 3) {
        k.hp = 0;
        k.phase = KnightPhase::Beaten;
    }
    if (tag == 1 || tag == 2) {
        k.hp = r.u16();
        k.x = int8_t(r.u8());
        k.y = int8_t(r.u8());
        if (tag == 1)
            k.touches = r.u8();
        else {
            k.phase = KnightPhase::Active;
            k.stance = Stance(r.u8());
            k.change = r.u16();
            k.dashCool = r.u16();
            k.dash = r.u8();
            k.delay = r.u8();
            k.burst = r.u8();
            k.hurt = r.u8();
            unsigned mask = r.u8();
            if (mask >> FlameLimit)
                return false;
            for (unsigned i = 0; i < FlameLimit; i++)
                if (mask & (1u << i)) {
                    auto &p = k.fire[i];
                    p.x = int16_t(r.u16());
                    p.y = int16_t(r.u16());
                    p.vx = int8_t(r.u8());
                    p.vy = int8_t(r.u8());
                    p.life = r.u8();
                    if (!p.life)
                        return false;
                }
        }
    }
    return r.ok && validKnight(k);
}
} // namespace coop
