#include "coop/wire.h"
#include "domain/daylight.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
using namespace coop;
int main(int argc, char **v) {
    assert(argc >= 3);
    uint8_t raw[KEEP_IMAGE + 2]{};
    Session s;
    s.open(256);
    auto &g = s.g;
    Lamp k = argc >= 4 ? Lamp(atoi(v[3])) : Lamp::Wood;
    Item item = lampItem(k);
    if (!strcmp(v[1], "seed") || !strcmp(v[1], "room")) {
        bool room = !strcmp(v[1], "room");
        if (room) {
            g.s.turn = 650;
            g.s.lamps.count = 1;
            g.s.lamps.entries[0] = {0, 1, Surface, Lamp::Gold};
        } else {
            g.s.x = 11;
            g.s.y = 11;
            g.s.depth = IronCave;
            g.s.turn = 2;
            for (int y = 7; y <= 15; y++)
                for (int x = 5; x <= 18; x++)
                    assert(set(g.s, x, y, IronCave, dirt));
            set(g.s, 10, 11, IronCave, k == Lamp::Wood ? workbench : anvilstation);
            g.s.items[Iwood] = 8;
            g.s.items[Iiron] = 8;
            g.s.items[Igold] = 10;
            g.s.items[Islime] = 5;
            g.s.items[Iglass] = 4;
        }
        s.players[0].read(g.s);
        int n = encode(s, raw + 2, KEEP_IMAGE);
        assert(n);
        raw[0] = n;
        raw[1] = n >> 8;
        auto *f = fopen(v[2], "wb");
        assert(f && fwrite(raw, sizeof raw, 1, f));
        fclose(f);
        for (unsigned i = 0; i < NR; i++)
            if (recipes[i].out == item)
                printf("%u %u %u %u\n", i, unsigned(item), unsigned(NR), unsigned(ITEM_COUNT));
        return 0;
    }
    auto *f = fopen(v[2], "rb");
    assert(f && fread(raw, sizeof raw, 1, f));
    fclose(f);
    View a;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], a));
    if (!strcmp(v[1], "roomdone")) {
        assert(a.state.lamps.count == 0);
        for (int i = 0; i < 4; i++) {
            assert(a.players[i].heldLamp == Lamp::None);
            assert(a.players[i].ack >= 1 && a.players[i].items[Igoldlantern] == (i == 1));
        }
        return 0;
    }
    auto &p = a.players[0];
    assert(p.items[Islime] == (k == Lamp::Wood ? 1 : 0) && p.items[Iglass] == (k == Lamp::Wood ? 1 : 0));
    if (!strcmp(v[1], "held")) {
        assert(p.heldLamp == k && !a.state.lamps.count && !p.items[item]);
        return 0;
    }
    if (!strcmp(v[1], "placed")) {
        assert(p.heldLamp == Lamp::None && a.state.lamps.count == 1 && a.state.lamps.entries[0].kind == k);
        return 0;
    }
    assert(!strcmp(v[1], "stowed") && p.heldLamp == Lamp::None && a.state.lamps.count == 0 &&
           p.items[item] == 1);
}
