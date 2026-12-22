#include "coop/wire.h"
#include "domain/slime.h"
#include <cstdio>
#include <cstring>
#include <cassert>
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
        for (int y = 0; y < 4; y++)
            set(g.s, 0, y, Surface, grass);
        set(g.s, 0, -1, Surface, wallplank);
        g.s.mobs[0] = {0, int16_t(room ? 3 : 2), Surface, Slime,
                       6}; // Deliberately retain pre-port HP for an existing enemy.
        s.players[0].read(g.s);
        int n = encode(s, raw + 2, KEEP_IMAGE);
        assert(n);
        raw[0] = n;
        raw[1] = n >> 8;
        auto *f = fopen(argv[2], "wb");
        assert(f && fwrite(raw, sizeof raw, 1, f));
        fclose(f);
        return 0;
    }
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(raw, sizeof raw, 1, f));
    fclose(f);
    View v;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
    auto &m = v.state.mobs[0];
    auto &p = v.players[0];
    assert(m.kind == Slime && m.hp == 6);
    if (!strcmp(argv[1], "flight")) {
        assert(isLeaping(m) && m.y == 1 && p.hp == 10);
        return 0;
    }
    if (!strcmp(argv[1], "hit")) {
        assert(m.y == 1 && p.hp == 9 && p.armor.invuln);
        return 0;
    }
    assert(!strcmp(argv[1], "roomhit"));
    assert(v.players[1].y == 1 && v.players[1].ack == 1 && v.players[1].hp == 9 && m.y == 2);
    for (int i = 0; i < 4; i++)
        if (i != 1)
            assert(v.players[i].hp == 10 && v.players[i].ack >= 1);
}
