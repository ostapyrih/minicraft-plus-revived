#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    s.join(0, 100);
    s.join(1, 101);
    auto &g = s.g;
    g.s.wizard.phase = WizardPhase::Beaten;
    g.s.knight.phase = KnightPhase::Beaten;
    g.s.knight.hp = 0;
    for (int i = 0; i < 2; ++i) {
        auto &a = s.players[i];
        a.items[Iobsidianpoppet] = 1;
        a.stamina = 10;
        a.depth = KnightHall;
        a.x = 1;
        a.y = 1;
    }
    // Attempt on a different floor is acknowledged, but costs no item and creates nothing.
    s.players[0].depth = Surface;
    assert(s.cmd(0, 1, Place, Iobsidianpoppet));
    assert(s.players[0].items[Iobsidianpoppet] == 1 && g.s.knight.phase == KnightPhase::Beaten);
    s.players[0].depth = KnightHall;
    s.players[0].stamina = 0;
    assert(s.cmd(0, 2, Place, Iobsidianpoppet) && s.players[0].items[Iobsidianpoppet] == 1);
    s.players[0].stamina = 10;
    assert(s.cmd(0, 3, Place, Iobsidianpoppet) && !s.players[0].items[Iobsidianpoppet]);
    assert(!s.cmd(0, 3, Place, Iobsidianpoppet));
    assert(s.cmd(1, 1, Place, Iobsidianpoppet) && s.players[1].items[Iobsidianpoppet] == 1 &&
           s.players[1].stamina == 10);
    assert(g.s.knight.phase == KnightPhase::Statue && g.s.knight.hp == KnightHealth && !g.s.knight.touches);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, MAX_IMAGE);
    View v;
    assert(n && decode(bytes, n, v));
    assert(v.state.knight.phase == KnightPhase::Statue && !v.players[0].items[Iobsidianpoppet] &&
           v.players[1].items[Iobsidianpoppet] == 1);
    puts("PASS shared boss resummon, spent poppet and competing refusal, stale retry, stamina, floor and "
         "snapshot.");
}
