#pragma once
#include "../generated/recipes.h"
#include "../generated/world_types.h"
#include "level_random.h"

// Optional finite surface postprocessor. Never enabled on an existing generator.
namespace world::village {
constexpr uint8_t Version=3, Limit=8;
struct Stack {play::Item item; uint8_t count;};
struct Loot { Stack slots[8]{};uint8_t size=0; };
struct Marker {int16_t x=0,y=0; uint8_t sameTileOrdinal=0;};
struct Chest {Marker pos{};Loot initial{};};
struct House {int16_t x=0,y=0;bool twoDoors=false,ruinTwo=false;};
struct Plan {
    House houses[Limit]{}; Chest chests[Limit]{};
    uint8_t nHouse=0,nChest=0;
    // False means no overlay; untouched cells retain both original tile and metadata.
    bool tile(int x,int y,Tile &out)const;
};
using Base=bool (*)(void *,int,int,Tile &);
// Inputs are initial 128x128 canonical surface coordinates, not player edits or starter overlays.
// RNG is Level's own new Random(surfaceLayerSeed); successful calls advance it, even with no houses.
bool generate(LevelRandom &,void *ctx,Base,Plan &out);
Loot roll(LevelRandom &);

// Durably separate "untouched" from "empty/removed"; no unconditional refill on opening.
// World identity is the storage layer's immutable 16-byte namespace, never the generation seed.
struct WorldId {uint8_t bytes[16]{};};
class Claims {
    WorldId world_{}; Marker taken_[Limit]{};uint8_t count_=0;
public:
    explicit Claims(WorldId id):world_(id){}
    bool used(const Marker&)const;
    // Stage both the receipt and initial inventory. Commit these and target inventory atomically.
    // On failure discard the staged copy. Empty/removed chests KEEP the receipt.
    bool stage(const WorldId &,const Plan &,Marker, Loot &initial);
    static constexpr unsigned Bytes=4+16+1+Limit*5;
    bool encode(uint8_t *dst,unsigned len)const;
    // Reject malformed records and other worlds; on failure leave the receiver unchanged.
    bool decode(const uint8_t *src,unsigned len);
};
} // namespace world::village
