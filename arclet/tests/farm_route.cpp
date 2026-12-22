#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace coop;
Game g;
int held = 0;
void menu(int n, int width, bool bag) {
    puts("B");
    if (bag)
        puts("RIGHT");
    if (n <= width / 2)
        for (int i = 0; i < n; ++i)
            puts("DOWN");
    else
        for (int i = 0; i < width - n; ++i)
            puts("UP");
    puts("A");
    puts("B");
}
void make(Item i) {
    for (int k = 0; k < NR; k++)
        if (recipes[k].out == i) {
            assert(g.make(k));
            menu(k, NR, false);
            return;
        }
    assert(false);
}
void use(Item i) {
    assert(g.useItem(i));
    menu(i, ITEM_COUNT, true);
}
void move(int d) {
    puts(d < 0 ? "UP" : "DOWN");
    g.move(0, d);
}
int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    uint8_t bytes[2 + KEEP_IMAGE]{};
    if (!strcmp(argv[1], "verify")) {
        auto *f = fopen(argv[2], "rb");
        assert(f);
        int n = fread(bytes, 1, sizeof bytes, f);
        fclose(f);
        View v{};
        int len = bytes[0] + 256 * bytes[1];
        assert(n >= len + 2 && decode(bytes + 2, len, v));
        assert(v.players[0].items[Ibread] == 0 && v.players[0].hunger == 2 &&
               v.players[0].items[Iwheatseeds] > 0 && v.players[0].wear[Iwoodhoe] > 0);
        return 0;
    }
    g.start(0x100);
    // Explicit isolated midgame fixture: player gets exactly 5 wood, workbench, oven; water beside a
    // walled 3-square field. No hoes, seeds, wheat, bread, crop growth, or hunger injected.
    g.s.items[Iwood] = 5;
    for (int x = -1; x <= 1; x++)
        for (int y = -2; y <= 2; y++)
            set(g.s, x, y, 0, x && y || y == 2 || y == -2 ? rock : grass);
    set(g.s, -1, 0, 0, workbench);
    set(g.s, 1, 0, 0, ovenstation);
    set(g.s, 2, 1, 0, water);
    Session room;
    room.open(g.s.seed);
    room.g.s = g.s;
    room.players[0].read(g.s);
    int n = encode(room, bytes + 2, KEEP_IMAGE);
    bytes[0] = n & 255;
    bytes[1] = n >> 8;
    auto *f = fopen(argv[2], "wb");
    assert(f && fwrite(bytes, sizeof bytes, 1, f) == 1);
    fclose(f);
    make(Iwoodhoe);
    use(Iwoodhoe);
    assert(g.s.items[Iwheatseeds]);
    int harvests = 0, steps = 0;
    while (g.s.items[Iwheat] < 4 || harvests < 2) {
        assert(++harvests < 5);
        use(Iwheatseeds);
        move(-1);
        while (true) {
            auto *p = plotAt(g.s, 0, 1, Surface);
            assert(p);
            if (((p->data >> 3) & 7) == 7)
                break;
            assert(++steps < 2000);
            move(-1);
        }
        move(1);
        assert(g.s.x == 0 && g.s.y == 0);
        // Slaying an incidental mob on the crop is a normal in-game action.
        for (int i = 0; i < 20 && g.mob(0, 1); ++i) {
            puts("A");
            g.action();
        }
        puts("A");
        assert(g.action());
        assert(g.tile(0, 1, 0) == farmland);
    }
    make(Ibread);
    // Accumulate true hunger through ordinary steps if maturation was especially quick.
    while (g.s.hunger) {
        move(-1);
    }
    if ((g.s.turn + 1) % 32 == 0)
        move(-1);
    use(Ibread);
    assert(g.s.hunger == 2);
    fprintf(stderr,
            "PASS %d growth actions, %d ripe harvest(s): used original grass seed drop, replant, oven bread, "
            "hunger +2.\n",
            steps, harvests);
}
