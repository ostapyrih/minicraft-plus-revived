#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
int recipe(Item i) {
    for (int n = 0; n < NR; ++n)
        if (recipes[n].out == i)
            return n;
    return -1;
}
int main(int argc, char **argv) {
    assert(argc == 3);
    uint8_t bytes[KEEP_IMAGE + 2]{};
    if (!strcmp(argv[1], "seed")) {
        Session s;
        s.open(256);
        auto &g = s.g;
        for (auto &m : g.s.mobs)
            m = {10, 10, IronCave, Pig, 5};
        set(g.s, 0, 1, Surface, hole);
        set(g.s, 0, -1, Surface, hole);
        set(g.s, 2, 0, Surface, sand);
        g.s.items[Iwood] = 7;
        g.s.items[Igemaxe] = 1;
        s.players[0].read(g.s);
        int n = encode(s, bytes + 2, KEEP_IMAGE);
        assert(n);
        bytes[0] = n;
        bytes[1] = n >> 8;
        auto *f = fopen(argv[2], "wb");
        assert(f && fwrite(bytes, sizeof bytes, 1, f));
        fclose(f);
        printf("%d %d %d %d %d %d %d %d %d %d %d\n", recipe(Iplank), recipe(Iplankwall), recipe(Iwooddoor),
               recipe(Iwoodfence), int(Iplank), int(Iplankwall), int(Iwooddoor), int(Iwoodfence),
               int(Igemaxe), NR, int(ITEM_COUNT));
        return 0;
    }
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(bytes, sizeof bytes, 1, f));
    fclose(f);
    View v;
    assert(decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
    auto &s = v.state;
    auto &a = v.players[0];
    auto tile = [&](int x, int y) {
        int n = findEdit(s, x, y, Surface);
        assert(n >= 0);
        return s.edits[n].tile;
    };
    if (!strcmp(argv[1], "built")) {
        assert(tile(0, 1) == opendoor && tile(0, -1) == wallplank && tile(2, 0) == fence);
        assert(a.x == 1 && a.y == 0 && !a.items[Iwood] && a.items[Iplank] == 1 && !a.items[Iwoodfence] &&
               !a.items[Iwooddoor] && !a.items[Iplankwall]);
    } else {
        assert(tile(2, 0) == sand && tile(0, -1) == floorplank && tile(0, 1) == hole);
        assert(a.items[Iwoodfence] == 1 && a.items[Iwooddoor] == 1 && a.items[Iplank] >= 3 &&
               a.items[Iplank] <= 5);
        assert(a.wear[Igemaxe] == 7); // four wall hits, fence, door, floor
    }
}
