#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    for (unsigned i = 0; i < 4; i++) {
        assert(s.join(i, 70 + i));
        s.players[i].items[Iobsidianheart] = 5;
    }
    for (unsigned seat = 0; seat < 4; seat++)
        for (unsigned seq = 1; seq <= seat + 1; seq++) {
            assert(s.cmd(seat, seq, Place, Iobsidianheart));
            assert(!s.cmd(seat, seq, Place, Iobsidianheart));
            assert(s.players[seat].hearts == seq && s.players[seat].hp == 10 + seq * 5);
        }
    auto &top = s.players[3];
    assert(top.items[Iobsidianheart] == 1);
    // Session acknowledges a valid but ineffective action; the resource may not disappear.
    s.cmd(3, 5, Place, Iobsidianheart);
    assert(top.hearts == 4 && top.hp == 30 && top.items[Iobsidianheart] == 1);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, MAX_IMAGE);
    View v;
    assert(n && decode(bytes, n, v));
    for (unsigned i = 0; i < 4; i++)
        assert(v.players[i].hearts == i + 1 && v.players[i].hp == 15 + i * 5);
    bytes[23 + 7] = uint8_t(5 << 5 | 30);
    assert(!decode(bytes, n, v));
    s.leave(3);
    assert(s.join(3, 73));
    assert(top.hearts == 4 && top.hp == 30);
    top.apply(s.g.s);
    assert(protectPlayer(s.g, 99) && s.g.s.hp == 10 && s.g.s.hearts == 4);
    s.g.s.turn = 119;
    s.g.tick();
    assert(s.g.s.hp == 11);
    puts("PASS individual health ceilings, pickup use, cap/refusal, retry, resume, regen, wire validation.");
}
