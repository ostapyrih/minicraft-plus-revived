#include "domain/farming.h"

#include "domain/game.h"
namespace play {
namespace {
Plot *findPlot(State &s, int x, int y, int d) {
    for (auto &p : s.plots)
        if (p.anchor) {
            const auto &e = s.edits[p.anchor - 1];
            if (e.x == x && e.y == y && e.depth == d)
                return &p;
        }
    return nullptr;
}
unsigned gameRoll(void *s, unsigned bound) {
    return random(*static_cast<State *>(s), bound);
}
} // namespace
const Plot *plotAt(const State &s, int x, int y, int d) {
    for (const auto &p : s.plots)
        if (p.anchor) {
            const auto &e = s.edits[p.anchor - 1];
            if (e.x == x && e.y == y && e.depth == d)
                return &p;
        }
    return nullptr;
}
int fertilization(int data) {
    return data >> 7;
}
FarmChange plainFieldTick(int data, bool wet, FarmRandom rng) {
    int m = data & 7;
    if (wet) {
        if (m < 7 && rng.next(rng.ctx, 10) == 0)
            return {m + 1, false, true};
    } else if (m > 0 && rng.next(rng.ctx, 10) == 0)
        return {m - 1, false, true};
    else if (m == 0 && rng.next(rng.ctx, 10) == 0)
        return {0, true, true};
    return {data};
}
FarmChange cropTick(int data, const GrowingConditions &c, FarmRandom rng) {
    int m = data & 7;
    bool changed = false;
    // Pinned Java uses post-increment on the right hand side. Keep the unmodified
    // stored low bits here, but use the updated LOCAL moisture for growth points.
    if (c.wet && m < 7 && rng.next(rng.ctx, 10) == 0) {
        ++m;
        changed = true;
    } else if (!c.wet && m > 0 && rng.next(rng.ctx, 10) == 0) {
        --m;
        changed = true;
    }
    int fertilizer = fertilization(data), age = (data >> 3) & 7;
    if (age < 7) {
        double points = m ? 4 : 2;
        for (unsigned bit = 1; bit <= 128; bit <<= 1)
            if (c.fields & bit)
                points += c.moist & bit ? 0.75 : 0.25;
        unsigned sides = 0, corners = 0;
        constexpr unsigned sideBits[] = {2, 8, 16, 64}, cornerBits[] = {1, 4, 32, 128};
        for (auto bit : sideBits)
            sides += !!(c.sameCrop & bit);
        for (auto bit : cornerBits)
            corners += !!(c.sameCrop & bit);
        if (sides == 4 && corners == 4)
            points /= 2;
        else {
            if (sides == 4)
                points *= 0.75;
            if (sides >= 3)
                points *= 0.85;
            if (corners >= 2)
                points *= 0.9;
            while (corners--)
                points *= 0.98125;
        }
        if (rng.next(rng.ctx, unsigned(100 / points) + 1) < unsigned(fertilizer / 30 + 1))
            data = (data & ~(7 << 3)) + ((age + 1) << 3);
        changed = true;
    }
    if (fertilizer > 0) {
        data = (data & 63) + ((fertilizer - 1) << 7);
        changed = true;
    }
    return {data, false, changed};
}
bool validPlots(const State &s) {
    bool used[MAX_EDITS]{};
    for (const auto &p : s.plots)
        if (p.anchor) {
            unsigned i = p.anchor - 1;
            if (i >= s.count || used[i] || (s.edits[i].tile != farmland && s.edits[i].tile != wheatcrop))
                return false;
            if ((s.edits[i].tile == farmland && p.data > 7) || (p.data & 64))
                return false;
            used[i] = true;
        }
    for (unsigned i = 0; i < s.count; i++)
        if ((s.edits[i].tile == farmland || s.edits[i].tile == wheatcrop) && !used[i])
            return false;
    return true;
}
bool useFarmItem(Game &g, Item item, int x, int y) {
    auto &s = g.s;
    if (!s.items[item] || g.mob(x, y) || wizardAt(g, x, y))
        return false;
    Tile t = g.tile(x, y, s.depth);
    if (item == Iwheatseeds) {
        auto *p = findPlot(s, x, y, s.depth);
        if (t != farmland || !p)
            return false;
        s.edits[p->anchor - 1].tile = wheatcrop;
        --s.items[item];
        g.notice = Notice::Planted;
        g.tick();
        return true;
    }
    if (item != Iwoodhoe || (t != grass && t != dirt))
        return false;
    Plot *free = nullptr;
    for (auto &p : s.plots)
        if (!p.anchor) {
            free = &p;
            break;
        }
    if (!free || (s.count >= MAX_EDITS && findEdit(s, x, y, s.depth) < 0)) {
        g.notice = Notice::WorldEditLimit;
        return false;
    }
    int st = s.stamina, dur = rules::maxDur(rules::Hoe, 0) - s.wear[item];
    if (!rules::payStamina(st, 4, false) || !rules::spend(dur, false))
        return false;
    if (!set(s, x, y, s.depth, farmland))
        return false;
    free->anchor = findEdit(s, x, y, s.depth) + 1;
    free->data = 0;
    s.stamina = st;
    g.finishWear(item, dur);
    if (t == grass && random(s, 5) != 0)
        give(s, Iwheatseeds, 1);
    g.notice = Notice::Tilled;
    g.tick();
    return true;
}
bool harvestCrop(Game &g, int x, int y) {
    auto &s = g.s;
    auto *p = findPlot(s, x, y, s.depth);
    if (!p || s.edits[p->anchor - 1].tile != wheatcrop)
        return false;
    int age = (p->data >> 3) & 7;
    give(s, Iwheatseeds, 1);
    if (age == 7)
        give(s, Iwheat, 2 + random(s, 3));
    s.edits[p->anchor - 1].tile = farmland;
    p->data &= 7;
    g.notice = Notice::Harvested;
    g.tick();
    return true;
}
void tickPlots(Game &g) {
    auto &s = g.s;
    unsigned live = 0;
    for (const auto &p : s.plots)
        if (p.anchor)
            ++live;
    if (!live)
        return;
    unsigned pick = s.turn % live;
    for (auto &p : s.plots)
        if (p.anchor && pick-- == 0) {
            auto &e = s.edits[p.anchor - 1];
            GrowingConditions c;
            for (int dy = -4; dy <= 4 && !c.wet; dy++)
                for (int dx = -4; dx <= 4; dx++)
                    if (g.tile(e.x + dx, e.y + dy, e.depth) == water) {
                        c.wet = true;
                        break;
                    }
            if (e.tile == wheatcrop) {
                unsigned b = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        if (!dx && !dy)
                            continue;
                        if (auto *n = plotAt(s, e.x + dx, e.y + dy, e.depth)) {
                            c.fields |= 1u << b;
                            if (n->data & 7)
                                c.moist |= 1u << b;
                            if (s.edits[n->anchor - 1].tile == wheatcrop)
                                c.sameCrop |= 1u << b;
                        }
                        ++b;
                    }
            }
            FarmRandom rng{&s, gameRoll};
            auto z = e.tile == wheatcrop ? cropTick(p.data, c, rng) : plainFieldTick(p.data, c.wet, rng);
            p.data = z.data;
            if (z.dirt) {
                e.tile = dirt;
                p = {};
            }
            return;
        }
}
} // namespace play
