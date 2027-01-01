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
FarmChange plainFieldTick(int data, bool wet, RandomDraw rng) {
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
FarmChange cropTick(int data, const GrowingConditions &c, RandomDraw rng) {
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
            if (i >= s.count || used[i] || !hasPlot(s.edits[i].tile))
                return false;
            auto t=s.edits[i].tile;
            if (t==tnttile ? p.data>90 : t==blastcentertile ? !p.data || p.data>19 :
                (t==treesapling || t==cactustile) ? p.data > 110 : ((s.edits[i].tile == farmland && p.data > 7) || (p.data & 64)))
                return false;
            used[i] = true;
        }
    for (unsigned i = 0; i < s.count; i++)
        if (hasPlot(s.edits[i].tile) && !used[i])
            return false;
    return true;
}
bool useFarmItem(Game &g, Item item, int x, int y) {
    auto &s = g.s;
    if (!s.items[item] || g.mob(x, y) || wizardAt(g, x, y))
        return false;
    Tile t = g.tile(x, y, s.depth);
    if (item == Iwheatseeds || item == Ipotato) {
        auto *p = findPlot(s, x, y, s.depth);
        if (t != farmland || !p)
            return false;
        s.edits[p->anchor - 1].tile = item == Ipotato ? potatocrop : wheatcrop;
        --s.items[item];
        if (item==Iwheatseeds) g.award(Award::plant_seed);
        g.notice = Notice::Planted;
        g.dirty = true;
        return true;
    }
    if (gear(item).t != rules::Hoe || (t != grass && t != dirt))
        return false;
    if (t==grass && !rewardRoom(s,1)) return false;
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
    int st = s.stamina, dur = rules::maxDur(rules::Hoe, gear(item).level) - s.wear[item];
    if (!rules::payStamina(st, 4, s.effects.ticks[Effects::Energy]) || !rules::spend(dur, false))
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
    g.dirty = true;
    return true;
}
CropYield cropYield(bool seeded, unsigned data, bool player, RandomDraw rng) {
    const bool mature = ((data >> 3) & 7) == 7;
    const unsigned produce = mature ? 2 + rng.next(rng.ctx, 3) : (seeded ? 0u : 1u);
    return {seeded ? 1u : 0u, produce, mature && player ? 1 + rng.next(rng.ctx, 5) : 0u, data & 7u};
}
bool harvestCrop(Game &g, int x, int y) {
    auto &s = g.s;
    auto *p = findPlot(s, x, y, s.depth);
    if (!p)
        return false;
    const auto crop = s.edits[p->anchor - 1].tile;
    if (!isCrop(crop) || !rewardRoom(s,2))
        return false;
    const auto yield = cropYield(crop == wheatcrop, p->data, true, {&s, gameRoll});
    if (yield.seeds)
        give(s, Iwheatseeds, yield.seeds);
    if (yield.produce)
        give(s, crop == wheatcrop ? Iwheat : Ipotato, yield.produce);
    // No score-mode ledger yet; the gameplay RNG still consumes the original award roll.
    s.edits[p->anchor - 1].tile = farmland;
    p->data = yield.soil;
    g.notice = Notice::Harvested;
    g.dirty = true;
    return true;
}
int sampledTile(int playerPixel, unsigned draw) {
    int pixel=playerPixel+int(draw)-ChunkAddress::Side;
    return pixel/16-(pixel%16<0);
}

void tickPlotAt(Game &g, int x, int y, int depth) {
    auto &s=g.s;
    auto *plot=findPlot(s,x,y,depth);
    if (!plot) return;
    auto &p=*plot;
    auto &e = s.edits[p.anchor - 1];
    if(e.tile==tnttile || e.tile==blastcentertile) return;
    if (e.tile == treesapling || e.tile==cactustile) {
        auto z = tickSapling(p.data, p.data == 110 && saplingOccupied(g, e.x, e.y, e.depth));
        if(z.tile==tree) e.tile=e.tile==cactustile?cactus:tree;
        if (e.tile == treesapling || e.tile==cactustile) p.data = z.age;
        else p = {};
        return;
    }
    GrowingConditions c;
    for (int dy = -4; dy <= 4 && !c.wet; dy++)
        for (int dx = -4; dx <= 4; dx++)
            if (g.tile(e.x + dx, e.y + dy, e.depth) == water) {
                c.wet = true;
                break;
            }
    if (isCrop(e.tile)) {
        unsigned b = 0;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                if (!dx && !dy)
                    continue;
                if (auto *n = plotAt(s, e.x + dx, e.y + dy, e.depth)) {
                    auto adjacent=s.edits[n->anchor-1].tile;
                    if(adjacent!=farmland && !isCrop(adjacent)) {++b;continue;}
                    c.fields |= 1u << b;
                    if (n->data & 7)
                        c.moist |= 1u << b;
                    if (s.edits[n->anchor - 1].tile == e.tile)
                        c.sameCrop |= 1u << b;
                }
                ++b;
            }
    }
    RandomDraw rng{&s, gameRoll};
    auto z = isCrop(e.tile) ? cropTick(p.data, c, rng) : plainFieldTick(p.data, c.wet, rng);
    p.data = z.data;
    if (z.dirt) {
        e.tile = dirt;
        p = {};
    }
}

// Level.tick samples offsets in pixels, not in tiles. Derive a separate
// repeatable stream so cache residency cannot perturb combat/drop RNG.
void tickPlots(Game &g) {
    bool any=false;
    for (auto &p:g.s.plots) if (p.anchor) { any=true; break; }
    if (!any) return;
    for (unsigned index=0;index<4;++index) {
        auto body=g.body(index);
        if (!body.x) continue;
        int px=*body.x*16+8+(body.pixelX ? *body.pixelX : 0);
        int py=*body.y*16+8+(body.pixelY ? *body.pixelY : 0);
        uint32_t sample=world::mix(g.s.seed ^ g.s.turn,px,py,index);
        auto draw=[&]() {
            sample=sample*1664525u+1013904223u;
            return sample>>25;
        };
        for (int i=0;i<10;++i) {
            int x=sampledTile(px,draw());
            int y=sampledTile(py,draw());
            tickPlotAt(g,x,y,*body.depth);
        }
    }
}
} // namespace play
