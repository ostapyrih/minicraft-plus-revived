#include "coop/wire.h"
#include "domain/chests.h"
#include "domain/village_world.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
int main() {
    // Disclosed mid-game fixture: a placed gold lamp, a carried wood lamp, a single acorn,
    // a known naturally generated chest containing one book. All subsequent edits are public commands.
    const uint64_t seed = 0x8000000100000707ULL;
    Session room;
    room.open(uint32_t(seed));
    assert(room.g.startSeeded(seed, 3));
    assert(room.join(0, 77));
    auto &g = room.g;
    auto &owner = room.players[0];
    owner.x = 3;
    owner.y = 1;
    owner.dx = 0;
    owner.dy = 1;
    g.s.lamps.count = 1;
    g.s.lamps.entries[0] = {12, 13, IronCave, Lamp::Gold};
    owner.heldLamp = Lamp::Wood;
    owner.items[Iacorn] = 1;
    auto doIt = [&](Action a, unsigned i = 0) { assert(room.cmd(0, owner.ack + 1, a, i)); };
    doIt(Withdraw, Ibook);
    assert(owner.items[Ibook] == 1 && g.tile(3, 2, Surface) != chesttile);
    doIt(Left);
    doIt(Left);
    assert(owner.x == 1 && owner.y == 1 && g.tile(0, 1, Surface) == grass);
    uint8_t bytes[MAX_IMAGE];
    View v;
    int n = encode(room, bytes, MAX_IMAGE);
    assert(n && bytes[0] == VILLAGE_IMAGE && bytes[1] == 3 && decode(bytes, n, v));
    doIt(Place, Iacorn);
    int ix = findEdit(g.s, 0, 1, Surface);
    assert(ix >= 0 && g.s.edits[ix].tile == treesapling);
    n = encode(room, bytes, MAX_IMAGE);
    assert(n && bytes[0] == SAPLING_IMAGE && bytes[1] == 3 && decode(bytes, n, v));
    assert(v.state.fullSeed() == seed && v.players[0].heldLamp == Lamp::Wood && v.state.lamps.count == 1 &&
           v.state.lamps.entries[0].kind == Lamp::Gold && v.players[0].items[Ibook] == 1 &&
           v.players[0].items[Iacorn] == 0);
    assert(!memcmp(&g.s.villages, &v.state.villages, sizeof g.s.villages));
    Game loaded;
    loaded.s = v.state;
    v.players[0].apply(loaded.s);
    assert(loaded.tile(3, 2, Surface) != chesttile && loaded.tile(0, 1, Surface) == treesapling);
    assert(plotAt(loaded.s, 0, 1, Surface)->data == 1);
    // Neither old format can smuggle an unknown sprout; a truncated ledger also fails closed.
    bytes[0] = VILLAGE_IMAGE;
    assert(!decode(bytes, n, v));
    bytes[0] = BASE_IMAGE;
    assert(!decode(bytes, n, v));
    bytes[0] = SAPLING_IMAGE;
    assert(!decode(bytes, n - 1, v));
    puts("PASS v3 canonical body25 -> body26 sapling; natural book ledger + awarded inventory, carried + "
         "placed lights and age survive.");
}
