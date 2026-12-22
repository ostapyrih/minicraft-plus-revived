// Rebuild the golden input with the source files/headers of the wire-20 checkpoint:
// a4d9aca2. No use of the current encoder. Destination is the normal map_a SDK slot.
#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main(int argc, char **argv) {
    static_assert(WIRE == 20, "compile against the wire-20 port");
    assert(argc == 2);
    Session s;
    s.open(256);
    auto &g = s.g;
    for (auto &m : g.s.mobs)
        m = {};
    for (int y = 0; y < 4; y++)
        set(g.s, 0, y, Surface, grass);
    set(g.s, 0, -1, Surface, wallplank);
    g.s.mobs[0] = {0, 2, Surface, Slime, 6};
    s.players[0].read(g.s);
    uint8_t bytes[2 + MAX_IMAGE]{};
    int n = encode(s, bytes + 2, MAX_IMAGE);
    bytes[0] = n;
    bytes[1] = n >> 8;
    auto *f = fopen(argv[1], "wb");
    assert(n && f && fwrite(bytes, sizeof bytes, 1, f));
    fclose(f);
}
