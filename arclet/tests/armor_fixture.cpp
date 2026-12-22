#include "coop/wire.h"
#include "domain/food.h"
#include <cstdio>
#include <cassert>
#include <cstring>
using namespace coop;
int main(int argc, char **argv) {
    assert(argc == 3);
    uint8_t bytes[KEEP_IMAGE + 2]{};
    if (!strcmp(argv[1], "seed")) {
        Session s;
        s.open(256);
        auto &g = s.g;
        // Test a station, ten leather, one nearby hostile. No armour, damage or timers are injected.
        set(g.s, 0, -1, Surface, workbench);
        g.s.items[Ileather] = 10;
        g.s.mobs[0] = {1, 0, Surface, Zombie, 6};
        s.players[0].read(g.s);
        int n = encode(s, bytes + 2, KEEP_IMAGE);
        bytes[0] = n & 255;
        bytes[1] = n >> 8;
        auto *f = fopen(argv[2], "wb");
        assert(f && fwrite(bytes, sizeof bytes, 1, f));
        fclose(f);
        for (int i = 0; i < NR; i++)
            if (recipes[i].out == Ileatherarmor)
                printf("%d %d %d %d\n", i, NR, int(Ileatherarmor), int(ITEM_COUNT));
    } else {
        auto *f = fopen(argv[2], "rb");
        assert(f && fread(bytes, sizeof bytes, 1, f));
        fclose(f);
        View v{};
        assert(decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
        auto &a = v.players[0];
        assert(!a.items[Ileather] && !a.items[Ileatherarmor] && a.armor.rank == 1);
        if (!strcmp(argv[1], "equipped"))
            assert(a.armor.points == 30 && a.hp == 10);
        else
            assert(a.armor.points == 28 && a.hp == 9 && a.armor.buffer == 0);
    }
}
