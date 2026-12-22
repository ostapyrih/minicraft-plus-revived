#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session t;
    t.open(256);
    auto &g = t.g;
    assert(g.s.count == 0 && g.tile(0, 2, Surface) == tree);
    // Materialize a player's actual change at the same position; derivation must never win over it.
    assert(set(g.s, 0, 2, Surface, sand) && g.tile(0, 2, Surface) == sand && g.s.count == 1);
    // Linked stairs already generated in the arrival layer use zero slots.
    assert(g.takeStairs(stairsdown, 2, 0) && g.s.count == 1);
    assert(g.takeStairs(stairsup, 2, 0) && g.s.count == 1);
    t.players[0].read(g.s);
    for (unsigned i = 1; i < MAX_EDITS; i++)
        assert(set(g.s, 100 + i, 100, Surface, dirt));
    assert(g.s.count == 192 && !set(g.s, 1000, 1000, Surface, rock));
    // Full construction budget must not strand players at a pre-existing, unmodified link.
    assert(g.takeStairs(stairsdown, 2, 0) && g.s.depth == IronCave && g.s.count == 192);
    uint8_t bytes[MAX_IMAGE];
    View v;
    t.players[0].read(g.s);
    int n = encode(t, bytes, MAX_IMAGE);
    assert(n && decode(bytes, n, v) && v.state.layout == 1 && v.state.count == 192);
    g.s = v.state;
    assert(g.tile(0, 2, Surface) == sand);
    bytes[n - 22] = 2;
    assert(!decode(bytes, n, v)); // unknown derived layout must never be treated as current
    // A legacy save without the marker must not materialize any features it never had.
    g.s.layout = 0;
    g.s.count = 0;
    assert(g.tile(2, 0, Surface) == natural(256, 2, 0, Surface));
    puts("PASS all 192 edits available, full-capacity traversal, changed tiles and durable layout survive; "
         "unknown version rejected, legacy not reinterpreted.");
}
