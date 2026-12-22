#include "coop/wire.h"
#include "domain/food.h"
#include <cstdio>
#include <cassert>
#include <cstring>
using namespace coop;
int recipe(Item item) {
    for (int i = 0; i < NR; i++)
        if (recipes[i].out == item)
            return i;
    return -1;
}
int main(int argc, char **argv) {
    assert(argc == 3);
    uint8_t raw[KEEP_IMAGE + 2]{};
    Session s;
    s.open(256);
    auto &g = s.g;
    if (!strcmp(argv[1], "seed") || !strcmp(argv[1], "room")) {
        for (auto &m : g.s.mobs)
            m = {};
        set(g.s, 0, 1, Surface, grass);
        set(g.s, -1, 0, Surface, workbench);
        g.s.turn = 0;
        g.s.items[Iwood] = 7;
        g.s.items[Istring] = 2;
        g.s.items[Istone] = 2;
        g.s.mobs[0] = {0, 1, Surface, Slime, 1};
        if (!strcmp(argv[1], "room")) {
            g.s.items[Iwoodbow] = 1;
            g.s.items[Iarrow] = 2;
            g.useItem(Iwoodbow);
        }
        s.players[0].read(g.s);
        int n = encode(s, raw + 2, KEEP_IMAGE);
        assert(n);
        raw[0] = n;
        raw[1] = n >> 8;
        auto *f = fopen(argv[2], "wb");
        assert(f && fwrite(raw, sizeof raw, 1, f));
        fclose(f);
        printf("%d %d %d %d %d\n", recipe(Iwoodbow), recipe(Iarrow), int(Iwoodbow), NR, int(ITEM_COUNT));
        return 0;
    }
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(raw, sizeof raw, 1, f));
    fclose(f);
    View v;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
    auto &a = v.players[0];
    if (!strcmp(argv[1], "roomhit")) {
        assert(!v.state.mobs[0].hp && (a.items[Islime]>=1 && a.items[Islime]<=3) && a.items[Iarrow] == 1 && a.wear[Iwoodbow] == 1 &&
               a.ack == 2);
        for (unsigned i = 1; i < 4; i++)
            assert(!v.players[i].items[Islime] && v.players[i].ack == 1);
        return 0;
    }
    assert(!a.items[Iwood] && !a.items[Istring] && !a.items[Istone] && a.items[Iwoodbow] == 1 &&
           a.items[Iarrow] == 2 && a.wear[Iwoodbow] == 1 && a.archery.equipped == 1);
    if (!strcmp(argv[1], "flight")) {
        assert(a.archery.shot.life && a.archery.shot.depth == Surface && v.state.mobs[0].hp == 1 &&
               !a.items[Islime]);
        return 0;
    }
    assert(!a.archery.shot.life && !v.state.mobs[0].hp && (a.items[Islime]>=1 && a.items[Islime]<=3));
}
