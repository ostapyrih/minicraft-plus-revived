#pragma once
#include <stdint.h>
namespace play {
struct State;
struct Game;
enum Item : uint8_t;
constexpr unsigned MAX_PLOTS = 8;
struct Plot {
    uint8_t anchor = 0;
    uint16_t data = 0;
};
struct GrowingConditions {
    bool wet = false;
    // Bit layout NW,N,NE,W,E,SW,S,SE. moist and sameCrop are subsets of neighbors.
    uint8_t fields = 0, moist = 0, sameCrop = 0;
};
struct FarmChange {
    int data;
    bool dirt = false, changed = false;
};
struct FarmRandom {
    void *ctx;
    unsigned (*next)(void *, unsigned);
};
int fertilization(int data);
FarmChange plainFieldTick(int data, bool wet, FarmRandom);
FarmChange cropTick(int data, const GrowingConditions &, FarmRandom);
bool validPlots(const State &);
bool useFarmItem(Game &, Item, int x, int y);
bool harvestCrop(Game &, int x, int y);
void tickPlots(Game &);
const Plot *plotAt(const State &, int x, int y, int depth);
} // namespace play
