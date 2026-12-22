#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++)
        assert(s.join(i, 10 + i));
    auto &g = s.g;
    assert(set(g.s, 0, 1, 0, wheatcrop));
    g.s.plots[0] = {uint8_t(findEdit(g.s, 0, 1, 0) + 1), 7 << 3};
    // Keep an empty bed hydrated so harvest isn't immediately followed by natural dry decay.
    set(g.s, 1, 1, 0, water);
    for (auto &a : s.players) {
        a.dx = 0;
        a.dy = 1;
    }
    assert(s.cmd(1, 1, Use));
    auto n = s.players[1].items[Iwheat];
    assert(n >= 2 && n <= 4 && s.players[1].items[Iwheatseeds] == 1);
    assert(!s.cmd(1, 1, Use) && s.cmd(2, 1, Use));
    assert(!s.players[2].items[Iwheat] && s.players[1].items[Iwheat] == n);
    assert(s.cmd(1, 2, Place, Iwheatseeds) && !s.players[1].items[Iwheatseeds] &&
           g.tile(0, 1, 0) == wheatcrop);
    uint8_t bytes[MAX_IMAGE];
    int len = encode(s, bytes, sizeof bytes);
    View v;
    assert(len && decode(bytes, len, v) && validPlots(v.state));
    assert(v.state.plots[0].data == g.s.plots[0].data);
    assert(!decode(bytes, len - 1, v));
    bytes[len - 21] = 255;
    assert(!decode(bytes, len, v));
    puts("PASS: one actor receives ripe wheat/seed on competing harvest, retry gives nothing, seed replants "
         "once; crop and receipt survive snapshot.");
}
