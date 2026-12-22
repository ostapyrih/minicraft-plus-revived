#include "coop/wire.h"
#include "domain/chests.h"
#include "domain/construction.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    assert(s.join(0, 200) && s.join(1, 201));
    auto &g = s.g;
    for (auto &m : g.s.mobs)
        m = {};
    auto &a = s.players[0];
    auto &b = s.players[1];
    a.items[Iwooddoor] = a.items[Iplank] = a.items[Iwoodfence] = a.items[Iplankwall] = 1;
    b.items[Igemaxe] = 1;
    auto front = [&] { return g.tile(0, 1, Surface); };
    auto cmd = [&](unsigned ix, Action op, int arg = 0) { return s.cmd(ix, s.players[ix].ack + 1, op, arg); };
    assert(cmd(0, Place, Iplankwall) && cmd(0, Place, Iwooddoor) && cmd(0, Place, Iplank) &&
           front() == grass && g.s.count == 0);
    b.y = 1;
    assert(cmd(0, Place, Iwoodfence) && a.items[Iwoodfence] && g.s.count == 0);
    b.y = 0;
    assert(cmd(0, Place, Iwoodfence) && !a.items[Iwoodfence] && front() == fence);
    unsigned records = g.s.count;
    assert(cmd(1, Place, Igemaxe) && b.items[Iwoodfence] == 1 && front() == grass);
    assert(!s.cmd(1, b.ack, Place, Igemaxe) && b.items[Iwoodfence] == 1 && b.wear[Igemaxe] == 1);
    // Replacing, dismantling and changing substrate must not allocate any more slots at this coordinate.
    for (Tile base : {dirt, grass, sand, rawobsidian, obsidian, ornateobsidian, floorplank}) {
        assert(set(g.s, 0, 1, Surface, base));
        b.stamina = 10;
        assert(cmd(1, Place, Iwoodfence) && front() == fence);
        assert(cmd(1, Place, Igemaxe) && front() == base && b.items[Iwoodfence] == 1 && g.s.count == records);
    }
    assert(cmd(0, Place, Iwooddoor) && !a.items[Iwooddoor] && front() == door);
    assert(cmd(0, Use) && front() == opendoor);
    b.y = 1;
    assert(cmd(0, Use) && front() == opendoor);
    b.y = 0;
    assert(cmd(0, Use) && front() == door);
    for (auto t : {door, opendoor, wallplank, fence}) {
        assert(set(g.s, 1, 0, Surface, t));
        b.dx = 1;
        b.dy = 0;
        b.stamina = 10;
        auto wear = b.wear[Igemaxe];
        assert(cmd(1, Place, Igemaxe) && g.tile(1, 0, Surface) == t && b.wear[Igemaxe] == wear);
    }
    b.dx = 0;
    b.dy = 1;
    b.items[Iwooddoor] = 65535;
    b.stamina = 10;
    auto wear = b.wear[Igemaxe];
    assert(cmd(1, Place, Igemaxe) && front() == door && b.wear[Igemaxe] == wear && b.stamina == 10);
    b.items[Iwooddoor] = 0;
    // Layered fences do not move existing slot/plot/chest anchors.
    assert(placeChest(g, 3, 3));
    auto anchor = g.s.chests[0].anchor;
    int n0 = g.s.count;
    while (g.s.count < MAX_EDITS - 1)
        assert(set(g.s, 50 + g.s.count, 50, Surface, grass));
    a.x = 1;
    a.y = 0;
    a.dx = 0;
    a.dy = 1;
    a.items[Iwoodfence] = 1;
    assert(g.tile(1, 1, Surface) == grass && cmd(0, Place, Iwoodfence) && g.s.count == MAX_EDITS - 1 &&
           a.items[Iwoodfence] == 1);
    assert(set(g.s, 500, 50, Surface, grass));
    assert(cmd(0, Place, Iwoodfence) && g.s.count == MAX_EDITS && a.items[Iwoodfence] == 1);
    assert(g.s.chests[0].anchor == anchor && n0 < MAX_EDITS);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, sizeof bytes);
    View v;
    assert(n && decode(bytes, n, v));
    assert(valid(v.state) && v.state.count == MAX_EDITS && v.state.chests[0].anchor == anchor);
    Session next;
    next.open(256);
    next.g.s = v.state;
    next.players[0] = v.players[1];
    assert(next.join(0, 450));
    assert(next.cmd(0, b.ack + 1, Place, Igemaxe) && next.g.tile(0, 1, Surface) == floorplank &&
           next.players[0].items[Iwooddoor] == 1);
    puts("PASS wood construction: prerequisites, safe occupied doorway, exact restored fence bases, no extra "
         "allocations on rebuild, no legacy/duplicate loot, bounded near-full/full map and cold codec.");
}
