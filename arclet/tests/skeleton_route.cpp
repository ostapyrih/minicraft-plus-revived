#include "coop/wire.h"
#include "domain/skeleton.h"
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
    if (!strcmp(argv[1], "seed")) {
        for (auto &m : g.s.mobs)
            m = {};
        for (int y = 0; y <= 3; y++)
            set(g.s, 0, y, Surface, grass);
        set(g.s, 0, -1, Surface, wallplank);
        g.s.mobs[0] = {0, 2, Surface, Skeleton, 12, 0, 0, 0, 1};
        s.players[0].read(g.s);
        int n = encode(s, raw + 2, KEEP_IMAGE);
        assert(n);
        raw[0] = n;
        raw[1] = n >> 8;
        auto *f = fopen(argv[2], "wb");
        assert(f && fwrite(raw, sizeof(raw), 1, f));
        fclose(f);
        return 0;
    }
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(raw, sizeof(raw), 1, f));
    fclose(f);
    View v;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
    auto &p = v.players[0];
    auto &m = v.state.mobs[0];
    assert(m.kind == Skeleton && m.hp == 12);
    if (!strcmp(argv[1], "flight")) {
        auto &a = v.state.enemyShots[0];
        assert(p.hp == 10 && m.kindClock == 80 && a.life == ShotLife && a.y == 40 && a.dy == -1);
        return 0;
    }
    assert(p.hp >= 8 && p.hp <= 9 && p.armor.invuln > 0 && !v.state.enemyShots[0].life);
    if (!strcmp(argv[1], "nearby")) {
        for (int i = 1; i < 4; i++)
            assert(v.players[i].hp == 10 && v.players[i].ack > 0);
        assert(p.ack == 1);
    }
}
