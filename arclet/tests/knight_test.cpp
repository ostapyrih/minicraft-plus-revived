#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session t;
    t.open(256);
    assert(t.join(0, 12) && t.join(1, 13));
    auto &g = t.g;
    g.s.wizard.phase = WizardPhase::Beaten;
    for (int i = 0; i < 2; ++i) {
        auto &a = t.players[i];
        a.depth = KnightHall;
        a.x = 1;
        a.y = 0;
        a.dx = -1;
        a.dy = 0;
    }
    assert(t.cmd(0, 1, Use) && g.s.knight.touches == 1);
    assert(t.cmd(1, 1, Use) && g.s.knight.touches == 2);
    assert(t.cmd(0, 2, Use) && g.s.knight.phase == KnightPhase::Active && g.s.knight.hp == 5000);
    t.leave(1);
    assert(g.s.knight.phase == KnightPhase::Active);
    auto &k = g.s.knight;
    k.hp = 2499;
    k.stance = Stance::Attack;
    k.change = 500;
    k.delay = 1;
    k.burst = 0;
    assert(t.cmd(0, 3, Left));
    t.advance(4);
    assert(k.burst && k.fire[0].life);
    uint8_t bytes[MAX_IMAGE];
    View v;
    int n = encode(t, bytes, MAX_IMAGE);
    assert(n && decode(bytes, n, v) && v.state.knight.fire[0].life == k.fire[0].life &&
           v.state.knight.burst == k.burst);
    bytes[n - 52 - MAX_MOBS] = 0;
    assert(!decode(bytes, n, v));
    n = encode(t, bytes, MAX_IMAGE);
    assert(!decode(bytes, n - 1, v));
    k.stance = Stance::Dash;
    k.dashCool = 0;
    k.delay = k.burst = 0;
    assert(t.cmd(0, 4, Left));
    t.advance(4);
    assert(k.dash);
    k.hp = 1;
    t.leave(0);
    assert(k.phase == KnightPhase::Statue && k.hp == 1 && !k.fire[0].life);
    assert(t.join(0, 12) && t.join(1, 13));
    // Both participants contest the same statue, then the same last hit and resend.
    for (int i = 0; i < 2; i++) {
        auto &a = t.players[i];
        a.x = k.x + 1;
        a.y = k.y;
        a.dx = -1;
        a.dy = 0;
        a.items[Igemsword] = 1;
    }
    assert(t.cmd(0, 5, Use) && t.cmd(1, 2, Use) && t.cmd(0, 6, Use) && k.phase == KnightPhase::Active);
    assert(t.cmd(0, 7, Use) && k.phase == KnightPhase::Beaten);
    assert(!t.cmd(0, 7, Use));
    assert(t.cmd(1, 3, Use) && !t.players[1].items[Iobsidianheart]);
    assert(t.players[0].items[Iobsidianheart] == 1 && t.players[0].items[Ishard] >= 15 &&
           t.players[0].items[Ishard] <= 25);
    t.leave(0);
    assert(t.join(0, 12) && t.players[0].items[Iobsidianheart] == 1);
    puts("PASS 3 shared taps, attack charge/fire, dash, snapshot/invalid payload, last occupied exit resets "
         "to injured statue, contested one-time death/reconnect.");
}
