#pragma once
#include "armor.h"
#include "lantern.h"
#include <stdint.h>
namespace play {
struct Game;
struct Pack;
void claimOnDefeat(Game &, unsigned, Armor intact);
void collectAtFeet(Game &);
bool collectFrom(Game &, int x, int y);
} // namespace play
namespace play::recovery {
// One shared, bounded pool. Only occupied slots get encoded. Never discard inventory
// on a second death or an unrepresentable new grave. A location can be looted by any player.
constexpr unsigned Graves = 4, Entries = 32;
struct Position {
    int16_t x = 0, y = 0;
    uint8_t depth = 0;
};
struct Marker {
    Position at{};
    Armor armor{};
    bool open = false;
    Lamp held = Lamp::None;
};
struct Entry {
    uint16_t quantity = 0, wear = 0;
    uint8_t item = 0, grave = 0;
};
struct Ledger {
    Marker markers[Graves]{};
    Entry stacks[Entries]{};
};
enum class Transfer { Done, Partial, Empty, Full, Occupied, Invalid };
struct Bag {
    uint16_t *items = nullptr, *wear = nullptr;
    Armor *armor = nullptr;
    Lamp *held = nullptr;
    Pack *pack = nullptr;
};
bool valid(const Ledger &);
bool same(Position, Position);
Transfer drop(Ledger &, unsigned character, Position, Bag);
Transfer reclaim(Ledger &, unsigned grave, Position toucher, Bag);
} // namespace play::recovery
