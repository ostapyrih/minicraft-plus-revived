#include "domain/construction.h"
#include "domain/game.h"
#include <cstdio>
using namespace play;
int main() {
    int op, a, b, c;
    Tile shapes[] = {door, floorplank, wallplank, fence};
    while (scanf("%d%d%d%d", &op, &a, &b, &c) == 4) {
        if (op == 7) {
            Tile cells[] = {hole, water,       cloud,    floorplank,     grass,     dirt,
                            sand, rawobsidian, obsidian, ornateobsidian, asheddirt, lava,
                            rock, wallplank,   door,     fence};
            Item items[] = {Iplank, Iplankwall, Iwooddoor, Iwoodfence};
            Game g;
            g.start(256);
            set(g.s, 0, 1, Surface, cells[b]);
            auto item = items[a];
            g.s.items[item] = 2;
            bool ok = g.useItem(item);
            int remaining = g.s.items[item];
            auto result = g.tile(0, 1, Surface);
            int k = 0;
            while (k < 16 && cells[k] != result)
                ++k;
            int substrate = -1;
            if (ok && result == fence) {
                g.s.items[Igemaxe] = 1;
                if (!g.useItem(Igemaxe))
                    return 1;
                auto back = g.tile(0, 1, Surface);
                substrate = 0;
                while (substrate < 16 && cells[substrate] != back)
                    ++substrate;
            }
            printf("%d %d %d %d\n", ok, k, remaining, substrate);
        } else if (op == 0) {
            bool ok = hurtDoor(b, a);
            printf("%d %d\n", ok, a);
        } else if (op == 1) {
            bool ok = rules::recover(a);
            printf("%d %d\n", ok, a);
        } else if (op == 2) {
            auto z = strikeWoodWall(a, b, c);
            printf("%d %d %d %d\n", z.data, z.broken, z.minDrop, z.maxDrop);
        } else {
            Tile t = shapes[op - 3];
            if (t == door && a)
                t = opendoor;
            printf("%d\n", pass(t, b));
        }
    }
}
