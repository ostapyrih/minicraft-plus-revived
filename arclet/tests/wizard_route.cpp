// Plan ordinary controller commands from a new map with endgame equipment. No tile, HP, spawn or clock edits.
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace play;
using namespace coop;
Game g;
const char *namesKey[] = {"", "LEFT", "RIGHT", "UP", "DOWN", "A"};
int keys = 0, deaths = 0, bursts = 0, sparks = 0;
void input(int k) {
    ++keys;
    if (keys > 3000) {
        fprintf(stderr, "unreachable state x=%d y=%d depth=%d hp=%d boss=%d,%d hp=%u delay=%u burst=%u\n",
                g.s.x, g.s.y, g.s.depth, g.s.hp, g.s.wizard.x, g.s.wizard.y, g.s.wizard.hp, g.s.wizard.delay,
                g.s.wizard.burst);
        std::exit(5);
    }
    if (k == 5)
        g.action();
    else
        g.move((k == 2) - (k == 1), (k == 4) - (k == 3));
    if (g.notice == Notice::Respawned)
        ++deaths;
    bursts += g.s.wizard.burst > 0;
    for (const auto &p : g.s.wizard.sparks)
        sparks += p.life > 0;
    puts(namesKey[k]);
}
int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    uint8_t bytes[2 + MAX_IMAGE]{};
    if (!strcmp(argv[1], "verify")) {
        FILE *f = fopen(argv[2], "rb");
        if (!f)
            return 3;
        int n = fread(bytes, 1, sizeof bytes, f);
        fclose(f);
        View v{};
        int len = bytes[0] + 256 * bytes[1];
        assert(n >= len + 2 && decode(bytes + 2, len, v));
        assert(v.state.wizard.phase == WizardPhase::Beaten && v.players[0].items[Icloudore] >= 5 &&
               v.players[0].items[Icloudore] <= 10);
        return 0;
    }
    g.start(256);
    g.s.items[Igempickaxe] = 1;
    g.s.items[Igemsword] = 3;
    Session room;
    room.open(g.s.seed);
    room.g.s = g.s;
    room.players[0].read(g.s);
    int n = encode(room, bytes + 2, MAX_IMAGE);
    bytes[0] = n & 255;
    bytes[1] = n >> 8;
    auto f = fopen(argv[2], "wb");
    assert(f && fwrite(bytes, sizeof bytes, 1, f) == 1);
    fclose(f);
    auto toward = [&](int k) {
        int dx = (k == 2) - (k == 1), dy = (k == 4) - (k == 3);
        if (g.s.dx != dx || g.s.dy != dy)
            input(k);
        else if (g.mob(g.s.x + dx, g.s.y + dy))
            input(5);
        else
            input(k);
    };
    bool damaged = false;
    while (g.s.wizard.phase != WizardPhase::Beaten) {
        if (g.s.depth == Surface) {
            if (g.s.x != 0) {
                toward(g.s.x > 0 ? 1 : 2);
                continue;
            }
            if (g.s.y > -4) {
                toward(3);
                continue;
            }
            if (g.s.dy != -1) {
                input(3);
                continue;
            }
            if (g.s.y == -4 && g.tile(0, -5, Surface) != hardrock) {
                toward(3);
                continue;
            }
            input(5);
            continue;
        }
        assert(g.s.depth == Sky);
        auto &w = g.s.wizard;
        if (w.hp < WizardHealth)
            damaged = true;
        int dx = w.x - g.s.x, dy = w.y - g.s.y;
        if (abs(dx) + abs(dy) == 1) {
            if (g.s.dx == dx && g.s.dy == dy)
                input(w.hurt ? (dx ? (dx > 0 ? 2 : 1) : (dy > 0 ? 4 : 3)) : 5);
            else
                toward(dx ? (dx > 0 ? 2 : 1) : (dy > 0 ? 4 : 3));
        } else if (dx)
            toward(dx > 0 ? 2 : 1);
        else if (dy)
            toward(dy > 0 ? 4 : 3);
        else
            input(2);
    }
    assert(damaged && bursts && sparks);
    fprintf(stderr,
            "PASS %d commands, %d active burst samples, %d spark samples; one full %u HP encounter, %u cloud "
            "ore.\n",
            keys, bursts, sparks, WizardHealth, g.s.items[Icloudore]);
}
