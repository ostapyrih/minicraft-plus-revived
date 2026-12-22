#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace coop;
Game g;
int inputs = 0, deaths = 0, broken = 0, tapped = 0, fired = 0;
void ctl(int dx, int dy) {
    puts(dx > 0 ? "RIGHT" : dx < 0 ? "LEFT" : dy > 0 ? "DOWN" : dy < 0 ? "UP" : "A");
    if (dx || dy)
        g.move(dx, dy);
    else
        g.action();
    if (++inputs > 10000) {
        fprintf(stderr, "timeout xyz=%d,%d,%u target=%d,%d hp=%u turn=%u\n", g.s.x, g.s.y, g.s.depth,
                g.s.knight.x, g.s.knight.y, g.s.knight.hp, g.s.turn);
        abort();
    }
}
void walk(int dx, int dy, int n) {
    for (int q = 0; q < 100 && n > 0; q++) {
        if (g.mob(g.s.x + dx, g.s.y + dy)) {
            if (g.s.dx != dx || g.s.dy != dy)
                ctl(dx, dy);
            else
                ctl(0, 0);
        } else {
            int x = g.s.x, y = g.s.y;
            ctl(dx, dy);
            n -= (x != g.s.x || y != g.s.y);
        }
    }
    assert(n == 0);
}
void comeBack() {
    assert(g.s.depth == Surface);
    walk(1, 0, 1);
    ctl(0, 0);
    assert(g.s.depth == IronCave);
    walk(1, 0, 3);
    ctl(0, 0);
    assert(g.s.depth == GoldCave);
    walk(0, 1, 3);
    ctl(0, 0);
    assert(g.s.depth == GemCave);
    walk(1, 0, 5);
    ctl(0, 0);
    assert(g.s.depth == Dungeon);
}
void enter() {
    assert(g.s.depth == Dungeon);
    walk(0, -1, 1);
    if (g.tile(12, 2, Dungeon) == obsidiandoor)
        ctl(0, 0);
    walk(0, -1, 1);
    ctl(0, 0);
    assert(g.s.depth == KnightHall);
}
int main(int argc, char **argv) {
    assert(argc == 3);
    uint8_t raw[2 + KEEP_IMAGE]{};
    if (!strcmp(argv[1], "verify")) {
        auto *f = fopen(argv[2], "rb");
        assert(f && fread(raw, sizeof raw, 1, f));
        fclose(f);
        View v{};
        assert(decode(raw + 2, raw[0] + 256 * raw[1], v));
        assert(v.state.knight.phase == KnightPhase::Beaten && v.players[0].items[Iobsidianheart] == 1 &&
               v.players[0].items[Ishard] >= 15 && v.players[0].items[Ishard] <= 25);
        return 0;
    }
    g.start(256);
    // Post-Wizard dungeon arrival, previous lock already mined. Assign only gear; full boss health.
    g.s.wizard.phase = WizardPhase::Beaten;
    g.s.items[Igemsword] = 16;
    set(g.s, 10, 4, GemCave, obsidian);
    g.s.depth = Dungeon;
    g.s.x = 12;
    g.s.y = 4;
    Session room;
    room.open(256);
    room.g.s = g.s;
    room.players[0].read(g.s);
    int n = encode(room, raw + 2, KEEP_IMAGE);
    raw[0] = n & 255;
    raw[1] = n >> 8;
    auto *f = fopen(argv[2], "wb");
    assert(f && fwrite(raw, sizeof raw, 1, f));
    fclose(f);
    enter();
    while (g.s.knight.phase != KnightPhase::Beaten) {
        if (g.s.depth != KnightHall) {
            ++deaths;
            comeBack();
            enter();
        }
        auto &k = g.s.knight;
        int dx = k.x - g.s.x, dy = k.y - g.s.y;
        for (auto &p : k.fire)
            if (p.life)
                ++fired;
        if (k.hp <= 2500)
            ++broken;
        if (abs(dx) + abs(dy) == 1) {
            if (g.s.dx == dx && g.s.dy == dy && !k.hurt) {
                if (k.phase == KnightPhase::Statue)
                    ++tapped;
                ctl(0, 0);
            } else
                ctl(dx, dy);
        } else if (dx)
            ctl(dx > 0 ? 1 : -1, 0);
        else if (dy)
            ctl(0, dy > 0 ? 1 : -1);
        else
            ctl(0, 1);
    }
    fprintf(stderr,
            "5000 HP -> beaten, %d controls, %d returns from respawn, %d taps, %d broken-armour samples, %d "
            "fire samples, %u shards and one heart.\n",
            inputs, deaths, tapped, broken, fired, g.s.items[Ishard]);
    assert(tapped >= 3 && broken && g.s.items[Iobsidianheart] == 1);
}
