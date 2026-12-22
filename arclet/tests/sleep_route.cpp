#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
int main(int argc, char **argv) {
    assert(argc == 3);
    uint8_t raw[KEEP_IMAGE + 2]{};
    Session s;
    s.open(256);
    auto &g = s.g;
    bool room = !strcmp(argv[1], "room");
    if (room || !strcmp(argv[1], "seed")) {
        for (auto &m : g.s.mobs)
            m = {};
        g.s.x = room ? 0 : 3;
        g.s.y = room ? 0 : 2;
        g.s.turn = room ? 225 : 221;
        int x = g.s.x, y = g.s.y;
        set(g.s, x, y, Surface, grass);
        set(g.s, x, y + 1, Surface, room ? whitebedtile : grass);
        if (!room) {
            set(g.s, x - 1, y, Surface, loomstation);
            g.s.items[Iwood] = 5;
            g.s.items[Iwhitewool] = 3;
        }
        s.players[0].read(g.s);
        int n = encode(s, raw + 2, KEEP_IMAGE);
        assert(n);
        raw[0] = n;
        raw[1] = n >> 8;
        auto *f = fopen(argv[2], "wb");
        assert(f && fwrite(raw, sizeof(raw), 1, f));
        fclose(f);
        for (int i = 0; i < NR; i++)
            if (recipes[i].out == Iwhitebed)
                printf("%d %d %d %d\n", i, Iwhitebed, NR, ITEM_COUNT);
        return 0;
    }
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(raw, sizeof(raw), 1, f));
    fclose(f);
    View v;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
    auto &a = v.players[0];
    auto &st = v.state;
    assert(!st.bedVotes);
    if (!strcmp(argv[1], "roomdone")) {
        assert(st.turn == 405);
        for (auto &p : v.players)
            assert(p.home.set && !p.home.x && !p.home.y && p.ack > 0);
        return 0;
    }
    assert(!a.items[Iwood] && !a.items[Iwhitewool] && !a.items[Iwhitebed] && a.x == 3 && a.y == 2);
    int slot = findEdit(st, 3, 3, Surface);
    assert(slot >= 0 && st.edits[slot].tile == whitebedtile);
    if (!strcmp(argv[1], "early")) {
        assert(st.turn == 223 && !a.home.set);
        return 0;
    }
    assert(st.turn == 405 && a.home.set && a.home.x == 3 && a.home.y == 2 && a.hp == 10);
}
