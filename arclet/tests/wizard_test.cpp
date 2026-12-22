#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++)
        assert(s.join(i, 10 + i));
    auto &g = s.g;
    // The full 2000 HP UI fight is separate. This fixture isolates phase boundaries, shared last-hit
    // ordering, snapshot validation, receipt replay, and the absence of a second first-kill reward.
    for (unsigned hp : {1000u, 999u, 200u, 199u}) {
        auto &w = g.s.wizard;
        w = {};
        g.s.depth = Sky;
        g.s.x = 0;
        g.s.y = -6;
        enterSky(g);
        w.hp = hp;
        w.delay = 1;
        tickWizard(g);
        assert(w.tier == (hp < 200 ? 2 : hp < 1000 ? 1 : 0) && w.burst && w.sparks[0].life);
    }
    auto &w = g.s.wizard;
    w.sparks[0] = {128, -6 * 256 + 128, 0, 1, 3};
    g.s.hp = 1;
    tickWizard(g);
    assert(g.s.hp == 10 && g.s.depth == Surface && w.phase == WizardPhase::Active);
    for (auto &a : s.players) {
        a.x = 0;
        a.y = -6;
        a.depth = Sky;
        a.dx = 1;
        a.dy = 0;
    }
    w.x = 1;
    w.y = -6;
    w.hp = 1;
    w.hurt = 0;
    uint8_t bytes[MAX_IMAGE]{};
    int n = encode(s, bytes, sizeof bytes);
    View v;
    assert(n && decode(bytes, n, v) && v.state.wizard.hp == 1);
    auto truncated = n - 1;
    assert(!decode(bytes, truncated, v));
    assert(s.cmd(1, 1, Use) && s.g.s.wizard.phase == WizardPhase::Beaten);
    auto loot = s.players[1].items[Icloudore];
    assert(loot >= 5 && loot <= 10);
    assert(!s.cmd(1, 1, Use));
    assert(s.cmd(2, 1, Use) && !s.players[2].items[Icloudore] && s.players[1].items[Icloudore] == loot);
    s.leave(1);
    assert(s.join(1, 11));
    n = encode(s, bytes, sizeof bytes);
    assert(n && decode(bytes, n, v));
    assert(v.state.wizard.phase == WizardPhase::Beaten && v.players[v.map[1]].items[Icloudore] == loot);
    bytes[n - 2] = 99;
    assert(!decode(bytes, n, v));
    puts("PASS: half/tenth HP boundaries, sparks and death, no revived boss, contested last hit + retry + "
         "reconnect without duplicate ore.");
}
