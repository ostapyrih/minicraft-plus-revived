#include "domain/knight.h"
#include "domain/game.h"
#include "generated/knight_vectors.h"
namespace play {
namespace {
int signK(int n) {
    return (n > 0) - (n < 0);
}
int gateX(uint32_t seed) {
    return (seed & 1 ? -2 : 6) + 6;
}
int gateY(uint32_t seed) {
    return seed & 1 ? -4 : 4;
}
bool insideK(int n) {
    return n >= -3 && n <= 3;
}
void stepKnight(Game &g, int x, int y) {
    if (insideK(x) && insideK(y) && (x != g.s.x || y != g.s.y) && !g.mob(x, y) && g.traversable(x, y)) {
        g.s.knight.x = x;
        g.s.knight.y = y;
    }
}

void fireK(State &s, Knight &k, int phi, int speed) {
    for (auto &p : k.fire)
        if (!p.life) {
            auto v = knightVector[(phi % 360 + 360) % 360];
            p = {k.x * 256 + 128, k.y * 256 + 128, int8_t(v.x * speed / 100), int8_t(v.y * speed / 100),
                 uint16_t(180 + random(s, 30))};
            return;
        }
}
int aimK(int dx, int dy) {
    // Room is seven cells wide; compare the two integer deltas in an octant.
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ay * 1000 <= ax * 414)
        return dx < 0 ? 270 : 0; // original's west sector is 270, not 180
    if (ax * 1000 <= ay * 414)
        return dy < 0 ? -90 : 90;
    return dx < 0 ? (dy < 0 ? -135 : 135) : (dy < 0 ? -45 : 45);
}
} // namespace
bool validKnight(const Knight &k) {
    if (unsigned(k.phase) > 2 || !insideK(k.x) || !insideK(k.y) || k.touches > 2 || k.hp > KnightHealth ||
        (bool(k.hp) != (k.phase != KnightPhase::Beaten)) || unsigned(k.stance) > 2 || k.change > 500 ||
        k.dash > 40 || k.dashCool > 1000 || k.delay > 120 || k.burst > 120 || k.hurt > 10 ||
        (k.burst && k.delay))
        return false;
    for (const auto &p : k.fire)
        if (p.life && (k.phase != KnightPhase::Active || p.life > 209 || p.x < -8192 || p.x > 8192 ||
                       p.y < -8192 || p.y > 8192 || p.vx < -25 || p.vx > 25 || p.vy < -25 || p.vy > 25))
            return false;
    return true;
}
bool knightPassage(Game &g) {
    auto &s = g.s;
    if (s.depth == Dungeon && s.x == gateX(s.seed) && s.y == gateY(s.seed) - 2 && s.dy == -1 &&
        g.tile(s.x, s.y, Dungeon) == openobsidiandoor && s.wizard.defeated()) {
        s.x = 0;
        s.y = 3;
        s.depth = KnightHall;
        g.notice = Notice::KnightHallEntry;
    } else if (s.depth == KnightHall && s.x == 0 && s.y == 3 && s.dy == 1) {
        s.depth = Dungeon;
        s.x = gateX(s.seed);
        s.y = gateY(s.seed) - 2;
        if (!g.otherHallPlayers)
            settleKnight(g);
        g.notice = Notice::EnteredDungeon;
    } else
        return false;
    s.pixelX = s.pixelY = 0;
    s.damage = 0;
    g.dirty = true;
    return true;
}
bool knightAt(const Game &g, int x, int y) {
    const auto &k = g.s.knight;
    return g.s.depth == KnightHall && k.phase != KnightPhase::Beaten && k.x == x && k.y == y;
}
StatueEffect touchStatue(unsigned &touches, bool active, unsigned health) {
    if (active)
        return {false, false, 0, StatueNotice::BossLimit};
    if (touches < 2) {
        ++touches;
        return {true, false, 0, touches == 1 ? StatueNotice::Tapped : StatueNotice::Touched};
    }
    return {true, true, health, StatueNotice::None};
}
// Pinned SummonItem.interactOn: the inner 7×7 tiles of the dungeon boss room.
bool summonKnightStatue(Game &g) {
    auto &s=g.s;
    if(!s.items[Iobsidianpoppet])return false;
    if(s.depth!=KnightHall || !insideK(s.x) || !insideK(s.y)) {
        g.notice=Notice::SummonAtCenter;
        return false;
    }
    if(s.knight.phase!=KnightPhase::Beaten){
        g.notice=Notice::ExistingKnight;
        return false;
    }
    int stamina=s.stamina;
    if(!rules::payStamina(stamina,2,s.effects.ticks[Effects::Energy])){
        g.notice=Notice::RecoveringStamina;
        return false;
    }
    --s.items[Iobsidianpoppet]; s.stamina=stamina;
    s.knight=Knight{}; // shared, at room center, full HP, three fresh statue touches.
    g.notice=Notice::StatueSummoned; g.dirty = true;return true;
}
bool useKnight(Game &g) {
    auto &s = g.s;
    auto &k = s.knight;
    if (k.phase == KnightPhase::Statue) {
        unsigned touches = k.touches;
        const auto effect = touchStatue(touches, false, k.hp);
        k.touches = touches;
        if (effect.remove) {
            k.touches = 0;
            k.phase = KnightPhase::Active;
            k.hp = effect.spawnHealth;
        }
        g.notice = effect.remove                           ? Notice::KnightAwake
                   : effect.notice == StatueNotice::Tapped ? Notice::StatueTapped
                                                           : Notice::StatueTouched;
        g.dirty = true;
        return true;
    }
    if (k.phase != KnightPhase::Active)
        return false;
    if (!rewardRoom(s,2)) return false;
    damageKnight(g, g.meleeDamage(), s.dx, s.dy, false);
    g.dirty = true;
    return true;
}
void damageKnight(Game &g, int amount, int dx, int dy, bool arrow) {
    auto &s = g.s;
    auto &k = s.knight;
    if (k.phase != KnightPhase::Active || !rewardRoom(s,2))
        return;
    bool removed = false;
    amount = knightEntityDamage(arrow, k.hp <= KnightHealth / 2, amount, removed);
    if (removed) {
        g.notice = Notice::BowBlocked;
        return;
    }
    int delay = k.delay;
    rules::Combat a{int(k.hp), k.hurt, 0, 0, false};
    // Both upstream bosses share the same hurt delegation and 120-tick retaliation.
    bossHurt(a, delay, k.burst, amount, dx, dy);
    k.delay = delay;
    k.hurt = a.hurtTime;
    k.hp = a.hp > 0 ? a.hp : 0;
    if (!k.hp) {
        k = {};
        k.phase = KnightPhase::Beaten;
        k.hp = 0;
        give(s, Ishard, 15 + random(s, 11));
        give(s, Iobsidianheart, 1);
        g.award(Award::obsidianknight);
        g.notice = Notice::KnightBeaten;
    } else
        g.notice = Notice::KnightHit;
}
void settleKnight(Game &g) {
    auto &k = g.s.knight;
    if (k.phase != KnightPhase::Active)
        return;
    const auto hp = k.hp;
    const auto x = k.x, y = k.y;
    k = {};
    k.hp = hp;
    k.x = x;
    k.y = y;
}
void tickKnight(Game &g) {
    auto &s = g.s;
    auto &k = s.knight;
    if (s.depth != KnightHall || k.phase != KnightPhase::Active)
        return;
    bool touched = false;
    for (unsigned i = 0; i < 4 && s.depth == KnightHall; i++) {
        if (k.hurt)
            --k.hurt;
        if (!k.change) {
            Stance next;
            do {
                next = Stance(random(s, 3));
            } while (next == k.stance);
            k.stance = next;
            k.change = 500;
        } else
            --k.change;
        int dx = s.x - k.x, dy = s.y - k.y;
        if (k.stance == Stance::Attack) {
            if (k.delay) {
                if (!--k.delay)
                    k.burst = 120;
            } else if (k.burst) {
                --k.burst;
                int lvl = k.hp < 500 ? 2 : k.hp < 2500 ? 1 : 0;
                fireK(s, k, aimK(dx, dy) - 36 + (k.burst % 5) * 18 + int(random(s, 7)) - 3,
                      100 + lvl * 20 + k.burst / 10);
            } else if (dx * dx + dy * dy < 10 && random(s, 4) == 0)
                k.delay = 120;
        } else {
            if (k.stance == Stance::Dash && k.hp <= 2500) {
                if (!k.dashCool) {
                    k.dash = 40;
                    k.dashCool = 250;
                } else
                    --k.dashCool;
                if (!k.dash && k.dashCool)
                    --k.dashCool;
                if (k.dash) {
                    --k.dash;
                    fireK(s, k, 0, 0);
                }
            }
            if (i == 0 && !((s.turn / 4) % (k.dash ? 2 : 6)) && dx * dx + dy * dy > 1) {
                if (dx && (!dy || (s.turn / 4) % 2))
                    stepKnight(g, k.x + signK(dx), k.y);
                else
                    stepKnight(g, k.x, k.y + signK(dy));
            }
            if (i == 0 && !((s.turn / 4) % 13) && dx * dx + dy * dy == 1) {
                protectPlayer(g, 2);
                touched = true;
                if (k.stance == Stance::Dash)
                    k.dash = k.dash > 10 ? k.dash - 10 : 0;
            }
        }
        for (auto &p : k.fire)
            if (p.life && --p.life) {
                p.x += p.vx;
                p.y += p.vy;
                if (p.x >= s.x * 256 && p.x < (s.x + 1) * 256 && p.y >= s.y * 256 && p.y < (s.y + 1) * 256 &&
                    s.depth == KnightHall) {
                    p.life = 0;
                    if (!touched) {
                        protectPlayer(g, 1);
                        touched = true;
                    }
                }
            }
    }
}
} // namespace play
