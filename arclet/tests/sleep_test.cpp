#include "coop/wire.h"
#include "domain/daylight.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    // Solo boundaries: too early, first-night dusk, a normal early-morning window.
    Game g;
    g.start(256);
    g.s.x = 3;
    g.s.y = 4;
    g.s.dy = 1;
    set(g.s, 3, 4, Surface, grass);
    set(g.s, 3, 5, Surface, whitebedtile);
    g.s.turn = 40320;
    assert(!g.action() && !g.s.home.set && g.s.turn == 40320);
    const auto oldRng = g.s.rng;
    g.s.turn = 40500;
    assert(g.action() && g.s.turn == 72900 && g.s.rng == oldRng && g.s.home.set && g.s.home.x == 3 &&
           g.s.home.y == 4);
    assert(!g.action() && g.s.turn == 72900);
    g.s.turn = 64800;
    assert(g.action() && g.s.turn == 72900);
    g.s.x = g.s.y = 99;
    g.s.depth = IronCave;
    g.s.hp = 1;
    assert(protectPlayer(g, 5));
    assert(g.s.depth == Surface && g.s.x == 3 && g.s.y == 4);
    set(g.s, 3, 4, Surface, wallplank);
    g.s.hp = 1;
    assert(protectPlayer(g, 1));
    assert(g.s.x != 3 || g.s.y != 4);
    // Four stable actor identities independently consent. Duplicate packets cannot toggle or fast-forward.
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++) {
        assert(s.join(i, 100 + i));
        s.players[i].x = i * 2;
    }
    for (int i = 0; i < 4; i++) {
        set(s.g.s, 2 * i, 0, Surface, grass);
        set(s.g.s, 2 * i, 1, Surface, whitebedtile);
    }
    s.g.s.turn = 40500;
    auto vote = [&](unsigned i) { return s.cmd(i, s.players[s.seatMap[i]].ack + 1, Use); };
    assert(vote(0) && s.g.s.bedVotes == 1);
    assert(!s.cmd(0, 1, Use) && s.g.s.bedVotes == 1);
    assert(vote(1) && vote(2) && s.g.s.bedVotes == 7 && s.g.s.turn == 40500);
    assert(vote(2) && s.g.s.bedVotes == 3);
    s.leave(1);
    assert(!s.g.s.bedVotes && s.g.s.turn == 40500);
    assert(s.join(1, 101) && !s.g.s.bedVotes);
    assert(vote(0) && vote(1) && vote(2));
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, sizeof(bytes));
    View v;
    assert(n && decode(bytes, n, v) && v.state.bedVotes == 7);
    assert(vote(3) && !s.g.s.bedVotes && s.g.s.turn == 72900);
    assert(!s.cmd(3, s.players[3].ack, Use) && s.g.s.turn == 72900);
    for (int i = 0; i < 4; i++)
        assert(s.players[i].home.set && s.players[i].home.x == 2 * i && !s.players[i].home.y);
    // Compose an incoming skeleton arrow against a NON-ACTING guest. They must respawn at their own stored
    // tile.
    s.players[2].x = 16;
    s.players[2].y = 8;
    s.players[2].hp = 1;
    s.players[2].armor = {};
    set(s.g.s, 16, 8, Surface, grass);
    s.g.s.enemyShots[0] = {16 * 16 + 1, 8 * 16 + 8, 1, 0, Surface, 1, ShotLife};
    assert(s.cmd(3, s.players[3].ack + 1, Right));
    s.advance(4);
    assert(s.players[2].x == 4 && s.players[2].y == 0 &&
           s.players[2].hp == 10);
    n = encode(s, bytes, sizeof(bytes));
    assert(n && decode(bytes, n, v) && v.players[2].home.x == 4);
    s.players[2].home.x = 32760;
    n = encode(s, bytes, sizeof(bytes));
    assert(n && !decode(bytes, n, v));
    s.players[2].home.x = 4;
    s.leave(1);
    s.g.s.bedVotes = 2;
    n = encode(s, bytes, sizeof(bytes));
    assert(n && !decode(bytes, n, v));
    puts("PASS bed eligibility, solo dusk->dawn, withheld/duplicate/canceled votes, leave/rejoin reset, "
         "four-player dawn, individual surface respawn and fallback, invalid wire.");
}
