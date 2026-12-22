#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
static Game g;
void menu(unsigned index, unsigned count, bool bag) {
    puts("B");
    if (bag)
        puts("RIGHT");
    for (unsigned i = 0; i < (index <= count / 2 ? index : count - index); ++i)
        puts(index <= count / 2 ? "DOWN" : "UP");
    puts("A");
    puts("B");
}
void bag(Item i) {
    assert(g.useItem(i));
    menu(i, ITEM_COUNT, true);
}
void floor(Game &v) {
    v.start(256);
    for (auto &m : v.s.mobs)
        m = {};
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x)
            assert(set(v.s, x, y, 0, x || y == -2 || y == 2 ? rock : grass));
    assert(set(v.s, 1, 0, 0, ovenstation));
    assert(set(v.s, 2, 1, 0, water));
    v.s.items[Iwoodhoe] = 1;
    v.s.hunger = 0;
    v.s.dy = 1;
    v.s.mobs[0] = {0, 1, Surface, Zombie, 1};
}
// Search the seed of the fixture, never award a potato or change RNG after the initial snapshot.
void seed(Game &v) {
    for (unsigned n = 1; n < 10000; ++n) {
        floor(v);
        v.s.rng = n;
        auto saved = v.s;
        if (v.action() && v.s.items[Ipotato] && v.s.items[Icloth] && v.s.items[Iblueclothes]) {
            v.s = saved;
            return;
        }
    }
    assert(false);
}
int main(int argc, char **argv) {
    assert(argc == 3);
    uint8_t raw[KEEP_IMAGE + 2]{};
    auto mode = argv[1];
    if (!strcmp(mode, "verify") || !strcmp(mode, "roomdone")) {
        auto *f = fopen(argv[2], "rb");
        assert(f && fread(raw, sizeof raw, 1, f));
        fclose(f);
        View v;
        assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
        auto &a = v.players[0];
        if (!strcmp(mode, "roomdone")) {
            assert(v.players[1].items[Ipotato] == 1 && v.players[1].items[Iblueclothes] == 1 &&
                   v.players[1].items[Icloth] >= 1);
            for (unsigned i = 0; i < 4; i++)
                if (i != 1)
                    assert(!v.players[i].items[Ipotato] && !v.players[i].items[Iblueclothes] &&
                           !v.players[i].items[Icloth]);
        } else {
            assert(a.items[Ipotato] >= 1 && !a.items[Ibakedpotato] && a.items[Iblueclothes] == 1 &&
                   a.items[Icloth] >= 1 && a.hunger == 1);
            int i = findEdit(v.state, 0, 1, Surface);
            assert(i >= 0 && v.state.edits[i].tile == farmland);
        }
        return 0;
    }
    seed(g);
    Session s;
    s.open(256);
    s.g.s = g.s;
    s.players[0].read(g.s);
    int n = encode(s, raw + 2, KEEP_IMAGE);
    assert(n);
    raw[0] = n;
    raw[1] = n >> 8;
    auto *f = fopen(argv[2], "wb");
    assert(f && fwrite(raw, sizeof raw, 1, f));
    fclose(f);
    if (!strcmp(mode, "room"))
        return 0;
    assert(!strcmp(mode, "plan"));
    puts("A");
    assert(g.action() && g.s.items[Ipotato] == 1);
    bag(Iwoodhoe);
    bag(Ipotato);
    // Harvest early: returns the very same tuber without seeds. Replant for full yield.
    puts("A");
    assert(g.action() && g.s.items[Ipotato] == 1);
    bag(Ipotato);
    unsigned steps = 0;
    while (((plotAt(g.s, 0, 1, Surface)->data >> 3) & 7) != 7) {
        ++steps;
        assert(steps < 4000);
        g.move(0, -1);
        puts("UP");
    }
    g.move(0, 1);
    puts("DOWN");
    assert(g.s.y == 0 && g.s.dy == 1);
    puts("A");
    assert(g.action() && g.s.items[Ipotato] >= 2);
    for (int i = 0; i < NR; i++)
        if (recipes[i].out == Ibakedpotato) {
            assert(g.make(i));
            menu(i, NR, false);
            break;
        }
    if ((g.s.turn + 1) % 32 == 0) {
        g.move(0, -1);
        puts("UP");
    }
    bag(Ibakedpotato);
    assert(g.s.hunger == 1);
    fprintf(stderr,
            "Zombie dropped crop stock and clothing; replanted early tuber, %u growth turns, harvested, "
            "baked and ate +1.\n",
            steps);
}
