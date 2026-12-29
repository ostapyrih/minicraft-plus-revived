// Plan controller commands against the normal game. No fixture edits, teleports, inventory grants or clock
// changes.
#include "coop/wire.h"
#include "domain/expansion.h"
#include "domain/initial_surface.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
#include <utility>
#include <vector>
using namespace coop;
constexpr uint64_t WorldSeed = 0x8000000100000100ull;
constexpr uint64_t RoomSeed = WorldSeed + 2;
constexpr int R = 70, N = R * 2 + 1;
const int dx[] = {-1, 1, 0, 0}, dy[] = {0, 0, -1, 1};
const char *key[] = {"LEFT", "RIGHT", "UP", "DOWN"};
bool inside(int x, int y) { return x >= -64 && x < 64 && y >= -64 && y < 64; }
int idx(int x, int y) { return (y + R) * N + x + R; }
struct Plan {
    Game g;
    Tile cells[N * N];
    int emitted = 0, editX = 0, editY = 0;
    int pos() const { return idx(g.s.x, g.s.y); }
    void command(int d) {
        assert(++emitted < 2000);
        puts(d == 4 ? "A" : key[d]);
        if (d == 4)
            g.action();
        else
            g.move(dx[d], dy[d]);
        assert(g.s.depth == Surface);
    }
    void initialize(uint64_t seed) {
        g.startSeeded(seed);
        for (int y = -R; y <= R; ++y)
            for (int x = -R; x <= R; ++x)
                cells[idx(x, y)] = g.tile(x, y, Surface);
    }
    int cost(Tile t) {
        if (t == stairsup || t == stairsdown)
            return 999999;
        return pass(t, false) ? 1 : t == tree ? 8 : t == rock ? 35 : 999999;
    }
    bool target(int x, int y, int &face) {
        if (inside(x, y))
            return false;
        for (int d = 0; d < 4; ++d) {
            int nx = x + dx[d], ny = y + dy[d];
            if (inside(nx, ny) || std::abs(nx) > R || std::abs(ny) > R)
                continue;
            if (cells[idx(nx, ny)] == tree) {
                face = d;
                return true;
            }
        }
        return false;
    }
    // Dijkstra allows hand chopping, but favors walking. Water is never passable without a crafted boat.
    bool route(bool home, std::vector<int> &path, int &face) {
        std::vector<int> dist(N * N, 999999), prev(N * N, -1);
        using V = std::pair<int, int>;
        std::priority_queue<V, std::vector<V>, std::greater<V>> q;
        dist[pos()] = 0;
        q.push({0, pos()});
        while (!q.empty()) {
            auto [w, n] = q.top();
            q.pop();
            if (w != dist[n])
                continue;
            int x = n % N - R, y = n / N - R;
            if (home ? (x == 0 && y == 0) : target(x, y, face)) {
                while (prev[n] >= 0) {
                    int k = prev[n];
                    path.push_back(k);
                    n -= dx[k] + N * dy[k];
                }
                std::reverse(path.begin(), path.end());
                return true;
            }
            for (int d = 0; d < 4; ++d) {
                int nx = x + dx[d], ny = y + dy[d];
                if (std::abs(nx) > R || std::abs(ny) > R)
                    continue;
                int a = idx(nx, ny), w2 = w + cost(cells[a]);
                if (w2 >= dist[a])
                    continue;
                dist[a] = w2;
                prev[a] = d;
                q.push({w2, a});
            }
        }
        return false;
    }
    void cross(bool home) {
        std::vector<int> path;
        int face = -1;
        assert(route(home, path, face));
        for (auto d : path) {
            int x = g.s.x + dx[d], y = g.s.y + dy[d];
            for (int tries = 0; g.s.x != x || g.s.y != y;) {
                assert(++tries < 160);
                command(d);
                if (g.s.x != x || g.s.y != y)
                    command(4);
            }
            cells[idx(x, y)] = g.tile(x, y, Surface);
        }
        if (!home) {
            int x = g.s.x + dx[face], y = g.s.y + dy[face];
            int n = g.s.items[Iwood];
            assert(!inside(g.s.x, g.s.y) && !inside(x, y) && g.tile(x, y, Surface) == tree);
            command(face);
            assert(g.s.x + dx[face] == x && g.s.y + dy[face] == y);
            for (int tries = 0; g.tile(x, y, Surface) == tree;) {
                assert(++tries < 80);
                command(4);
            }
            assert(g.tile(x, y, Surface) == grass && g.s.items[Iwood] > n);
            editX = x;
            editY = y;
            cells[idx(x, y)] = grass;
        } else
            assert(!g.s.x && !g.s.y);
    }
    void state() {
        printf("@ %d %d %d %d %u %u %u\n", g.s.x, g.s.y, editX, editY, g.s.turn, g.s.items[Iwood], g.s.count);
    }
};
static unsigned slotChecksum(const uint8_t *raw, unsigned size) {
    unsigned v=~unsigned('a');
    for (unsigned i=0;i<size;++i) {
        v^=raw[i];
        for (int j=0;j<8;++j) v=(v>>1)^(0xedb88320u & (0u-(v&1u)));
    }
    return ~v;
}
View loadFile(const char *p) {
    FILE *f = fopen(p, "rb");
    uint8_t raw[MAX_IMAGE + 6];
    assert(f);
    auto size = fread(raw, 1, sizeof raw, f);
    assert(size >= 4 && fgetc(f) == EOF);
    unsigned length = raw[0] + 256u * raw[1];
    assert(length >= 2 && length + 2 <= size);
    assert(size==length+6);
    auto sum=slotChecksum(raw,size-4);
    for (unsigned i=0;i<4;++i) assert(raw[size-4+i]==uint8_t(sum>>(8*i)));
    fclose(f);
    View v;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
    return v;
}
void saveActorView(const char *file, View v, unsigned who, uint64_t seed) {
    Session s;
    s.open(v.state.seed);
    s.g.s = v.state;
    s.g.s.seed = uint32_t(seed);
    s.g.s.seedHigh = uint32_t(seed >> 32);
    s.players[0] = v.players[who];
    s.players[0].apply(s.g.s);
    uint8_t bytes[MAX_IMAGE + 6]{};
    int n = encode(s, bytes + 2, MAX_IMAGE);
    assert(n);
    bytes[0] = n;
    bytes[1] = n >> 8;
    auto *f = fopen(file, "wb");
    auto sum=slotChecksum(bytes,n+2);
    for (unsigned i=0;i<4;++i) bytes[n+2+i]=uint8_t(sum>>(8*i));
    assert(f && fwrite(bytes, n+6, 1, f));
    fclose(f);
}
struct NearbyTrip {
    int x, y;
    std::vector<int> keys;
};
NearbyTrip roomPlan() {
    Game g;
    g.startSeeded(RoomSeed);
    constexpr int L = 6, W = L * 2 + 1;
    auto id = [](int x, int y) { return x + L + (y + L) * W; };
    std::queue<int> q;
    q.push(id(0, 0));
    int prev[W * W];
    std::fill_n(prev, W * W, -2);
    prev[id(0, 0)] = -1;
    while (!q.empty()) {
        int n = q.front();
        q.pop();
        int x = n % W - L, y = n / W - L;
        for (int d = 0; d < 4; ++d) {
            int nx = x + dx[d], ny = y + dy[d];
            if (std::abs(nx) > L || std::abs(ny) > 2)
                continue;
            Tile tile = g.tile(nx, ny, Surface);
            int to = id(nx, ny);
            if (tile == tree && g.starter.atSeed(uint32_t(RoomSeed), nx, ny, Surface) == TILE_COUNT) {
                NearbyTrip r{nx, ny, {}};
                while (prev[n] >= 0) {
                    int k = prev[n];
                    r.keys.push_back(k);
                    n -= dx[k] + W * dy[k];
                }
                std::reverse(r.keys.begin(), r.keys.end());
                auto tiles = r.keys;
                r.keys.clear();
                for (int k : tiles) {
                    // One display input is three pixels. Five commands approach
                    // each tile centre with at most one pixel of error per tile.
                    for (int step=0;step<5;++step) {
                        r.keys.push_back(k);
                        for (int pixel=0;pixel<3;++pixel) assert(g.walk(dx[k],dy[k]));
                    }
                }
                assert(g.s.x==x && g.s.y==y);
                if (g.s.dx != dx[d] || g.s.dy != dy[d]) {
                    r.keys.push_back(d);
                    for (int pixel=0;pixel<3;++pixel) g.walk(dx[d],dy[d]);
                    assert(g.s.x==x && g.s.y==y);
                }
                for (int h = 0; g.tile(nx, ny, Surface) == tree;) {
                    assert(++h < 12);
                    r.keys.push_back(4);
                    g.action();
                }
                assert(g.s.items[Iwood] && g.tile(nx, ny, Surface) == grass);
                return r;
            }
            if (prev[to] == -2 && pass(tile, false) && tile != stairsup && tile != stairsdown &&
                !g.mob(nx, ny)) {
                prev[to] = d;
                q.push(to);
            }
        }
    }
    assert(false);
    return {};
}
// Independent gold from the pinned Java oracles. Finite LevelGen(worldSeed, chunks 0,0..1,1,
// island/normal), expansion LevelGen.advanceChunk(worldSeed,chunk 2,0,elevation 0, portable clock).
// Tile/data byte ordering is documented by initial_surface_pairs.py and expansion_pairs.py.
void checkJavaTerrain(uint64_t seed) {
    constexpr int xy[][2] = {{3, 0}, {3, 1}, {63, -4}, {63, -5}, {64, -4}, {64, -5}};
    constexpr Tile golden[][6] = {{water, water, grass, grass, grass, tree},
                                  {tree, tree, grass, grass, grass, grass},
                                  {grass, grass, grass, grass, sand, sand}};
    int row = seed == WorldSeed ? 0 : seed == RoomSeed ? 1 : seed == (RoomSeed ^ (3ull << 32)) ? 2 : -1;
    assert(row >= 0);
    Game fresh;
    fresh.startSeeded(seed);
    for (int q = 0; q < 6; ++q)
        assert(fresh.tile(xy[q][0], xy[q][1], Surface) == golden[row][q]);
}
int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "room-plan")) {
        auto r = roomPlan();
        for (int k : r.keys)
            puts(k == 4 ? "A" : key[k]);
        fprintf(stderr, "Nearby natural tree: %d,%d, %zu inputs\n", r.x, r.y, r.keys.size());
        return 0;
    }
    if (argc == 6 && !strcmp(argv[1], "peer-view")) {
        auto v = loadFile(argv[2]);
        unsigned who = atoi(argv[3]);
        auto &s = v.state;
        assert(s.generator == 2 && s.fullSeed() == RoomSeed && v.map[0] == 0 && v.map[1] == 1);
        auto &host = v.players[0], &guest = v.players[1];
        assert(!host.items[Iwood] && host.ack == 0 && guest.items[Iwood] &&
               guest.ack == unsigned(atoi(argv[5])));
        auto r = roomPlan();
        int e = findEdit(s, r.x, r.y, Surface);
        assert(e >= 0 && s.edits[e].tile == grass);
        initial::SurfaceRegion init;
        initial::SurfaceSpec spec;
        spec.worldSeed = RoomSeed;
        initial::Cell base;
        assert(init.read(spec, r.x + 64, r.y + 64, base) && base.tile == tree);
        assert(who < 2);
        auto &a = v.players[who], &b = v.players[1 - who];
        printf("%d %d %d %d\n", a.x, a.y, b.x, b.y);
        saveActorView(argv[4], v, who, RoomSeed);
        return 0;
    }
    if (argc == 4 && !strcmp(argv[1], "alternate")) {
        auto v = loadFile(argv[2]);
        saveActorView(argv[2], v, 0, strtoull(argv[3], nullptr, 16));
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "plan")) {
        Plan p;
        p.initialize(WorldSeed);
        p.cross(false);
        p.state();
        p.cross(true);
        p.state();
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "check")) {
        auto v = loadFile(argv[2]);
        auto &s = v.state;
        assert(s.generator == 2 && s.fullSeed() == strtoull(argv[3], nullptr, 16));
        checkJavaTerrain(s.fullSeed());
        if (argc == 4)
            return 0;
        assert(argc == 11);
        int x = atoi(argv[4]), y = atoi(argv[5]), tx = atoi(argv[6]), ty = atoi(argv[7]);
        assert(s.x == x && s.y == y && s.turn == unsigned(atoi(argv[8])) && s.items[Iwood] == atoi(argv[9]) &&
               s.count == atoi(argv[10]));
        assert(!inside(tx, ty));
        int e = findEdit(s, tx, ty, Surface);
        assert(e >= 0 && s.edits[e].tile == grass);
        // Verify source terrain independent of the authoritative edit index/viewport cache.
        expansion::Cell natural;
        assert(expansion::sample(initial::layerSeed(s.fullSeed(), 0), 0, tx + 64, ty + 64, natural) &&
               natural.tile == tree);
        printf("seed %016llx, player %d,%d; cleared natural expansion tree at %d,%d; wood %d, turn %u\n",
               (unsigned long long)s.fullSeed(), x, y, tx, ty, s.items[Iwood], s.turn);
        return 0;
    }
    return 2;
}
