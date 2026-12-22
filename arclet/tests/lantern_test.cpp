#include "coop/wire.h"
#include "domain/daylight.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++) {
        assert(s.join(i, 10 + i));
        auto &a = s.players[i];
        a.x = 20;
        a.y = 21;
        a.dy = -1;
        a.depth = IronCave;
    }
    auto &g = s.g;
    assert(set(g.s, 20, 20, IronCave, dirt));
    auto use = [&](unsigned i, Action op, unsigned arg = 0) {
        return s.cmd(i, s.players[i].ack + 1, op, arg);
    };
    s.players[1].items[Igoldlantern] = 1;
    assert(use(1, Place, Igoldlantern));
    assert(s.players[1].heldLamp == Lamp::Gold && !s.players[1].items[Igoldlantern]);
    assert(use(1, Use) && g.s.lamps.count == 1 && s.players[1].heldLamp == Lamp::None);
    g.s.depth = IronCave;
    assert(!canSpawnHostile(g.s, 33, 20) && canSpawnHostile(g.s, 34, 20));
    g.s.depth = GoldCave;
    assert(canSpawnHostile(g.s, 20, 20));
    assert(use(2, Use) && s.players[2].heldLamp == Lamp::Gold && g.s.lamps.count == 0);
    assert(use(0, Use) && s.players[0].heldLamp == Lamp::None);
    assert(!s.cmd(2, s.players[2].ack, Use));
    assert(g.tile(20, 20, IronCave) == dirt);
    // Other players' inventories, current level and light state remain distinct on resume.
    uint8_t bytes[MAX_IMAGE];
    View v;
    int n = encode(s, bytes, MAX_IMAGE);
    assert(n && decode(bytes, n, v) && v.players[2].heldLamp == Lamp::Gold &&
           !v.players[2].items[Igoldlantern]);
    bytes[n - 2] = 4;
    assert(!decode(bytes, n, v));
    s.leave(2);
    assert(s.join(3, 12) == false);
    assert(s.join(2, 12));
    assert(use(2, Place, Igoldlantern) && s.players[2].heldLamp == Lamp::None &&
           s.players[2].items[Igoldlantern] == 1);
    // Capacity/collision/overflow refuse without consuming or duplicating a carried lamp.
    g.start(94);
    g.s.heldLamp = Lamp::Iron;
    g.s.items[Iironlantern] = 65535;
    assert(!equipLamp(g, Lamp::Iron) && g.s.heldLamp == Lamp::Iron);
    g.s.items[Iironlantern] = 0;
    for (unsigned i = 0; i < LampLimit; i++)
        g.s.lamps.entries[g.s.lamps.count++] = {int16_t(i), 12, Surface, Lamp::Wood};
    assert(!placeOrTakeLamp(g, 1, 1) && g.s.heldLamp == Lamp::Iron && g.s.lamps.count == LampLimit);
    auto dup = g.s.lamps;
    dup.entries[1] = dup.entries[0];
    assert(!validLamps(dup));
    LightWindow w{-10, -10, 20, 12, {}};
    w.add(0, 0, carriedRadius(0));
    assert(w.sees(10, 10) && !w.sees(15, 10));
    w.add(0, 0, lampRadius(Lamp::Gold));
    assert(w.sees(17, 10) && !w.sees(18, 10));
    // Reachability: full old floor must not permanently block natural spawns below. A
    // different joined player still watching that floor keeps every creature there.
    for (unsigned mode = 0; mode < 3; ++mode) {
        Game a;
        a.start(256);
        a.s.depth = IronCave;
        a.s.x = 40;
        a.s.y = 40;
        a.s.turn = 23;
        for (int y = 36; y <= 44; y++)
            for (int x = 34; x <= 46; x++)
                assert(set(a.s, x, y, IronCave, dirt));
        auto &m = a.s.mobs;
        for (auto &u : m)
            u = {0, 0, Surface, Pig, 3};
        m[0] = {9, 9, Surface, Creeper, 20};
        m[0].kindClock = 17;
        int16_t px = 0, py = 0;
        uint8_t depth = Surface, hp = 10;
        decltype(a.s.armor) ar{};
        decltype(a.s.home) home{};
        fishing::Line line{};
        if (mode == 1)
            a.peers[1] = {&px, &py, &depth, &hp, &ar, &home, &line};
        if (mode == 2) {
            a.s.lamps.count = 1;
            a.s.lamps.entries[0] = {40, 40, IronCave, Lamp::Gold};
        }
        a.tick();
        assert(m[0].hp && m[0].depth == Surface && m[0].kind==Creeper && m[0].kindClock == 13);
        bool newSpawn = false;
        for (auto &u : m)
            if (u.depth == IronCave && u.hp)
                newSpawn = true;
        assert(newSpawn == (mode == 0));
    }
    puts("PASS active/placed authority, radius edges, layer separation, contested pickup, replay, reconnect, "
         "overflow and cap, portable window footprint.");
}
