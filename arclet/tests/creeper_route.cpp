#include "coop/wire.h"
#include "domain/creeper.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
int main(int argc, char **v) {
    assert(argc == 3);
    uint8_t raw[KEEP_IMAGE + 2]{};
    Session s;
    s.open(256);
    if (!strcmp(v[1], "seed")) {
        auto &g = s.g;
        int x = 11, y = 11;
        g.s.x = x;
        g.s.y = y;
        g.s.turn = 2;
        for (auto &m : g.s.mobs)
            m = {};
        for (int j = -2; j <= 2; j++)
            for (int i = -2; i <= 2; i++)
                assert(set(g.s, x + i, y + j, Surface, grass));
        assert(set(g.s, x, y - 1, Surface, wallplank));
        g.s.mobs[0] = {int16_t(x + 1), int16_t(y), Surface, Creeper, 20};
        s.players[0].read(g.s);
        int n = encode(s, raw + 2, KEEP_IMAGE);
        assert(n);
        raw[0] = n;
        raw[1] = n >> 8;
        auto *f = fopen(v[2], "wb");
        assert(f && fwrite(raw, sizeof raw, 1, f));
        fclose(f);
        return 0;
    }
    auto *f = fopen(v[2], "rb");
    assert(f && fread(raw, sizeof raw, 1, f));
    fclose(f);
    View a;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], a));
    auto &m = a.state.mobs[0];
    auto &p = a.players[0];
    if (!strcmp(v[1], "lit")) {
        assert(m.hp == 20 && m.kind == Creeper && m.kindClock == 57 && p.hp == 9);
        return 0;
    }
    assert(!strcmp(v[1], "burst"));
    assert(m.hp == 0 && p.hp == 7 && p.items[Igunpowder] == 0);
    assert(a.state.edits[findEdit(a.state, 12, 12, Surface)].tile == hole);
    assert(a.state.edits[findEdit(a.state, 11, 10, Surface)].tile == wallplank);
}
