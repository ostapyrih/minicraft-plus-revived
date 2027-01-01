#include "coop/wizard_codec.h"
namespace coop {
void writeWizard(Write &w, const Wizard &b) {
    w.u8(unsigned(b.phase) | (b.beatenBefore ? 128 : 0));
    if (b.phase != WizardPhase::Active)
        return;
    w.u16(b.x);
    w.u16(b.y);
    w.u16(b.hp);
    w.u8(b.delay);
    w.u8(b.burst);
    w.u8(b.tier);
    w.u8(b.hurt);
    w.u8(b.kx);
    w.u8(b.ky);
    unsigned mask = 0;
    for (unsigned i = 0; i < SparkLimit; i++)
        if (b.sparks[i].life)
            mask |= 1u << i;
    w.u8(mask);
    for (const auto &p : b.sparks)
        if (p.life) {
            w.u32(p.x);
            w.u32(p.y);
            w.u8(p.vx);
            w.u8(p.vy);
            w.u16(p.life);
        }
}
bool readWizard(Read &r, Wizard &b) {
    b = {};
    unsigned flags = r.u8();
    b.phase = WizardPhase(flags & 127);
    b.beatenBefore = flags & 128;
    if (b.beatenBefore && b.phase != WizardPhase::Active)
        return false;
    if (b.phase == WizardPhase::Active) {
        b.x = int16_t(r.u16());
        b.y = int16_t(r.u16());
        b.hp = r.u16();
        b.delay = r.u8();
        b.burst = r.u8();
        b.tier = r.u8();
        b.hurt = r.u8();
        b.kx = int8_t(r.u8());
        b.ky = int8_t(r.u8());
        unsigned mask = r.u8();
        if (mask >> SparkLimit)
            return false;
        for (unsigned i = 0; i < SparkLimit; i++)
            if (mask & (1u << i)) {
                auto &p = b.sparks[i];
                p.x = int32_t(r.u32());
                p.y = int32_t(r.u32());
                p.vx = int8_t(r.u8());
                p.vy = int8_t(r.u8());
                p.life = r.u16();
                if (!p.life)
                    return false;
            }
    }
    return r.ok && validWizard(b);
}
} // namespace coop
