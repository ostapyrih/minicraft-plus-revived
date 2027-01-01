#include "domain/landscape.h"
#include "domain/game.h"
namespace play {
bool flowTick(FluidCross &c, FluidRandom rng) {
    const bool axisX = rng.next(rng.ctx, 2) != 0, positive = rng.next(rng.ctx, 2) != 0;
    if (c.center != water && c.center != lava)
        return false;
    auto &to = axisX ? (positive ? c.east : c.west) : (positive ? c.south : c.north);
    if (to == hole)
        to = c.center;
    if (c.center == water) {
        Tile *sides[] = {&c.west, &c.east, &c.north, &c.south};
        for (auto *v : sides)
            if (*v == lava)
                *v = rawobsidian;
    }
    return false; // Both pinned tick methods return false even when a neighbour changes.
}
Item bucketFor(Tile at) {
    return at == hole ? Iemptybucket : at == water ? Iwaterbucket : at == lava ? Ilavabucket : ITEM_COUNT;
}
BucketChange useBucket(Tile at, Item held) {
    auto filled = bucketFor(at);
    if (filled == ITEM_COUNT)
        return {};
    if (held == Iemptybucket)
        return {true, hole, filled};
    if ((held == Iwaterbucket || held == Ilavabucket) && at == hole)
        return {true, held == Iwaterbucket ? water : lava, Iemptybucket};
    if (held == Iwaterbucket && at == lava)
        return {true, obsidian, Iemptybucket};
    return {};
}
bool isLandscapeItem(Item i) {
    return gear(i).t == rules::Shovel || i == Idirt || i == Isand || i == Igrassseeds || i == Iemptybucket ||
           i == Iwaterbucket || i == Ilavabucket;
}
bool useLandscapeItem(Game &g, Item i) {
    auto &s = g.s;
    if (!s.items[i])
        return false;
    int x = s.targetX(), y = s.targetY();
    auto t = g.tile(x, y, s.depth);
    if (g.mob(x, y) || wizardAt(g, x, y) || knightAt(g, x, y))
        return false;
    auto a = gear(i);
    auto place = [&](Tile out) {
        if (out == t)
            return true;
        if (!set(s, x, y, s.depth, out)) {
            g.notice = Notice::WorldEditLimit;
            return false;
        }
        return true;
    };
    if (a.t == rules::Shovel) {
        if (!rewardRoom(s,1)) return false;
        if (t != grass && t != dirt && t != sand)
            return false;
        if ((t == sand && s.items[Isand] == 65535) || (t == dirt && s.items[Idirt] == 65535))
            return false;
        int stam = s.stamina, dur = rules::maxDur(a.t, a.level) - s.wear[i];
        if (!rules::payStamina(stam, 4 - a.level, s.effects.ticks[Effects::Energy]) || !rules::spend(dur, false))
            return false;
        if (!place(t == grass ? dirt : hole))
            return false;
        s.stamina = stam;
        g.finishWear(i, dur);
        if (t == grass) {
            if (random(s, 5) == 0)
                give(s, Igrassseeds, 1);
        } else
            give(s, t == dirt ? Idirt : Isand, 1);
    } else if (i == Igrassseeds || i == Isand || i == Idirt) {
        bool allowed = i == Igrassseeds ? t == dirt : t == hole || t == water || t == lava;
        if (!allowed || !place(i == Igrassseeds ? grass : i == Idirt ? dirt : sand))
            return false;
        --s.items[i];
    } else {
        auto z = useBucket(t, i);
        if (!z.success)
            return false;
        if (i != z.into && s.items[z.into] == 65535)
            return false;
        Pack next=s.pack;
        if (!next.sync(s.items,s.wear)) return false;
        bool held=next.hand.qty && next.hand.item==i;
        bool spill=false;
        if (held && next.hand.qty==1) next.hand={z.into,1,0};
        else {
            if (next.remove(i,1,held)) return false;
            spill=next.add(z.into,1)!=0;
        }
        if ((spill && s.ground.count==GroundSlots) || !place(z.tile)) return false;
        s.pack=next;
        --s.items[i];
        if (spill) dropAt(s,{z.into,1,0});
        else ++s.items[z.into];
    }
    g.notice = Notice::Used;
    g.dirty = true;
    return true;
}
namespace {
void applyFluid(Game &g, int x, int y, int d) {
    auto tile = [&](int a, int b) { return g.tile(a, b, d); };
    FluidCross before{tile(x, y), tile(x - 1, y), tile(x + 1, y), tile(x, y - 1), tile(x, y + 1)},
        after = before;
    Tile around[] = {before.west, before.east, before.north, before.south};
    bool needed = false;
    for (auto t : around)
        if (t == hole || (before.center == water && t == lava))
            needed = true;
    if (!needed)
        return;
    flowTick(after, {&g.s, [](void *ctx, unsigned n) { return random(*static_cast<State *>(ctx), n); }});
    auto change = [&](Tile a, Tile b, int dx, int dy) {
        if (a != b)
            set(g.s, x + dx, y + dy, d, b);
    };
    change(before.west, after.west, -1, 0);
    change(before.east, after.east, 1, 0);
    change(before.north, after.north, 0, -1);
    change(before.south, after.south, 0, 1);
}
} // namespace
void tickExcavation(Game &g) {
    auto &s = g.s;
    if (!s.count)
        return;
    // Bounded scheduler; only a player-excavated hole or placed fluid wakes the surrounding fluids.
    // A world with no excavation performs no RNG calls and retains its previous simulation.
    const auto e = s.edits[(s.turn / 4) % s.count];
    if (e.tile != hole && e.tile != water && e.tile != lava)
        return;
    if (e.tile == water || e.tile == lava) {
        applyFluid(g, e.x, e.y, e.depth);
        return;
    }
    const int dx[] = {-1, 1, 0, 0}, dy[] = {0, 0, -1, 1};
    // Rotate the first candidate; never privilege water over lava a priori.
    unsigned start = ((s.turn / 4) / s.count) % 4;
    for (unsigned n = 0; n < 4; ++n) {
        int i = (start + n) % 4, x = e.x + dx[i], y = e.y + dy[i];
        auto t = g.tile(x, y, e.depth);
        if (t == water || t == lava) {
            applyFluid(g, x, y, e.depth);
            return;
        }
    }
}
} // namespace play
