#include "domain/zombie.h"
namespace play {
ZombieLoot zombieDrops(Difficulty difficulty, RandomDraw rng) {
    const unsigned cloth = (difficulty == Difficulty::Easy ? 2u : 1u) +
                           rng.next(rng.ctx, difficulty == Difficulty::Hard ? 2u : 3u);
    const bool iron = rng.next(rng.ctx, 60) == 2;
    constexpr Item colors[] = {Igreenclothes, Iredclothes, Iblueclothes};
    const Item clothing = rng.next(rng.ctx, 40) == 19 ? colors[rng.next(rng.ctx, 3)] : ITEM_COUNT;
    const bool potato = rng.next(rng.ctx, 100) < 4;
    return {cloth, iron, clothing, potato};
}
void collectZombieLoot(State &s) {
    const auto loot =
        zombieDrops(Difficulty::Normal,
                    {&s, [](void *ctx, unsigned n) { return random(*static_cast<State *>(ctx), n); }});
    give(s, Icloth, loot.cloth);
    if (loot.iron)
        give(s, Iiron, 1);
    if (loot.clothes != ITEM_COUNT)
        give(s, loot.clothes, 1);
    if (loot.potato)
        give(s, Ipotato, 1);
}
} // namespace play
