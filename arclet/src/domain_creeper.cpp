#include "domain/creeper.h"
#include "domain/game.h"
#include "domain/targets.h"
namespace play {
int touchCreeper(uint8_t &clock, bool player, bool creative) {
    if (creative || !player)
        return 0;
    if (!clock)
        clock = 61;
    return 1;
}
FuseResult tickFuse(uint8_t &clock, bool nearby, bool creative) {
    if (creative || !clock)
        return FuseResult::Idle;
    if (clock > 1) {
        --clock;
        return FuseResult::Waiting;
    }
    clock = 0;
    return nearby ? FuseResult::Burst : FuseResult::Defused;
}
unsigned creeperRank(unsigned d) {
    return d == GoldCave ? 2 : d == GemCave ? 3 : 1;
}
int creeperDamage(int rank, int dx, int dy, Difficulty diff) {
    // Integer equivalent of floor(50*rank/(sqrt(distance²)+1) + difficulty).
    // Only called inside a radius of at most three tiles, including coincident cells.
    unsigned n = 50 * rank, sq = (dx * dx + dy * dy) * 256;
    unsigned lo = 0, hi = n;
    while (lo < hi) {
        unsigned mid = (lo + hi + 1) / 2;
        if ((n - mid) * (n - mid) >= mid * mid * sq)
            lo = mid;
        else
            hi = mid - 1;
    }
    return int(lo) + int(diff);
}
unsigned creeperLoot(bool lit, Difficulty diff, RandomDraw draw) {
    return lit ? 0 : 1 + draw.next(draw.ctx, 4 - unsigned(diff));
}
namespace {
int mag(int x) {
    return x < 0 ? -x : x;
}
bool close(int x, int y, int r) {
    return mag(x) <= r && mag(y) <= r;
}
bool occupied(Game &g, const Mob &m, int x, int y) {
    for (auto &o : g.s.mobs)
        if (&o != &m && o.hp && o.depth == m.depth && o.x == x && o.y == y)
            return true;
    return false;
}
bool protectedGround(Game &g, int x, int y, int depth, int cx, int cy, int rank) {
    const auto t = g.tile(x, y, depth);
    // Allow ordinary natural terrain only, never inventory-bearing furniture, planted crops or progression
    // gates.
    switch (t) {
    case grass:
    case dirt:
    case sand:
    case tree:
    case rock:
    case flower:
    case cactus:
    case ironore:
    case goldore:
    case gemore:
    case lapis:
    case asheddirt:
    case lavastone:
    case cloud:
    case cloudcactus:
        break;
    default:
        return true;
    }
    if (depth == Surface && mag(x) + mag(y) <= 1)
        return true; // permanent fallback respawn
    for (int d = 0; d < 4; ++d) {
        int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);
        auto n = g.tile(nx, ny, depth);
        if (n == stairsup || n == stairsdown || n == whitebedtile)
            return true;
    }
    for (unsigned i = 0; i < 4; i++) {
        auto a = g.body(i);
        if (!a.x || *a.depth != depth || !close(*a.x - cx, *a.y - cy, rank))
            continue;
        // The player can always walk off the damaged area: keep one unbroken, passable radial lane.
        if (x == *a.x || y == *a.y)
            if (world::pass(t, false))
                return true;
    }
    return false;
}
void burst(Game &g, Mob &m) {
    int cx = m.x, cy = m.y, d = m.depth, rank = creeperRank(d);
    m.hp = 0; // self-detonation pays no loot to the current input seat.
    for (unsigned i = 0; i < 4; ++i) {
        auto a = g.body(i);
        if (!a.x || *a.depth != d)
            continue;
        int dx = *a.x - cx, dy = *a.y - cy;
        if (close(dx, dy, rank))
            contactDamage(g, i, creeperDamage(rank, dx, dy, Difficulty::Normal));
    }
    // No implicit player killer or inventory credit for environmental creature damage.
    for (auto &o : g.s.mobs) {
        if (!o.hp || o.depth != d || o.hurtTime)
            continue;
        int dx = o.x - cx, dy = o.y - cy;
        if (close(dx, dy, rank)) {
            int n = creeperDamage(rank, dx, dy, Difficulty::Normal);
            o.hp = n < o.hp ? o.hp - n : 0;
            o.hurtTime = 10;
        }
    }
    // Refuse the whole terrain batch if the world cannot retain every change. Paths and inventories stay
    // intact.
    struct Pos {
        int16_t x, y;
    };
    Pos changes[49];
    unsigned count = 0, fresh = 0;
    for (int y = cy - rank; y <= cy + rank; y++)
        for (int x = cx - rank; x <= cx + rank; x++) {
            if (x < -32000 || x > 32000 || y < -32000 || y > 32000 ||
                protectedGround(g, x, y, d, cx, cy, rank))
                continue;
            changes[count++] = {int16_t(x), int16_t(y)};
            if (findEdit(g.s, x, y, d) < 0)
                ++fresh;
        }
    if (fresh + g.s.count > MAX_EDITS)
        return;
    for (unsigned i = 0; i < count; i++)
        set(g.s, changes[i].x, changes[i].y, d, d == Sky ? infinitefall : hole);
}
} // namespace
void tickCreepers(Game &g) {
    for (auto &m : g.s.mobs) {
        if (!m.hp || m.kind != Creeper)
            continue;
        int64_t dist;
        int i = nearestJoined(g, m, dist);
        bool inRange = false;
        for (unsigned j = 0; j < 4; j++) {
            auto a = g.body(j);
            if (a.x && *a.depth == m.depth && close(*a.x - m.x, *a.y - m.y, 3))
                inRange = true;
        }
        if (!m.kindClock && i >= 0 && dist < 50 * 50 && (g.s.turn / 4) % 3 == 0) {
            auto a = g.body(i);
            int dx = *a.x - m.x, dy = *a.y - m.y;
            if (mag(dx) + mag(dy) <= 1) {
                int n = touchCreeper(m.kindClock, true, false);
                contactDamage(g, i, n);
            } else {
                bool xfirst = dx && (!dy || mag(dx) >= mag(dy));
                for (unsigned attempt = 0; attempt < 2; attempt++, xfirst = !xfirst) {
                    int nx = m.x + (xfirst ? ((dx > 0) - (dx < 0)) : 0),
                        ny = m.y + (!xfirst ? ((dy > 0) - (dy < 0)) : 0);
                    if ((nx == m.x && ny == m.y) || !world::pass(g.tile(nx, ny, m.depth), false) ||
                        occupied(g, m, nx, ny))
                        continue;
                    bool onPlayer = false;
                    for (unsigned j = 0; j < 4; j++) {
                        auto o = g.body(j);
                        if (o.x && *o.depth == m.depth && *o.x == nx && *o.y == ny)
                            onPlayer = true;
                    }
                    if (!onPlayer) {
                        m.x = nx;
                        m.y = ny;
                    }
                    break;
                }
            }
        }
        // Litness persists on a vacant floor long enough for a deterministic defuse, never a remote burst.
        for (int frame = 0; frame < 4 && m.kindClock; frame++)
            if (tickFuse(m.kindClock, inRange, false) == FuseResult::Burst)
                burst(g, m);
    }
}
} // namespace play
