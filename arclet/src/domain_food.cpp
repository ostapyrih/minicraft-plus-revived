#include "domain/food.h"
namespace play {
MeatDrops meatDrops(Creature kind, Difficulty level) {
    unsigned low = level == Difficulty::Hard ? 0 : 1;
    unsigned high = level == Difficulty::Easy ? 3 : level == Difficulty::Normal ? 2 : (kind == Cow ? 1 : 2);
    return kind == Cow ? MeatDrops{low, high, Ileather, Irawbeef}
                       : MeatDrops{low, high, Irawpork, ITEM_COUNT};
}
void rollMobDrops(int x, int y, unsigned lo, unsigned hi, const Item *items, unsigned n, void *ctx,
                  unsigned (*roll)(void *, unsigned), DropBundle emit) {
    unsigned count = lo + roll(ctx, hi - lo + 1);
    for (unsigned i = 0; i < count; ++i)
        emit(ctx, x, y, items, n);
}
void collectAnimalLoot(State &s, const Mob &m, Difficulty level) {
    auto loot = meatDrops(Creature(m.kind), level);
    Item items[] = {loot.first, loot.second};
    rollMobDrops(
        m.x, m.y, loot.minimum, loot.maximum, items, loot.second == ITEM_COUNT ? 1 : 2, &s,
        [](void *p, unsigned n) { return random(*static_cast<State *>(p), n); },
        [](void *p, int, int, const Item *items, unsigned n) {
            auto &s = *static_cast<State *>(p);
            for (unsigned i = 0; i < n; ++i)
                give(s, items[i], 1);
        });
}
int nutrition(Item item) {
    switch (item) {
    case Igoldapple:return 10;
    case Ibakedpotato:
    case Irawfish:return 1;
    case Icookedfish:return 3;
    case Ibread: return 2;
    case Iapple:
    case Irawpork:
    case Irawbeef:
        return 1;
    case Icookedpork:
    case Isteak:
        return 3;
    default:
        return 0;
    }
}
} // namespace play
