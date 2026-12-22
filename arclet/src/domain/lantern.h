#pragma once
#include "world.h"
#include "../generated/recipes.h"
namespace play {
struct State;
struct Game;
enum class Lamp : uint8_t { None, Wood, Iron, Gold };
constexpr unsigned LampLimit = 12;
struct PlacedLamp {
    int16_t x = 0, y = 0;
    uint8_t depth = 0;
    Lamp kind = Lamp::None;
};
struct Lamps {
    uint8_t count = 0;
    PlacedLamp entries[LampLimit]{};
};
// Viewport-based light sampling, expressed only in game tiles; SDK paints the result.
struct LightWindow {
    int left, top, w, h;
    uint32_t lit[16];
    void add(int sourceX, int sourceY, int gameRadius);
    bool sees(int col, int row) const;
};
bool validLamps(const Lamps &);
int lampAt(const Lamps &, int x, int y, int depth);
int lampRadius(Lamp);
int carriedRadius(int furnitureRadius);
bool litByLamp(int dx, int dy, Lamp);
bool placedLampsLight(const Lamps &, int x, int y, int depth);
Lamp itemLamp(Item);
Item lampItem(Lamp);
world::Tile lampTile(Lamp);
bool equipLamp(Game &, Lamp);
bool placeOrTakeLamp(Game &, int x, int y);
} // namespace play
