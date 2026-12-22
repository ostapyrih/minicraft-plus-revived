// Deliberate midgame test arrangement. The real UI must kill, cook, eat, save and reopen.
#include "coop/wire.h"
#include "domain/food.h"
#include <cstdio>
#include <cstring>
using namespace play;
using namespace coop;
int main(int argc, char **argv) {
    if (argc != 4)
        return 2;
    bool cow = !strcmp(argv[3], "cow");
    auto cooked = cow ? Isteak : Icookedpork;
    uint8_t bytes[2 + KEEP_IMAGE]{};
    if (!strcmp(argv[1], "seed")) {
        Session s;
        s.open(0x100);
        s.g.s.hunger = 3;
        s.g.s.items[Icoal] = 1;
        s.g.s.mobs[0] = {0, 1, 0, uint8_t(cow ? Cow : Pig), 1};
        set(s.g.s, 1, 0, 0, ovenstation);
        s.players[0].read(s.g.s);
        int n = encode(s, bytes + 2, KEEP_IMAGE);
        bytes[0] = n & 255;
        bytes[1] = n >> 8;
        FILE *f = fopen(argv[2], "wb");
        if (!f)
            return 3;
        bool ok = fwrite(bytes, sizeof bytes, 1, f) == 1;
        fclose(f);
        if (!ok)
            return 4;
        for (int i = 0; i < NR; i++)
            if (recipes[i].out == cooked) {
                printf("%d %d %d %d\n", i, NR, int(cooked), int(ITEM_COUNT));
                return 0;
            }
        return 5;
    }
    FILE *f = fopen(argv[2], "rb");
    if (!f)
        return 3;
    bool ok = fread(bytes, sizeof bytes, 1, f) == 1;
    fclose(f);
    View v;
    if (!ok || !decode(bytes + 2, bytes[0] + 256 * bytes[1], v))
        return 4;
    auto &a = v.players[0];
    auto raw = cow ? Irawbeef : Irawpork;
    return a.hunger == 6 && !a.items[cooked] && !a.items[Icoal] && a.items[raw] <= 1 &&
                   (!cow || a.items[Ileather] == a.items[raw] + 1) && v.state.mobs[0].hp == 0
               ? 0
               : 1;
}
