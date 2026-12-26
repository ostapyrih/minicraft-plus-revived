#include "domain/game.h"
namespace play {
SaplingChange tickSapling(unsigned age, bool occupied) {
    if (age < 110)
        return {true, treesapling, age + 1};
    return occupied ? SaplingChange{true, treesapling, age} : SaplingChange{true, tree, 0};
}
SaplingChange hurtSapling() { return {true, grass, 0}; }

bool saplingOccupied(Game &g, int x, int y, int depth) {
    for (unsigned i = 0; i < 4; i++) {
        const auto b = g.body(i);
        if (b.x && *b.depth == depth && *b.x == x && *b.y == y)
            return true;
    }
    for (const auto &m : g.s.mobs)
        if (m.hp && m.depth == depth && m.x == x && m.y == y)
            return true;
    const auto &w = g.s.wizard;
    if (depth == Sky && w.phase == WizardPhase::Active && w.x == x && w.y == y)
        return true;
    const auto &k = g.s.knight;
    return depth == KnightHall && k.phase != KnightPhase::Beaten && k.x == x && k.y == y;
}
bool plantSapling(Game &g, int x, int y) {
    auto &s = g.s;
    if (x < -32000 || x > 32000 || y < -32000 || y > 32000 || !s.items[Iacorn] ||
        g.tile(x, y, s.depth) != grass || saplingOccupied(g, x, y, s.depth))
        return false;
    for (auto &p : s.plots)
        if (!p.anchor) {
            if (!set(s, x, y, s.depth, treesapling))
                break;
            p = {uint8_t(findEdit(s, x, y, s.depth) + 1), 0};
            --s.items[Iacorn];
            g.notice = Notice::Planted;
            g.dirty = true;
            return true;
        }
    g.notice = Notice::WorldEditLimit;
    return false;
}
bool uprootSapling(Game &g, int x, int y) {
    auto &s = g.s;
    for (auto &p : s.plots)
        if (p.anchor) {
            auto &e = s.edits[p.anchor - 1];
            if (e.x != x || e.y != y || e.depth != s.depth || e.tile != treesapling)
                continue;
            auto z = hurtSapling();
            e.tile = z.tile;
            p = {};
            g.notice = Notice::Used;
            g.dirty = true;
            return z.handled;
        }
    return false;
}
} // namespace play
