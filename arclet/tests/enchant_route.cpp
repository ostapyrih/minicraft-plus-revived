#include "coop/wire.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
using namespace coop;
using namespace play;
int recipe(Item item) {
    for (int i = 0; i < NR; i++)
        if (recipes[i].out == item)
            return i;
    abort();
}
void file(const char *path, const Session &w) {
    uint8_t b[2 + KEEP_IMAGE]{};
    int n = encode(w, b + 2, KEEP_IMAGE);
    assert(n);
    b[0] = n;
    b[1] = n >> 8;
    auto *f = fopen(path, "wb");
    assert(f && fwrite(b, sizeof b, 1, f));
    fclose(f);
}
int main(int argc, char **argv) {
    assert(argc == 3);
    Session s;
    s.open(256);
    auto &g = s.g;
    if (!strcmp(argv[1], "seed")) {
        g.s.wizard.phase = WizardPhase::Beaten;
        g.s.knight.phase = KnightPhase::Beaten;
        g.s.knight.hp = 0;
        set(g.s, 10, 4, GemCave, obsidian);
        set(g.s, -1, 0, Surface, workbench);
        g.s.items[Iwood] = 5;
        g.s.items[Istring] = 2;
        g.s.items[Ilapis] = 15;
        g.s.items[Igem] = 10;
        g.s.items[Igold] = 10;
        g.s.items[Ishard] = 15;
        s.players[0].read(g.s);
        file(argv[2], s);
        printf("%d %d %d %d %d %d\n", recipe(Ienchanter), recipe(Iobsidianpoppet), int(Ienchanter),
               int(Iobsidianpoppet), NR, int(ITEM_COUNT));
        return 0;
    }
    uint8_t raw[2 + KEEP_IMAGE];
    auto *f = fopen(argv[2], "rb");
    assert(f && fread(raw, sizeof raw, 1, f));
    fclose(f);
    View v;
    assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
    auto &a = v.players[0];
    if (!strcmp(argv[1], "crafted")) {
        assert(a.items[Iobsidianpoppet] == 1 && !a.items[Ishard] && !a.items[Igold] && !a.items[Igem] &&
               !a.items[Ilapis] && !a.items[Iwood] && !a.items[Istring]);
        int i = findEdit(v.state, 0, 1, Surface);
        assert(i >= 0 && v.state.edits[i].tile == enchanterstation);
        assert(a.depth == Surface && v.state.knight.phase == KnightPhase::Beaten);
        return 0;
    }
    assert(a.depth == KnightHall && !a.items[Iobsidianpoppet] &&
           v.state.knight.phase == KnightPhase::Statue && v.state.knight.hp == KnightHealth &&
           v.state.knight.touches == 1);
}
