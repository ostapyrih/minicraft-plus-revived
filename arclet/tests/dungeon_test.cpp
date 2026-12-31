#include "collect_fixture.h"
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace play;
using namespace coop;
int main() {
    Game g;
    g.start(256);
    g.s.depth = GemCave;
    g.s.x = 9;
    g.s.y = 4;
    g.s.dx = 1;
    g.s.dy = 0;
    g.s.items[Igempickaxe] = 1;
    equipFixture(g.s,Igempickaxe);
    auto old = g.s;
    assert(!g.action() && g.notice == Notice::DungeonLocked && !g.s.wear[Igempickaxe]);
    // Natural stairs cannot bypass the lock flag if the post-boss entrance itself was not generated.
    assert(!g.takeStairs(stairsdown, 12, 4) && g.s.depth == GemCave);
    g.s.wizard.phase = WizardPhase::Beaten;
    for (int k = 0; k < 16 && g.tile(10, 4, GemCave) == obsidianwall; k++)
        g.action();
    collectFixture(g);
    assert(g.tile(10, 4, GemCave) == obsidian && g.s.items[Iobsidianbrick] == 1);
    assert(g.takeStairs(stairsdown, 12, 4) && g.s.depth == Dungeon && g.tile(12, 4, Dungeon) == stairsup);
    assert(g.tile(14, 4, Dungeon) == obsidiandoor && g.tile(14, 2, Dungeon) == obsidianwall);
    assert(!g.takeStairs(stairsdown, 12, 4));
    assert(g.takeStairs(stairsup, 12, 4) && g.s.depth == GemCave);
    assert(elevation(Dungeon) == -4 && connectedLayer(Sky, stairsup) == -1 && validLayer(KnightHall) && !validLayer(7));
    puts("PASS: locked before wizard, gate requires mining after victory, native layer -4 and return only, "
         "canonical 5x5 gate openings.");
}
