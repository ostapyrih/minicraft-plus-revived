// Build only against 5d2a3d679b54 (old game/codec). No changed map or inventory is injected.
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main(int argc, char **argv) {
    static_assert(WIRE == 23);
    assert(argc == 2);
    Session room;
    room.open(256);
    auto &g = room.g;
    g.startSeeded(0x100000100ULL);
    g.move(0, 1);
    for (int tries = 0; tries < 32 && g.tile(0, 2, Surface) == tree; tries++)
        g.action();
    assert(g.tile(0, 2, Surface) == grass && g.s.items[Iacorn] && g.useItem(Iacorn));
    assert(g.tile(0, 2, Surface) == tree && !plotAt(g.s, 0, 2, Surface));
    room.players[0].read(g.s);
    uint8_t b[MAX_IMAGE + 2]{};
    int n = encode(room, b + 2, MAX_IMAGE);
    b[0] = n;
    b[1] = n >> 8;
    auto *f = fopen(argv[1], "wb");
    assert(n && f && fwrite(b, sizeof b, 1, f));
    fclose(f);
}
