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
    uint8_t bytes[2 + KEEP_IMAGE]{};
    if (!strcmp(argv[1], "verify") || !strcmp(argv[1],"verifyDungeon")) {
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
        if (!strcmp(argv[1],"verifyDungeon")) assert(v.players[0].depth==Dungeon && v.players[0].items[Iobsidianbrick]);
        return 0;
    }
    g.start(256);
    g.s.items[Igempickaxe] = 1;
    g.s.items[Igemsword] = 3;
    Session room;
    room.open(g.s.seed);
    room.g.s = g.s;
    room.players[0].read(g.s);
    int n = encode(room, bytes + 2, KEEP_IMAGE);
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
    if (!strcmp(argv[1],"dungeon")) {
        auto walk=[&](int k, int x, int y) {
            for(int i=0;i<60 && (g.s.x!=x || g.s.y!=y);i++)toward(k);
            if(g.s.x!=x || g.s.y!=y)fprintf(stderr,"walk fail target=(%d,%d) actual=(%d,%d) d=%u mob=%p hp=%u turn=%u\n",x,y,g.s.x,g.s.y,g.s.depth,(void*)g.mob(x,y),g.s.hp,g.s.turn);
            assert(g.s.x==x && g.s.y==y);
        };
        walk(1,0,-6);
        walk(4,0,-5);
        // Turn towards the stair by stepping onto it and then choose a passable neighboring square.
        // Standing and facing the blocking wall won't trigger the "underfoot" use rule.
        while(g.s.depth==Sky) {
            if(g.s.x==0 && g.s.y==-5 && g.s.dy!=-1) input(3);
            else { input(5); if(g.s.depth==Sky && g.s.x==0 && g.s.y==-6 && !world::pass(g.tile(g.s.x+g.s.dx,g.s.y+g.s.dy,Sky),false)) input(4); }
        }
        assert(g.s.depth==Surface);
        walk(4,0,0);walk(2,1,0);input(5);assert(g.s.depth==IronCave);
        walk(2,5,0);input(5);assert(g.s.depth==GoldCave);
        walk(4,6,3);input(5);assert(g.s.depth==GemCave);
        walk(2,9,4);input(2);
        while(g.tile(10,4,GemCave)==obsidianwall)input(5);
        walk(2,11,4);input(5);assert(g.s.depth==Dungeon && g.s.items[Iobsidianbrick]);
        // Use the source prefab's east door and come back inside the Dungeon gate.
        walk(2,13,4);input(2);input(5);assert(g.tile(14,4,Dungeon)==openobsidiandoor);
        walk(2,14,4);
        fprintf(stderr,"PASS %d commands total: sky -> root -> three caverns -> mined obsidian lock -> dungeon gate opened.\n",keys);
    }
}
