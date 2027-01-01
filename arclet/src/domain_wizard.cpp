#include "domain/wizard.h"
#include "domain/game.h"
#include "generated/spark_vectors.h"
namespace play {
namespace {
constexpr int tickScale = 4; // desktop: 60 Hz. The handheld simulation advances on player input.
int sign(int d) {
    return (d > 0) - (d < 0);
}
void emit(State &s, Wizard &w) {
    for (auto &p : w.sparks) {
        if (p.life)
            continue;
        const auto v = sparkVector[w.tier][w.burst];
        p = {w.x * 256 + 128, w.y * 256 + 128, v.x, v.y, uint16_t(360 + random(s, 30))};
        return;
    }
}

} // namespace
bool validWizard(const Wizard &w) {
    if (w.phase != WizardPhase::Unseen && w.phase != WizardPhase::Active && w.phase != WizardPhase::Beaten)
        return false;
    bool active = w.phase == WizardPhase::Active;
    if (active != (w.hp > 0) || w.hp > WizardHealth || w.x < -32000 || w.x > 32000 || w.y < -32000 ||
        w.y > 32000 || w.delay > 120 || w.burst > 120 || w.tier > 2 || w.hurt > 10 || (w.delay && w.burst) ||
        (!active && (w.delay || w.burst || w.hurt)))
        return false;
    for (const auto &p : w.sparks)
        if (p.life && (!active || p.life > 389 || p.vx < -18 || p.vx > 18 || p.vy < -18 || p.vy > 18 ||
                       p.x < -8300000 || p.x > 8300000 || p.y < -8300000 || p.y > 8300000))
            return false;
    return true;
}
void enterSky(Game &g) {
    Wizard &w = g.s.wizard;
    if (g.s.depth != Sky || w.phase != WizardPhase::Unseen)
        return;
    w.phase = WizardPhase::Active;
    w.hp = WizardHealth;
    w.x = g.s.x < 32000 ? g.s.x + 1 : g.s.x - 1;
    w.y = g.s.y;
}
bool wizardAt(const Game &g, int x, int y) {
    const auto &w = g.s.wizard;
    return g.s.depth == Sky && w.phase == WizardPhase::Active && w.x == x && w.y == y;
}
void bossHurt(rules::Combat &actor, int &delay, int burst, int damage, int dx, int dy) {
    rules::doHurt(actor, damage, dx, dy);
    if (!delay && !burst)
        delay = 120;
}
static void applyWizardDamage(Wizard &w, int damage, int dx, int dy) {
    rules::Combat a{w.hp, w.hurt, w.kx, w.ky, w.phase != WizardPhase::Active};
    int delay = w.delay;
    bossHurt(a, delay, w.burst, damage, dx, dy);
    w.delay = delay;
    w.hp = a.hp > 0 ? a.hp : 0;
    w.hurt = a.hurtTime;
    w.kx = a.kx;
    w.ky = a.ky;
}
bool strikeWizard(Game &g) {
    if (!rewardRoom(g.s,1)) return false;
    damageWizard(g, g.meleeDamage(), g.s.dx, g.s.dy);
    g.dirty = true;
    return true;
}
void damageWizard(Game &g, int amount, int dx, int dy) {
    auto &w = g.s.wizard;
    if (w.phase != WizardPhase::Active)
        return;
    if (!rewardRoom(g.s,1)) return;
    applyWizardDamage(w, mobEntityDamage(amount), dx, dy);
    if (!w.hp) {
        w = {};
        w.phase = WizardPhase::Beaten;
        w.beatenBefore = false;
        give(g.s, Icloudore, 5 + random(g.s, 6));
        g.award(Award::airwizard);
        g.notice = Notice::WizardBeaten;
    } else
        g.notice = Notice::WizardHit;
}
void tickWizard(Game &g) {
    auto &s = g.s;
    if (s.depth != Sky)
        return;
    enterSky(g);
    auto &w = s.wizard;
    if (w.phase != WizardPhase::Active)
        return;
    bool wasHit = false;
    for (int i = 0; i < tickScale && s.depth == Sky; i++) {
        if (w.hurt)
            --w.hurt;
        if (w.delay) {
            if (!--w.delay) {
                w.tier = w.hp < WizardHealth / 10 ? 2 : w.hp < WizardHealth / 2 ? 1 : 0;
                w.burst = 120;
            }
        } else if (w.burst) {
            w.burst = (unsigned(w.burst) * 92) / 100;
            emit(s, w);
        } else {
            int dx = s.x - w.x, dy = s.y - w.y;
            int64_t d2 = int64_t(dx) * dx + int64_t(dy) * dy;
            if (i == 0 && (s.turn / 4) % 12 == 0 && d2 < 4) {
                int x = w.x - sign(dx), y = w.y - sign(dy);
                if (x >= -32000 && x <= 32000 && y >= -32000 && y <= 32000 && !g.mob(x, y) &&
                    g.tile(x, y, Sky) == cloud) {
                    w.x = x;
                    w.y = y;
                }
            }
            if (d2 * 256 < 2500 && random(s, 4) == 0)
                w.delay = 120;
        }
        for (auto &p : w.sparks) {
            if (!p.life || !--p.life)
                continue;
            p.x += p.vx;
            p.y += p.vy;
            if (p.x >= s.x * 256 && p.x < (s.x + 1) * 256 && p.y >= s.y * 256 && p.y < (s.y + 1) * 256) {
                p.life = 0;
                if (!wasHit) {
                    protectPlayer(g,1);
                    wasHit = true;
                }
            }
        }
    }
}
} // namespace play
