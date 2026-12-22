#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main(int argc, char **argv) {
    assert(argc == 2);
    Session s;
    s.open(256);
    auto &g = s.g;
    // A long-running local world containing 2240 distinct edited cells. At spawn the
    // south tree is gone; a fresh world would block the second Down, as would a dropped patch.
    for (unsigned i = 0; i < MAX_EDITS; i++)
        assert(set(g.s, int(i) + 300, 300, Surface, wallplank));
    for (unsigned group = 0; group < PATCHES; group++)
        for (int x = 0; x < 8; x++)
            for (int y = 0; y < 8; y++)
                assert(recordHarvestChange(g.s, 8 * group + x, y, Surface, grass));
    s.players[0].read(g.s);
    uint8_t bytes[2 + KEEP_IMAGE]{};
    int n = encode(s, bytes + 2, KEEP_IMAGE);
    assert(n > CHUNK * 9 && n <= KEEP_IMAGE);
    bytes[0] = uint8_t(n);
    bytes[1] = uint8_t(n >> 8);
    auto *f = fopen(argv[1], "wb");
    assert(f && fwrite(bytes, sizeof bytes, 1, f));
    fclose(f);
}
