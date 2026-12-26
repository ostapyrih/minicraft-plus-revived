#include "coop/wire.h"
#include "domain/slime.h"
#include "domain/targets.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++)
        assert(s.join(i, 10 + i));
    for (auto &m : s.g.s.mobs)
        m = {};
    auto &g = s.g;
    for (int y = -2; y < 4; y++)
        assert(set(g.s, 0, y, Surface, grass));
    auto &m = g.s.mobs[0];
    m = {0, 3, Surface, Slime, 2};
    s.players[1].y = 1;
    s.players[3].x = 0;
    s.players[3].y = 3;
    s.players[3].depth = IronCave;
    int64_t d;
    assert(nearestJoined(g, m, d) == 0); // With no borrowed peers only g.s is visible between commands.
    auto tick = [&](int i) {
        auto &p = s.players[i];
        auto seq = p.ack + 1;
        assert(s.cmd(i, seq, Up));
        s.advance(4);
        return seq;
    };
    // Keep active inputs off the floor where the nearest idle target is standing.
    for (int n = 0; n < 4; n++)
        tick(3);
    assert(m.y == 2 && s.players[1].hp == 9 && s.players[0].hp == 10 && s.players[3].hp == 10);
    assert(!s.cmd(3, s.players[3].ack, Up) && s.players[1].hp == 9);
    auto h = m;
    s.players[1].depth = IronCave;
    s.players[0].depth = IronCave;
    s.players[2].depth = IronCave;
    tick(3);
    assert(m.y == h.y && m.kindClock == h.kindClock && m.slimeHeading == h.slimeHeading &&
           m.slimeWander == h.slimeWander);
    // Distant invisible slimes do not advance or consume the shared combat/drop RNG.
    Game a, b;
    a.start(256);
    b.start(256);
    for (auto &z : a.s.mobs)
        z = {};
    for (auto &z : b.s.mobs)
        z = {};
    a.s.mobs[0] = {100, 101, Surface, Slime, 2};
    b.s.mobs[0].hp = 0;
    for (int i=0;i<4;i++) { a.tick(); b.tick(); }
    assert(a.s.rng == b.s.rng && !a.s.mobs[0].kindClock);
    uint8_t bytes[MAX_IMAGE];
    View v;
    int len = encode(s, bytes, sizeof bytes);
    assert(len && decode(bytes, len, v) && v.state.mobs[0].slimeHeading == m.slimeHeading);
    for (int bad = 20; bad <= 83; bad += 63) {
        m.kindClock = bad;
        len = encode(s, bytes, sizeof bytes);
        assert(!decode(bytes, len, v));
    }
    m = h;
    m.slimeWander = 61;
    len = encode(s, bytes, sizeof bytes);
    assert(!decode(bytes, len, v));
    m = h;
    m.slimeHeading = 9;
    len = encode(s, bytes, sizeof bytes);
    assert(!decode(bytes, len, v));
    puts("PASS slime hop targeted stationary same-floor actor, replay, distant sleep/RNG isolation, "
         "in-flight persistence and malformed clocks.");
}
