#pragma once
#include "random_draw.h"
#include <stdint.h>
#include "../generated/world_types.h"
namespace play {
struct State;
struct Game;
enum Item : uint8_t;
constexpr unsigned MAX_PLOTS = 84;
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

int fertilization(int data);
FarmChange plainFieldTick(int data, bool wet, RandomDraw);
FarmChange cropTick(int data, const GrowingConditions &, RandomDraw);
constexpr bool isCrop(world::Tile t) { return t == world::wheatcrop || t == world::potatocrop; }
// Raw drops/score event of CropTile.harvest, before collection or game mode modifiers.
struct CropYield { unsigned seeds, produce, baseScore, soil; };
CropYield cropYield(bool seeded, unsigned data, bool player, RandomDraw rng);
constexpr bool hasPlot(world::Tile t) { return t == world::farmland || isCrop(t) || t == world::treesapling || t==world::cactustile || t==world::tnttile || t==world::blastcentertile; }
struct SaplingChange { bool handled; world::Tile tile; unsigned age; };
SaplingChange tickSapling(unsigned age, bool occupied);
SaplingChange hurtSapling();
bool plantSapling(Game &, int x, int y);
bool uprootSapling(Game &, int x, int y);
bool saplingOccupied(Game &, int x, int y, int depth);
bool validPlots(const State &);
bool useFarmItem(Game &, Item, int x, int y);
bool harvestCrop(Game &, int x, int y);
int sampledTile(int playerPixel, unsigned draw);
void tickPlotAt(Game &,int x,int y,int depth);
void tickPlots(Game &);
bool waterGround(Game &,int x,int y);
bool plantCharge(Game &,int x,int y);
bool ignite(Game &,int x,int y);
void tickCharges(Game &,unsigned floors);
int blastDamage(int dx,int dy);
const Plot *plotAt(const State &, int x, int y, int depth);
} // namespace play
