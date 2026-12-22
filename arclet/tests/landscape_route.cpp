#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
int rx(Item i) {
    for (int n = 0; n < NR; n++)
        if (recipes[n].out == i)
            return n;
    return -1;
}
int main(int argc, char **argv) {
    assert(argc == 3);
    uint8_t raw[KEEP_IMAGE + 2]{};
    Session s;
    s.open(256);
    auto &g = s.g;
    if (!strcmp(argv[1], "seed")) {
        for (auto &m : g.s.mobs)
            m = {};
        set(g.s, 0, 1, Surface, sand);
        set(g.s, 0, -1, Surface, lava);
        set(g.s, 1, 0, Surface, water);
        set(g.s, -1, 0, Surface, anvilstation);
        set(g.s, -1, 1, Surface, furnacestation);
        g.s.items[Iiron] = 5;
        g.s.items[Iwoodshovel] = 1;
        g.s.items[Isand] = 3;
        g.s.items[Icoal] = 1;
        s.players[0].read(g.s);
        int n = encode(s, raw + 2, KEEP_IMAGE);
        assert(n);
        raw[0] = n;
        raw[1] = n >> 8;
        auto *f = fopen(argv[2], "wb");
        assert(f && fwrite(raw, sizeof raw, 1, f));
        fclose(f);
        printf("%d %d %d %d %d %d %d\n", rx(Iemptybucket), rx(Iglass), int(Iwoodshovel), int(Iemptybucket),
               int(Iwaterbucket), NR, int(ITEM_COUNT));
        return 0;
    }
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(raw, sizeof raw, 1, f));
    fclose(f);
    View v;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
    auto &a = v.players[0];
    assert(a.items[Iwoodshovel] && a.wear[Iwoodshovel] == 1 && a.items[Iiron] == 0 && a.x == 0);
    auto tile = [&](int x, int y) {
        int i = findEdit(v.state, x, y, Surface);
        assert(i >= 0);
        return v.state.edits[i].tile;
    };
    if (!strcmp(argv[1], "water")) {
        assert(a.y == 0 && a.items[Iwaterbucket] == 1 && !a.items[Iemptybucket] && a.items[Isand] == 4 &&
               tile(1, 0) == hole);
        return 0;
    }
    assert(a.y == 1 && a.items[Iemptybucket] == 1 && !a.items[Iwaterbucket] && a.items[Iglass] == 1 &&
           !a.items[Isand] && !a.items[Icoal] && tile(0, -1) == obsidian);
}
