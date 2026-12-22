#include "coop/terrain_codec.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    assert(s.join(0, 87));
    auto &g = s.g;
    for (unsigned i = 0; i < DENSE_AFTER; i++)
        assert(set(g.s, -200 + i, -100, 0, wallplank));
    // Signed x/y division, three results in the same chunk, crossing both boundaries.
    assert(recordHarvestChange(g.s, -1, -1, Surface, grass));
    assert(recordHarvestChange(g.s, -2, -1, Surface, dirt));
    assert(recordHarvestChange(g.s, -8, -8, IronCave, dirt));
    assert(recordHarvestChange(g.s, 0, 0, Surface, grass));
    assert(patchCells(g.s.patches) == 4 && g.s.patches.count == 4 && validPatches(g.s.patches));
    assert(g.tile(-1, -1, Surface) == grass && g.tile(-2, -1, Surface) == dirt);
    assert(set(g.s, -1, -1, Surface, wallplank) && g.tile(-1, -1, Surface) == wallplank);
    assert(!canHarvestChange(g.s, 32001, 0, Surface, dirt));
    // Fill every bitmap and remaining generic edit in a separate map; the last slot of a patch
    // still works when generic records and new regions are exhausted.
    s.open(65793);
    for (unsigned i = 0; i < MAX_EDITS; i++)
        assert(set(g.s, -500 + i, -100, 0, wallplank));
    for (int ch = 0; ch < int(PATCHES); ch++)
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++)
                if (ch != 31 || x != 7 || y != 7)
                    assert(recordHarvestChange(g.s, 8 * ch + x, y, IronCave, dirt));
    assert(!canHarvestChange(g.s, 500, 40, IronCave, dirt));
    assert(recordHarvestChange(g.s, 255, 7, IronCave, dirt));
    assert(patchCells(g.s.patches) == 2048 && g.s.count == 192 && validPatches(g.s.patches));
    assert(!recordHarvestChange(g.s, 350, 48, IronCave, dirt));
    uint8_t bytes[MAX_IMAGE];
    s.players[0].read(g.s);
    int n = encode(s, bytes, sizeof bytes);
    View v;
    assert(n && decode(bytes, n, v) && patchCells(v.state.patches) == 2048 && v.state.count == 192);
    auto &ps = v.state.patches;
    auto prev = ps.entries[1];
    ps.entries[1] = ps.entries[0];
    assert(!validPatches(ps));
    ps.entries[1].result = grass;
    assert(!validPatches(ps));
    ps.entries[1] = prev;
    for (auto &row : ps.entries[1].rows)
        row = 0;
    assert(!validPatches(ps));
    puts("PASS 2048 compact cells + 192 arbitrary edits; negative boundaries, explicit precedence, full "
         "refusal, malformed overlap, durable roundtrip.");
}
