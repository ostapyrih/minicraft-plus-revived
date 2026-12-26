#include "domain/game.h"
#include "domain/daylight.h"
#include <cassert>
#include <cstdio>
using namespace play;
int main() {
    Game g;
    g.start(256);
    for (unsigned t = 0; t < TurnsPerDay; t++) {
        g.s.turn = t;
        assert(!canSpawnHostile(g.s, 0, 0));
    }
    g.s.turn = 2 * TurnsPerDay - 1;
    assert(canSpawnHostile(g.s, 0, 0));
    assert(g.tile(0, 1, Surface) == grass);
    g.s.items[Itorch] = 1;
    // Placing a torch does not advance the clock.
    assert(g.useItem(Itorch));
    assert(!canSpawnHostile(g.s, 3, 4));
    assert(canSpawnHostile(g.s, 4, 4));
    g.s.depth = IronCave;
    assert(canSpawnHostile(g.s, 3, 4));
    g.s.depth = Surface;
    g.s.turn++;
    assert(!canSpawnHostile(g.s, 4, 4));
    puts("PASS entire first day protected, following night hostile, real torch 7x7 square, different floor "
         "unaffected, next dawn safe.");
}
