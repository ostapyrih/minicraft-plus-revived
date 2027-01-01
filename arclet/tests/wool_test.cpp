#include "coop/wire.h"
#include "domain/husbandry.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    assert(s.join(0, 100) && s.join(1, 101));
    auto &g = s.g;
    g.s.mobs[0] = {0, 1, 0, Sheep, 8};
    for (int i = 0; i < 2; i++)
        s.players[i].items[Ishears] = 1;
    // From tile centre the 12-pixel interaction box ends three pixels short.
    assert(s.cmd(0, 1, Place, Ishears));
    assert(g.s.mobs[0].kind==Sheep && !s.players[0].wear[Ishears]);
    for(int i=0;i<2;++i)assert(s.cmd(i,i?1:2,Down,3));
    assert(s.cmd(0, 3, Place, Ishears));
    assert(s.cmd(1, 2, Place, Ishears));
    assert(g.s.mobs[0].kind == ClippedSheep && s.players[0].items[Iwhitewool] >= 1 &&
           !s.players[1].items[Iwhitewool]);
    assert(s.players[0].wear[Ishears] == 1 && !s.players[1].wear[Ishears] && !s.cmd(0, 3, Place, Ishears));
    uint8_t b[MAX_IMAGE];
    View v;
    int n = encode(s, b, MAX_IMAGE);
    assert(n && decode(b, n, v) && v.state.mobs[0].kind == ClippedSheep);
    int before = g.s.items[Iwhitewool];
    collectSheepLoot(g.s, g.s.mobs[0]);
    assert(before == g.s.items[Iwhitewool] && g.s.items[Irawbeef] >= 1);
    g.s.mobs[0] = {2, 1, 0, ClippedSheep, 8};
    assert(set(g.s, 2, 1, 0, grass));
    for (unsigned i = 0; i < 50000 && g.s.mobs[0].kind == ClippedSheep; i++) {
        g.s.turn = i;
        grazeSheep(g, g.s.mobs[0]);
    }
    assert(g.s.mobs[0].kind == Sheep && g.tile(2, 1, 0) == dirt);
    before = g.s.items[Iwhitewool];
    collectSheepLoot(g.s, g.s.mobs[0]);
    assert(g.s.items[Iwhitewool] > before);
    puts("PASS contested clipping, no duplicate wool/wear, persistent clipped state, grazing, and "
         "independent unclipped loot.");
}
