#include "coop/wire.h"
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
    bytes[0] = n;
    bytes[1] = n >> 8;
    auto *f = fopen(path, "wb");
    assert(f && fwrite(bytes, sizeof bytes, 1, f));
    fclose(f);
}
int main(int argc, char **argv) {
    assert(argc == 3);
    Session s;
    s.open(256);
    auto &g = s.g;
    if (!strcmp(argv[1], "room")) {
        // Declared end-of-cast fixture: three guests move before the owner gives the final wait input.
        for (auto &m : g.s.mobs)
            m = {};
        set(g.s, 0, 1, Surface, water);
        g.s.items[Iwoodfishingrod] = 1;
        assert(g.useItem(Iwoodfishingrod));
        g.s.fishingLine.ticks = 4;
        for (unsigned rngSeed = 1; rngSeed < 10000; ++rngSeed) {
            Game probe = g;
            probe.s.rng = rngSeed;
            tickFishing(probe);
            if (probe.s.items[Irawfish]) {
                g.s.rng = rngSeed;
                slot(s, argv[2]);
                return 0;
            }
        }
        assert(false);
    }
    if (!strcmp(argv[1], "seed")) {
        g.s.items[Iwood] = 10;
        g.s.items[Istring] = 3;
        g.s.items[Icoal] = 1;
        g.s.hunger = 5;
        set(g.s, -1, 0, Surface, workbench);
        set(g.s, 1, 0, Surface, ovenstation);
        set(g.s, 0, 1, Surface, water);
        slot(s, argv[2]);
        printf("C %d %d %d %d %d %d\n", recipe(Iwoodfishingrod), recipe(Icookedfish), int(Iwoodfishingrod),
               int(Icookedfish), NR, int(ITEM_COUNT));
        assert(g.make(recipe(Iwoodfishingrod)));
        for (unsigned turns = 0; !g.s.items[Irawfish]; ++turns) {
            assert(turns < 2000 && g.s.depth == Surface && g.s.x == 0 && g.s.y == 0);
            if (!g.s.fishingLine.active) {
                assert(g.useItem(Iwoodfishingrod));
                puts("CAST");
            } else {
                assert(g.action());
                puts("WAIT");
            }
        }
        assert(g.make(recipe(Icookedfish)) && g.useItem(Icookedfish));
        printf("E %u %u %u\n", g.s.hunger, unsigned(g.s.wear[Iwoodfishingrod]), g.s.turn);
        return 0;
    }
    uint8_t bytes[2 + KEEP_IMAGE]{};
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(bytes, sizeof bytes, 1, f));
    fclose(f);
    View v;
    assert(decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
    auto &a = v.players[0];
    if (!strcmp(argv[1], "roomcatch")) {
        assert(a.ack == 1 && a.items[Irawfish] == 1 && a.wear[Iwoodfishingrod] == 1 && !a.fishingLine.active);
        for (unsigned i = 1; i < 4; i++)
            assert(v.players[i].ack == 1 && !v.players[i].items[Irawfish] &&
                   !v.players[i].fishingLine.active);
        return 0;
    }
    if (!strcmp(argv[1], "cast")) {
        assert(a.fishingLine.active && a.fishingLine.ticks < 120 && a.fishingLine.ticks > 0 &&
               a.wear[Iwoodfishingrod] == 1 && !a.items[Irawfish]);
        return 0;
    }
    assert(!a.items[Irawfish] && !a.items[Icookedfish] && !a.items[Icoal] && a.items[Iwoodfishingrod] == 1 &&
           !a.fishingLine.active);
    printf("%u %u %u\n", a.hunger, unsigned(a.wear[Iwoodfishingrod]), v.state.turn);
}
