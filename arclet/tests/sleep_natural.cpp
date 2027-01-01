#include "coop/wire.h"
#include "domain/food.h"
#include "domain/daylight.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <queue>
using namespace coop;
namespace {
Session s;
Game &g = s.g;
unsigned calls = 0;
constexpr int dx[] = {-1, 1, 0, 0}, dy[] = {0, 0, -1, 1};
// Match ARC_TICK including region snapshots, even while the previous frame is in flight.
Publisher publisher;
TileWindow regions[4];
FILE *expected;
void advance(int n=1) {
    for(int i=0;i<n;++i) {
        s.advance(6);
        uint8_t bytes[230];
        int size=publisher.nextWorld(s,regions,bytes);
        assert(size>0 && fputc(size,expected)==size);
        assert(fwrite(bytes,1,size,expected)==unsigned(size));
    }
    printf("0 0 0 %d\n",n);
}
void cmd(unsigned seat, Action op, int arg = 0) {
    auto &a = s.players[seat];
    auto seq = a.ack + 1;
    assert(++calls < 13000 && s.cmd(seat, seq, op, arg));
    printf("%u %u %u %d\n", seat, seq, op, arg);
}
void step(int d) {
    if (g.mob(g.s.x + dx[d], g.s.y + dy[d]) && g.s.dx == dx[d] && g.s.dy == dy[d]) {
        cmd(0, Use);
        // Pixel movement and hurt immunity both need real server ticks.
        advance(2);
    } else
        cmd(0, Action(Left + d));
}
// Search only reachable ground through the normal map API. No item, RNG, or position injection.
enum Goal { At, Tree, SheepMob, AnyMob };
int route(Goal goal, int tx = 0, int ty = 0) {
    constexpr int R = 80, W = 2 * R + 1;
    struct N {
        int x, y, d;
    };
    bool seen[W][W]{};
    std::queue<N> q;
    int bx = g.s.x, by = g.s.y;
    q.push({bx, by, -1});
    seen[R][R] = true;
    while (!q.empty()) {
        auto n = q.front();
        q.pop();
        if (goal == At && n.x == tx && n.y == ty)
            return n.d;
        for (int d = 0; d < 4; d++) {
            int x = n.x + dx[d], y = n.y + dy[d], ix = x - bx + R, iy = y - by + R;
            if (ix < 0 || ix >= W || iy < 0 || iy >= W)
                continue;
            auto *m = g.mob(x, y);
            auto t = g.tile(x, y, Surface);
            if ((goal == Tree && t == tree) || (goal == SheepMob && m && m->kind == Sheep) ||
                (goal == AnyMob && m))
                return n.d < 0 ? d + 4 : n.d;
            if (seen[ix][iy] || !world::pass(t, false))
                continue;
            seen[ix][iy] = true;
            q.push({x, y, n.d < 0 ? d : n.d});
        }
    }
    return -1;
}
void harvest(int d) {
    if (d < 4) {
        step(d);
        return;
    }
    d -= 4;
    if (g.s.dx == dx[d] && g.s.dy == dy[d]) {
        unsigned n=g.s.ground.count;
        cmd(0, Use);
        if(g.s.ground.count>n) {advance(6);cmd(0,Action(Left+d));}
    }
    else
        cmd(0, Action(Left + d));
}
void go(int x, int y) {
    for (int k = 0; k < 450 && (g.s.x != x || g.s.y != y); k++) {
        int d = route(At, x, y);
        assert(d >= 0);
        step(d);
    }
    assert(g.s.x == x && g.s.y == y);
}
void face(int x, int y, int d) {
    go(x - dx[d], y - dy[d]);
    go(x, y);
    assert(g.s.dx == dx[d] && g.s.dy == dy[d]);
}
void craft(Item item) {
    for (int i = 0; i < NR; i++)
        if (recipes[i].out == item) {
            cmd(0, Craft, i);
            assert(s.players[0].items[item]);
            return;
        }
    assert(false);
}
bool placeable(int x, int y) {
    auto t = g.tile(x, y, Surface);
    return t == grass || t == dirt || t == sand || t == asheddirt;
}
} // namespace
int main(int argc, char **argv) {
    assert(argc == 2);
    expected=fopen(argv[1],"wb");
    assert(expected);
    s.open(256);
    for (int i = 0; i < 4; i++)
        assert(s.join(i, 100 + i));
    while (g.s.items[Iwood] < 25) {
        int d = route(Tree);
        assert(d >= 0);
        harvest(d);
    }
    while (g.s.items[Iwhitewool] < 8) {
        advance();
        int d = route(SheepMob);
        if (d < 0)
            d = route(AnyMob);
        if (d >= 0)
            harvest(d);
        else {
            int dir = g.s.x > 8 ? 0 : g.s.x < -8 ? 1 : g.s.y > 8 ? 2 : g.s.y < -8 ? 3 : int(g.s.turn / 4 % 4);
            step(dir); advance(5);
        }
    }
    // Place stations away from the party's original adjacent bed tile.
    int px = 0, py = 0;
    bool found = false;
    go(0, 0);
    for (int dist = 3; dist <= 12 && !found; dist++)
        for (int x = -dist; x <= dist && !found; x++)
            for (int y = -dist; y <= dist && !found; y++) {
                if (abs(x) + abs(y) != dist || route(At, x, y) < 0)
                    continue;
                if (!placeable(x, y) || !placeable(x + 1, y) || !placeable(x, y + 1) ||
                    !placeable(x - 1, y) || !placeable(x, y - 1))
                    continue;
                px = x;
                py = y;
                found = true;
            }
    assert(found);
    face(px, py, 1);
    craft(Iworkbench);
    cmd(0, Place, Iworkbench);
    assert(g.station(1));
    craft(Iloom);
    face(px, py, 3);
    cmd(0, Place, Iloom);
    assert(g.station(5));
    craft(Iwhitebed);
    face(0, 0, 3);
    cmd(0, Place, Iwhitebed);
    assert(g.tile(0, 1, Surface) == whitebedtile);
    while (!bedPermission(false, dayAt(g.s.turn).ticks, dayAt(g.s.turn).pastFirst).allowed)
        advance();
    unsigned start = g.s.turn;
    for (unsigned i = 0; i < 4; i++) {
        cmd(i, Use);
        assert(i == 3 ? g.s.turn > start : g.s.turn == start);
    }
    for (auto &a : s.players)
        assert(a.home.set && !a.home.x && !a.home.y);
    assert(g.s.turn % TurnsPerDay == TurnsPerDay / 8 && !g.s.bedVotes);
    unsigned wake=g.s.turn;
    while(publisher.page) advance();
    do advance(); while(publisher.page);
    // Replay the final vote. A second full snapshot must match a host without a retry.
    printf("3 %u %u 0\n",s.players[3].ack,unsigned(Use));
    do advance(); while(publisher.page);
    assert(!fclose(expected));
    fprintf(stderr,
            "%u legal inputs, spawn, gather wood and 8 wild wool, craft/place loom and white bed, unanimous "
            "rest at turn %u -> %u.\n",
            calls, start, wake);
}
