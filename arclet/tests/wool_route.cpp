#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
int recipe(Item item) {
    for (int i = 0; i < NR; i++)
        if (recipes[i].out == item)
            return i;
    return -1;
}
void slot(Session &s, const char *path) {
    uint8_t bytes[2 + KEEP_IMAGE]{};
    s.players[0].read(s.g.s);
    int n = encode(s, bytes + 2, KEEP_IMAGE);
    assert(n);
    bytes[0] = uint8_t(n);
    bytes[1] = uint8_t(n >> 8);
    auto *f = fopen(path, "wb");
    assert(f && fwrite(bytes, sizeof bytes, 1, f));
    fclose(f);
}
int main(int argc, char **argv) {
    assert(argc == 3);
    Session s;
    s.open(256);
    auto &g = s.g;
    if (!strcmp(argv[1], "seed")) {
        g.s.items[Iwhitewool] = 5;
        g.s.items[Iiron] = 4;
        g.s.items[Iwood] = 10;
        g.s.mobs[0] = {0, 1, 0, Sheep, 1};
        set(g.s, 1, 0, 0, workbench);
        set(g.s, -1, 0, 0, anvilstation);
        for (int dx = -1; dx <= 1; dx++)
            set(g.s, dx, dx == 0 ? 2 : 1, 0, wallplank);
        slot(s, argv[2]);
        printf("%d %d %d %d %d %d\n", recipe(Ishears), recipe(Iloom), recipe(Istring), int(Iloom), NR,
               int(ITEM_COUNT));
        return 0;
    }
    uint8_t b[2 + KEEP_IMAGE];
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(b, sizeof b, 1, f));
    fclose(f);
    View v;
    assert(decode(b + 2, b[0] + 256 * b[1], v));
    auto &a = v.players[0];
    if (!strcmp(argv[1], "cut")) {
        assert(v.state.mobs[0].kind == ClippedSheep && v.state.mobs[0].hp == 1 && a.items[Iwhitewool] > 5 &&
               a.items[Ishears] == 1 && a.wear[Ishears] == 1 && !a.items[Iiron]);
        return 0;
    }
    assert(!v.state.mobs[0].hp && a.items[Irawbeef] >= 1 && a.items[Istring] == 2 && a.wear[Ishears] == 1 &&
           a.items[Iwood] == 0 && !a.items[Iloom]);
    assert(findEdit(v.state, 0, 1, Surface) >= 0 &&
           v.state.edits[findEdit(v.state, 0, 1, Surface)].tile == loomstation);
}
