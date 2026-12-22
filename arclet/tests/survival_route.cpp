// Plan a normal survival run from the unmodified first world. Queries may inspect terrain to choose
// a route but never change a tile, item, actor, gear, RNG, tick or save outside public game actions.
#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
using namespace coop;
Game g;
unsigned steps = 0;
bool lampRoute=false;
int phase = 0;
unsigned bridges = 0, lavaCrossings = 0;
bool fillable(Tile t) {
    return t == lava || t == water || t == hole;
}
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
const char *const KEY[] = {"LEFT", "RIGHT", "UP", "DOWN"};
void fail(const char *why) {
    fprintf(stderr,
            "phase %d cmd %u depth %d pos %d,%d hp %u wood %u stone %u coal %u ore %u metal %u pick %u edits "
            "%u: %s\n",
            phase, steps, g.s.depth, g.s.x, g.s.y, g.s.hp, g.s.items[Iwood], g.s.items[Istone],
            g.s.items[Icoal], g.s.items[Iironore], g.s.items[Iiron], g.s.items[Iwoodpickaxe], g.s.count, why);
    exit(3);
}
void press(int d) {
    if (++steps > (phase == 99 ? 160000u : 9000u))
        fail("too many commands");
    if (d == -1) {
        puts("A");
        g.action();
    } else {
        puts(KEY[d]);
        g.move(DX[d], DY[d]);
    }
}
void menu(unsigned n, unsigned size, bool bag) {
    puts("B");
    if (bag)
        puts("RIGHT");
    if (n <= size / 2)
        for (unsigned j = 0; j < n; j++)
            puts("DOWN");
    else
        for (unsigned j = n; j < size; j++)
            puts("UP");
    puts("A");
    puts("B");
    ++steps;
}
void make(Item i) {
    for (unsigned n = 0; n < NR; n++)
        if (recipes[n].out == i) {
            if (!g.make(n))
                fail("cannot craft");
            menu(n, NR, false);
            return;
        }
    fail("no recipe");
}
void place(Item i) {
    if (i == Iworkbench || i == Ifurnace || i == Ianvil) {
        while (g.mob(g.s.x + g.s.dx, g.s.y + g.s.dy))
            press(-1); // clear occupied workstation site through combat
    }
    if (!g.useItem(i)) {
        fprintf(stderr, "Item %u; target tile %d at (%d,%d), stamina %d\n", unsigned(i),
                int(g.tile(g.s.x + g.s.dx, g.s.y + g.s.dy, g.s.depth)), g.s.x + g.s.dx, g.s.y + g.s.dy,
                g.s.stamina);
        fail("cannot place");
    }
    menu(i, ITEM_COUNT, true);
}
struct Node {
    int x, y, first;
};
int route(bool findTile, Tile sought, int tx, int ty) {
    constexpr int R = 45, W = 2 * R + 1;
    bool seen[W][W]{};
    std::queue<Node> q;
    if (abs(g.s.x) > R || abs(g.s.y) > R)
        return -1;
    q.push({g.s.x, g.s.y, -1});
    seen[g.s.x + R][g.s.y + R] = true;
    while (!q.empty()) {
        auto n = q.front();
        q.pop();
        if (!findTile && n.x == tx && n.y == ty)
            return n.first;
        for (int d = 0; d < 4; d++) {
            int x = n.x + DX[d], y = n.y + DY[d];
            if (abs(x) > R || abs(y) > R)
                continue;
            Tile t = g.tile(x, y, g.s.depth);
            if (findTile && t == sought)
                return n.first < 0 ? 4 + d : n.first;
            if (seen[x + R][y + R] || (!world::pass(t, lampRoute&&g.s.items[Iboat]) && !(lampRoute&&t==hole)))
                continue;
            seen[x + R][y + R] = true;
            q.push({x, y, n.first < 0 ? d : n.first});
        }
    }
    return -1;
}
// If every exposed ore face has been exhausted, pathfind *through* mineable stone;
// clear each obstruction with ordinary pickaxe actions and durability costs.
int tunnel(Tile desired) {
    constexpr int R = 45, W = 2 * R + 1;
    struct Q {
        int c, x, y, first;
        bool operator<(const Q &o) const {
            return c > o.c;
        }
    };
    int dist[W][W];
    for (auto &row : dist)
        for (int &i : row)
            i = 100000;
    std::priority_queue<Q> q;
    q.push({0, g.s.x, g.s.y, -1});
    dist[g.s.x + R][g.s.y + R] = 0;
    while (!q.empty()) {
        auto n = q.top();
        q.pop();
        if (n.c != dist[n.x + R][n.y + R])
            continue;
        for (int d = 0; d < 4; d++) {
            int x = n.x + DX[d], y = n.y + DY[d];
            if (abs(x) > R || abs(y) > R)
                continue;
            auto t = g.tile(x, y, g.s.depth);
            if (t == desired)
                return n.first < 0 ? d : n.first;
            const bool bridge = g.s.generator == 2 && fillable(t) && (g.s.items[Idirt] || g.s.items[Isand]);
            int cost = pass(t, false)                ? 1
                       : bridge                      ? 10
                       : t == rock || t == lavastone ? 14
                       : t == lapis                  ? 18
                                                     : 100000;
            if (n.c + cost < dist[x + R][y + R]) {
                dist[x + R][y + R] = n.c + cost;
                q.push({n.c + cost, x, y, n.first < 0 ? d : n.first});
            }
        }
    }
    return -1;
}
// A sand tile is walkable. Merely pressing toward it changes the player's position;
// search (position, facing), not just an adjacent square, so shovel A targets it.
int sandApproach() {
    struct Step{int x,y,f,d;}; constexpr int R=45,W=2*R+1;
    bool seen[W][W][4]{};std::queue<Step>q;
    int face=g.s.dx<0?0:g.s.dx>0?1:g.s.dy<0?2:3;
    q.push({g.s.x,g.s.y,face,-1});seen[g.s.x+R][g.s.y+R][face]=true;
    while(!q.empty()){auto z=q.front();q.pop();
        if(g.tile(z.x+DX[z.f],z.y+DY[z.f],Surface)==sand)return z.d<0?4+z.f:z.d;
        for(int d=0;d<4;d++){int x=z.x+DX[d],y=z.y+DY[d];if(abs(x)>R||abs(y)>R)continue;
            auto t=g.tile(x,y,Surface); if(!world::pass(t,g.s.items[Iboat])&&t!=hole){x=z.x;y=z.y;}
            if(!seen[x+R][y+R][d]){seen[x+R][y+R][d]=true;q.push({x,y,d,z.d<0?d:z.d});}}
    }return -1;
}
void moveOrStrike(int d) {
    auto *m = g.mob(g.s.x + DX[d], g.s.y + DY[d]);
    if (m && g.s.dx == DX[d] && g.s.dy == DY[d])
        press(-1);
    else
        press(d);
}
void go(int x, int y) {
    for (int i = 0; i < 350 && (g.s.x != x || g.s.y != y); i++) {
        auto d = route(false, dirt, x, y);
        if (d < 0)
            fail("no walkable route to target");
        moveOrStrike(d);
    }
    if (g.s.x != x || g.s.y != y)
        fail("target blocked");
}
void aligned(int x, int y, int facing) {
    if (g.s.x == x && g.s.y == y && g.s.dx == DX[facing] && g.s.dy == DY[facing])
        return;
    go(x - DX[facing], y - DY[facing]);
    go(x, y);
    if (g.s.dx != DX[facing] || g.s.dy != DY[facing])
        fail("alignment");
}
// Work a quarry outside the fixed stair/workstation area. A shovel is crafted at the bench;
// every stroke, turn and movement below is an ordinary menu/controller action.
void quarry(unsigned quantity) {
    constexpr int R = 34, W = 2 * R + 1;
    auto stock = []() -> unsigned { return g.s.items[Idirt] + g.s.items[Isand]; };
    while (stock() < quantity) {
        if (!g.s.items[Iwoodshovel])
            fail("quarry shovel worn out");
        if (g.s.depth != Surface || abs(g.s.x) > R || abs(g.s.y) > R)
            fail("quarry outside search area");
        bool seen[W][W]{};
        std::queue<Node> q;
        q.push({g.s.x, g.s.y, -1});
        seen[g.s.x + R][g.s.y + R] = true;
        bool found = false;
        int sx = 0, sy = 0, dir = 0;
        while (!q.empty() && !found) {
            auto n = q.front();
            q.pop();
            for (int d = 0; d < 4; d++) {
                int x = n.x + DX[d], y = n.y + DY[d], bx = n.x - DX[d], by = n.y - DY[d];
                if (abs(x) > R || abs(y) > R)
                    continue;
                auto t = g.tile(x, y, Surface);
                if ((abs(x) > 5 || abs(y) > 7) && (t == dirt || t == grass || t == sand) &&
                    pass(g.tile(bx, by, Surface), false) && !g.mob(x, y)) {
                    sx = n.x;
                    sy = n.y;
                    dir = d;
                    found = true;
                    break;
                }
                if (!seen[x + R][y + R] && pass(t, false)) {
                    seen[x + R][y + R] = true;
                    q.push({x, y, 0});
                }
            }
        }
        if (!found)
            fail("no reachable quarry");
        aligned(sx, sy, dir);
        while (g.mob(sx + DX[dir], sy + DY[dir]))
            press(-1);
        // Turning back into the stance advances ordinary ticks while waiting for stamina.
        if (!g.s.stamina) {
            moveOrStrike(dir ^ 1);
            moveOrStrike(dir);
            continue;
        }
        if (g.useItem(Iwoodshovel))
            menu(Iwoodshovel, ITEM_COUNT, true);
        else
            fail("cannot excavate quarry");
    }
}
// These are the authored progression corridors. Odd seeds mirror both directions;
// the Dungeon lock itself is always east of its Gem Cave arrival.
int corridorDirection() {
    return (g.s.seed & 1) ? -1 : 1;
}
int goldArrivalX() {
    return 2 + 4 * corridorDirection();
}
int gemArrivalY() {
    return 4 * corridorDirection();
}
void descent(unsigned target) {
    if (g.s.depth == Surface && target >= IronCave) {
        aligned(2, 1, 2);
        for (unsigned tries = 0; tries < 45 && g.s.depth == Surface; ++tries)
            press(-1);
        if (g.s.depth != IronCave)
            fail("return to iron");
    }
    if (g.s.depth == IronCave && target >= GoldCave) {
        aligned(goldArrivalX() - corridorDirection(), 0, corridorDirection() > 0 ? 1 : 0);
        for (unsigned tries = 0; tries < 45 && g.s.depth == IronCave; ++tries)
            press(-1);
        if (g.s.depth != GoldCave)
            fail("return to gold");
    }
    if (g.s.depth == GoldCave && target >= GemCave) {
        aligned(goldArrivalX(), gemArrivalY() - corridorDirection(), corridorDirection() > 0 ? 3 : 2);
        for(unsigned tries=0; tries<45 && g.s.depth==GoldCave;++tries)press(-1);
        if (g.s.depth != GemCave)
            fail("return to gems");
    }
}
void gather(Item item, unsigned quantity, Tile t) {
    unsigned z = g.s.depth;
    while (g.s.items[item] < quantity) {
        if (z != g.s.depth) {
            if (g.s.depth == Surface && z <= GemCave)
                descent(z);
            if (z != g.s.depth)
                fail("respawn while mining");
        }
        int d = route(true, t, 0, 0);
        if (d < 0) {
            d = tunnel(t);
            if (d < 0)
                fail("no mineable route to ore");
            if (pass(g.tile(g.s.x + DX[d], g.s.y + DY[d], z), false))
                moveOrStrike(d);
            else if (g.s.dx != DX[d] || g.s.dy != DY[d])
                press(d);
            else {
                auto ahead = g.tile(g.s.x + DX[d], g.s.y + DY[d], z);
                if (fillable(ahead) && !g.mob(g.s.x + DX[d], g.s.y + DY[d])) {
                    auto material = g.s.items[Idirt] ? Idirt : Isand;
                    const unsigned before = g.s.items[material];
                    place(material);
                    assert(g.s.items[material] + 1u == before);
                    ++bridges;
                    if (ahead == lava && z == GemCave)
                        ++lavaCrossings;
                } else
                    press(-1);
            }
            continue;
        }
        if (d < 4) {
            moveOrStrike(d);
            continue;
        }
        d -= 4;
        if (g.s.dx != DX[d] || g.s.dy != DY[d])
            press(d);
        else
            press(-1);
    }
}
void sky() {
    aligned(0, -4, 2);
    while (g.tile(0, -5, Surface) == hardrock) {
        if (!g.s.items[Igempickaxe])
            fail("lost gem pick");
        press(-1);
    }
    go(0, -5);
    press(-1);
    if (g.s.depth != Sky)
        fail("sky entrance");
}
// A creature standing on the gate intercepts Use before stairs. Keep the same stance
// and use real combat inputs until the route opens, or report the actual obstacle.
void enterGate(Layer from, Layer to) {
    for (unsigned hits = 0; hits < 60 && g.s.depth == from; ++hits)
        press(-1);
    if (g.s.depth != to) {
        fprintf(stderr, "Gate from %d at (%d,%d) facing (%d,%d), ahead tile %d\n", from, g.s.x, g.s.y, g.s.dx,
                g.s.dy, int(g.tile(g.s.x + g.s.dx, g.s.y + g.s.dy, g.s.depth)));
        fail("could not enter gate");
    }
}
void dungeon() {
    descent(GemCave);
    const int gateX = goldArrivalX() + 6, gateY = gemArrivalY();
    aligned(gateX - 3, gateY, 1);
    while (g.tile(gateX - 2, gateY, GemCave) == obsidianwall)
        press(-1);
    aligned(gateX - 1, gateY, 1);
    enterGate(GemCave, Dungeon);
    aligned(gateX, gateY - 1, 2);
    if (g.tile(gateX, gateY - 2, Dungeon) == obsidiandoor)
        press(-1);
    go(gateX, gateY - 2);
    enterGate(Dungeon, KnightHall);
}
void fight(int x, int y, int hurt) {
    int dx = x - g.s.x, dy = y - g.s.y;
    if (abs(dx) + abs(dy) == 1) {
        int d = dx ? (dx > 0 ? 1 : 0) : (dy > 0 ? 3 : 2);
        if (hurt || g.s.dx != dx || g.s.dy != dy)
            press(d);
        else
            press(-1);
    } else if (dx)
        moveOrStrike(dx > 0 ? 1 : 0);
    else if (dy)
        moveOrStrike(dy > 0 ? 3 : 2);
    else
        press(3);
}
void finale() {
    phase = 8;
    gather(Iwood, 60, tree);
    gather(Istone, 30, rock);
    go(0, 0);
    for (int i = 0; i < 3; i++)
        make(Irocksword);
    for (int i = 0; i < 3; i++)
        make(Irockpickaxe);
    if (g.s.generator == 2) {
        for (int i = 0; i < 2; ++i)
            make(Iwoodshovel);
        quarry(24);
        fprintf(stderr, "Legit quarry: %d blocks after %u actions.\n", g.s.items[Idirt] + g.s.items[Isand],
                steps);
    }
    phase = 9;
    descent(GemCave);
    gather(Igem, 165, gemore);
    fprintf(stderr, "gem tier: %u actions, %u edits, %u gems\n", steps, g.s.count, g.s.items[Igem]);
    if (g.s.generator == 2) {
        fprintf(stderr, "Bridges: %u, including %u over Gem Cave lava; unused blocks %d.\n", bridges,
                lavaCrossings, g.s.items[Idirt] + g.s.items[Isand]);
        if (g.s.fullSeed() == 256)
            assert(lavaCrossings > 0);
    }
    phase = 10;
    aligned(goldArrivalX() + 1, gemArrivalY(), 0);
    press(-1);
    if (g.s.depth != GoldCave)
        fail("return gold");
    aligned(goldArrivalX(), corridorDirection(), corridorDirection() > 0 ? 2 : 3);
    press(-1);
    if (g.s.depth != IronCave)
        fail("return iron");
    aligned(2 + corridorDirection(), 0, corridorDirection() > 0 ? 0 : 1);
    press(-1);
    if (g.s.depth != Surface)
        fail("return surface");
    go(0, 1);
    make(Igempickaxe);
    make(Igemsword);
    make(Igemarmor);
    place(Igemarmor);
    assert(g.s.armor.rank == 5);
    bool wizMark = false, knightMark = false;
    phase = 11;
    while (g.s.wizard.phase != WizardPhase::Beaten) {
        if (g.s.depth == Surface)
            sky();
        if (!wizMark && g.s.wizard.phase == WizardPhase::Active && g.s.wizard.hp < 1500) {
            puts("#wizard");
            wizMark = true;
        }
        if (g.s.depth != Sky)
            fail("unexpected Wizard layer");
        fight(g.s.wizard.x, g.s.wizard.y, g.s.wizard.hurt);
    }
    fprintf(stderr, "Wizard defeated legitimately after %u actions, %u ores, %u edits\n", steps,
            g.s.items[Icloudore], g.s.count);
    phase = 12;
    go(1, -6);
    go(0, -6);
    press(-1);
    if (g.s.depth != Surface)
        fail("return from sky");
    phase = 13;
    dungeon();
    int returns = 0;
    while (g.s.knight.phase != KnightPhase::Beaten) {
        if (g.s.depth == Surface) {
            ++returns;
            dungeon();
        }
        if (!knightMark && g.s.knight.phase == KnightPhase::Active && g.s.knight.hp < 2500) {
            puts("#knight");
            knightMark = true;
        }
        if (g.s.depth != KnightHall)
            fail("unexpected Knight layer");
        fight(g.s.knight.x, g.s.knight.y, g.s.knight.hurt);
    }
    assert(wizMark && knightMark && g.s.items[Iobsidianheart] == 1 && g.s.items[Ishard] >= 15 &&
           g.s.items[Ishard] <= 25);
    fprintf(stderr,
            "Both bosses beaten after %u ordinary actions and %d returns during Knight; %u player edits, %u "
            "shards and one heart.\n",
            steps, returns, g.s.count, g.s.items[Ishard]);
    place(Iobsidianheart);
    assert(g.s.hearts == 1 && !g.s.items[Iobsidianheart]);
}
void writeExpected(const char *path) {
    Session reference;
    reference.open(g.s.seed);
    reference.g.s = g.s;
    reference.players[0].read(g.s);
    uint8_t bytes[2 + KEEP_IMAGE]{};
    int n = encode(reference, bytes + 2, KEEP_IMAGE);
    assert(n);
    bytes[0] = n & 255;
    bytes[1] = n >> 8;
    auto *f = fopen(path, "wb");
    assert(f && fwrite(bytes, sizeof bytes, 1, f));
    fclose(f);
}
// Mine naturally occurring cave walls with bare hands. Do not fast-forward or
// edit the state: respawns have to find and descend the stairs again.
void fillCapacity(unsigned seed, const char *path) {
    g.start(seed);
    phase = 99;
    bool marker = false;
    for (;;) {
        if (g.s.depth == Surface) {
            aligned(2, 1, 2);
            press(-1); // An enemy on the stairs gets hit first. Walk/try again if needed.
            continue;
        }
        if (!marker && g.s.count + patchCells(g.s.patches) >= 260) {
            puts("#partial");
            marker = true;
        }
        int d = route(true, rock, 0, 0);
        if (d < 0)
            fail("no naturally exposed stone");
        if (d < 4) {
            moveOrStrike(d);
            continue;
        }
        d -= 4;
        if (g.s.dx != DX[d] || g.s.dy != DY[d]) {
            press(d);
            continue;
        }
        if (!canHarvestChange(g.s, g.s.x + DX[d], g.s.y + DY[d], g.s.depth, dirt) &&
            !g.mob(g.s.x + DX[d], g.s.y + DY[d])) {
            assert(findEdit(g.s, g.s.x + DX[d], g.s.y + DY[d], g.s.depth) < 0);
            auto count = g.s.items[Istone];
            auto turn = g.s.turn;
            puts("#before-refusal");
            press(-1);
            assert(g.notice == Notice::WorldEditLimit && count == g.s.items[Istone] && turn == g.s.turn);
            break;
        }
        press(-1);
    }
    assert(marker && g.s.count == MAX_EDITS && g.s.patches.count == PATCHES &&
           g.s.items[Istone] == g.s.count + patchCells(g.s.patches));
    writeExpected(path);
    fprintf(
        stderr,
        "seed %u: %u natural excavations, %u presses, %u stone; next block refused without loot or tick.\n",
        seed, g.s.count + patchCells(g.s.patches), steps, g.s.items[Istone]);
}
int main(int argc, char **argv) {
    if(argc==2 && !strcmp(argv[1],"counts")){printf("%u %u\n",unsigned(NR),unsigned(ITEM_COUNT));return 0;}
    if (argc == 4 && !strcmp(argv[1], "growOld")) {
        uint8_t bytes[2 + KEEP_IMAGE]{};
        auto *f = fopen(argv[2], "rb");
        assert(f);
        const auto n = fread(bytes, 1, sizeof bytes, f);
        fclose(f);
        View v{};
        assert(n == 2302 && bytes[2] == 11 && decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
        g.start(v.state.seed);
        g.s = v.state;
        v.players[0].apply(g.s);
        assert(g.s.count == 192 && g.s.items[Istone] == 192 && !g.s.patches.count);
        gather(Istone, 193, rock);
        assert(g.s.count == 192 && patchCells(g.s.patches) == 1);
        for (unsigned j = 0; j < g.s.count; j++) {
            auto &a = g.s.edits[j];
            auto &b = v.state.edits[j];
            assert(a.x == b.x && a.y == b.y && a.depth == b.depth && a.tile == b.tile);
        }
        writeExpected(argv[3]);
        return 0;
    }
    if (argc == 3 && !strncmp(argv[1], "cap", 3)) {
        int slot = argv[1][3] - 'A';
        assert(slot >= 0 && slot < 3);
        fillCapacity(256 + unsigned(slot) * 65537, argv[2]);
        return 0;
    }
    bool full = argc >= 2 && std::strstr(argv[1], "End");
    if (argc == 3 && (!strcmp(argv[1], "#wizard") || !strcmp(argv[1], "#knight"))) {
        uint8_t bytes[2 + KEEP_IMAGE];
        auto *f = fopen(argv[2], "rb");
        assert(f && fread(bytes, sizeof bytes, 1, f));
        fclose(f);
        View v{};
        assert(decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
        if (!strcmp(argv[1], "#wizard"))
            assert(v.state.wizard.phase == WizardPhase::Active && v.state.wizard.hp > 0 &&
                   v.state.wizard.hp < 1500);
        else
            assert(v.state.knight.phase == KnightPhase::Active && v.state.knight.hp > 0 &&
                   v.state.knight.hp < 2500);
        return 0;
    }
    if (argc == 3 && (!strcmp(argv[1], "verify") || !strcmp(argv[1], "verifyEnd") || !strcmp(argv[1],"verifyLamp"))) {
        uint8_t bytes[2 + KEEP_IMAGE];
        auto *f = fopen(argv[2], "rb");
        assert(f && fread(bytes, sizeof bytes, 1, f));
        fclose(f);
        View v;
        assert(decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
        g.s = v.state;
        v.players[0].apply(g.s);
        if (!strcmp(argv[1],"verifyLamp"))assert(!g.s.lamps.count&&g.s.heldLamp==Lamp::Wood&&!g.s.items[Ilantern]);
        if (full)
            assert(g.s.knight.phase == KnightPhase::Beaten && g.s.wizard.phase == WizardPhase::Beaten &&
                   g.s.hearts == 1 && g.s.items[Iobsidianheart] == 0);
        assert((full || g.s.items[Iironpickaxe]) && g.tile(1, 0, 0) == workbench &&
               g.tile(0, -1, 0) == furnacestation && g.tile(-1, 1, 0) == anvilstation);
        return 0;
    }
    if (getenv("ARCTEST_NEW_WORLD"))
        g.startSeeded(strtoull(getenv("ARCTEST_NEW_WORLD"), nullptr, 0));
    else
        g.start(256);
    phase = 1;
    gather(Iwood, 50, tree);
    aligned(0, 0, 1);
    make(Iworkbench);
    place(Iworkbench);
    make(Iwoodsword);
    for (int i = 0; i < 4; i++)
        make(Iwoodpickaxe);
    phase = 2;
    gather(Istone, 20, rock);
    gather(Icoal, 10, rock);
    phase = 3;
    aligned(0, 0, 2);
    make(Ifurnace);
    place(Ifurnace);
    phase = 4;
    go(2, 1);
    go(2, 0); // Face north, standing on the natural stair; force a valid use.
    if (g.s.depth == Surface) {
        if (!world::pass(g.tile(g.s.x + g.s.dx, g.s.y + g.s.dy, Surface), false))
            fail("surface stair facing");
        press(-1);
    }
    if (g.s.depth != IronCave)
        fail("iron cave entrance");
    phase = 5;
    gather(Iironore, 30, ironore);
    phase = 6;
    go(2, 1);
    go(2, 0);
    press(-1);
    if (g.s.depth != Surface)
        fail("cave exit");
    phase = 7;
    go(0, 0);
    for (int i = 0; i < 10; i++)
        make(Iiron);
    make(Ianvil);
    aligned(0, 1, 0);
    place(Ianvil);
    make(Iironpickaxe);
    if(argc==3 && !strcmp(argv[1],"expectedLamp")){
        fprintf(stderr,"lamp baseline wood=%u slime=%u coal=%u nearest sand step=%d; surface pos %d %d\n",g.s.items[Iwood],g.s.items[Islime],g.s.items[Icoal],route(true,sand,0,0),g.s.x,g.s.y);
        phase=71;lampRoute=true;gather(Iwood,30,tree);aligned(0,0,1);make(Iwoodshovel);make(Iboat);make(Iwoodshovel);
        if(g.s.items[Iwood]<8)gather(Iwood,8,tree);
        if(g.s.items[Icoal]<3)gather(Icoal,3,rock);
        phase=72;int noSand=0;
        while(g.s.items[Isand]<12){
            int d=sandApproach();
            if(d<0){fprintf(stderr,"sand=%u pos=%d,%d\n",g.s.items[Isand],g.s.x,g.s.y);fail("no natural reachable sand");}
            if(d<4){moveOrStrike(d);continue;}d-=4;
            if(g.s.dx!=DX[d]||g.s.dy!=DY[d]){press(d);continue;}
            if(g.s.stamina<4){press(0);press(1);continue;}
            if(g.mob(g.s.x+DX[d],g.s.y+DY[d])){press(-1);continue;}
            place(Iwoodshovel);
            if(++noSand>300)fail("sand stalls");
        }
        phase=73;go(0,0);for(int i=0;i<3;i++)make(Iglass);
        if(g.s.items[Islime]<4){
            phase=74;descent(IronCave);
            for(int j=0;j<3200 && g.s.items[Islime]<4;j++){
                if(g.s.depth==Surface){descent(IronCave);continue;}
                Mob*target=nullptr;int best=10000;
                for(auto&m:g.s.mobs)if(m.hp&&m.depth==g.s.depth){
                    int dist=abs(int(m.x)-g.s.x)+abs(int(m.y)-g.s.y);int cost=dist+(m.kind==Slime||dist<=1?0:100);
                    if(cost<best){best=cost;target=&m;}}
                if(target){
                    int dx=target->x-g.s.x,dy=target->y-g.s.y;
                    if(abs(dx)+abs(dy)==1){if(dx==g.s.dx&&dy==g.s.dy)press(-1);else press(dx?dx>0:dy>0?3:2);continue;}
                    int dir=route(false,dirt,target->x,target->y);if(dir>=0&&dir<4){moveOrStrike(dir);continue;}
                }
                moveOrStrike((j/3)%4);
            }
            if(g.s.items[Islime]<4){for(auto&m:g.s.mobs)fprintf(stderr,"mob k%u hp%u d%u %d,%d\n",m.kind,m.hp,m.depth,m.x,m.y);fprintf(stderr,"slime count=%u\n",g.s.items[Islime]);fail("no slime after legal hunt");}
            if(g.s.depth!=Surface){go(2,1);go(2,0);press(-1);}
        }
        phase=75;aligned(0,0,1);make(Ilantern);place(Ilantern);
        if(g.s.heldLamp!=Lamp::Wood)fail("lamp did not equip");
        puts("#held");for(int j=0;j<64&&!g.s.lamps.count;j++){if(j)press((j/3)%4);press(-1);}if(g.s.lamps.count!=1)fail("lamp not placed");
        puts("#placed");press(-1);if(g.s.lamps.count||g.s.heldLamp!=Lamp::Wood)fail("did not recover lamp");
        writeExpected(argv[2]);fprintf(stderr,"PASS %u actions fresh lamp craft/hand/place/pick up.\n",steps);return 0;
    }
    if (full)
        finale();
    if (argc == 3 && (!strcmp(argv[1], "expected") || !strcmp(argv[1], "expectedEnd"))) {
        writeExpected(argv[2]);
    }
    fprintf(stderr,
            "PASS %u actions, fresh seed %llu, natural wood/stone/coal/30 iron ore, workbench, furnace, 10 "
            "smelts, anvil and iron pick; %u edits. No injected state.\n",
            steps, static_cast<unsigned long long>(g.s.fullSeed()), g.s.count);
}
