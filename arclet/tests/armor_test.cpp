#include "coop/wire.h"
#include <cstdio>
#include <cassert>
using namespace coop;
int main() {
    Game g;
    g.start(256);
    int own = 2, st = 10;
    assert(equipArmor(g.s.armor, own, st, 1, false, false) && own == 1 && st == 1);
    assert(!equipArmor(g.s.armor, own, st, 3, false, false) && st == 1 && own == 1);
    assert(!protectPlayer(g, 1) && g.s.hp == 10 && g.s.armor.points == 29 && g.s.armor.buffer == 1);
    assert(!protectPlayer(g, 4) && g.s.hp == 10 &&
           g.s.armor.points == 29); // invulnerability absorbs repeated contact
    for (int i = 0; i < 32; i++)
        g.tick();
    assert(!protectPlayer(g, 1) && g.s.hp == 9 && g.s.armor.points == 28 && !g.s.armor.buffer);
    // Previous fractional damage must not move to next armour. Excess over the final point hits HP.
    g.s.armor = {3, 1, 3, 0};
    g.s.hp = 10;
    assert(!protectPlayer(g, 4) && g.s.hp == 6 && !g.s.armor.rank && !g.s.armor.buffer &&
           g.s.armor.invuln == 30);
    Session s;
    s.open(256);
    assert(s.join(0, 10) && s.join(1, 11));
    s.players[0].items[Igemarmor] = 1;
    s.players[1].items[Ileatherarmor] = 1;
    assert(s.cmd(1, 1, Place, Ileatherarmor) && s.cmd(0, 1, Place, Igemarmor));
    assert(!s.cmd(0, 1, Place, Igemarmor) && s.players[0].armor.points == 100 &&
           s.players[1].armor.points == 30);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, MAX_IMAGE);
    View v;
    assert(n && decode(bytes, n, v));
    assert(v.players[1].armor.rank == 1 && v.players[0].armor.rank == 5 && !v.players[0].items[Igemarmor]);
    auto prev = s.players[1].armor;
    s.leave(1);
    assert(s.join(1, 11) && s.players[1].armor.points == prev.points);
    bytes[n - 21] = 6;
    assert(!decode(bytes, n, v)); // unknown tier
    puts("PASS separate worn armour and stamina, reduced damage, overflow, expiry, retry, unknown tier and "
         "reconnect.");
}
