#pragma once
#include "../generated/world_types.h"

namespace world::initial {
// The initial finite map is NOT the biome-based lazy expansion generator.
constexpr int ChunkSide = 64;
enum class Type { Island, Box, Mountain, Irregular };
enum class Theme { Normal, Forest, Desert, Plain, Hell };
struct Cell { Tile tile; uint8_t data; };
struct SurfaceChunk {
    // Lossless five-bit internal palette: 8 non-flowers and 12 flower variants.
    // Not serialized; preserve tile and metadata without a Java noise array / cell objects.
    void setTheme(Theme) {}
    uint8_t low[ChunkSide*ChunkSide/2]{},high[ChunkSide*ChunkSide/8]{};
    uint8_t code(int index) const;
    void put(int index,uint8_t code);
    Cell at(int x,int y) const; // chunk-local coordinates 0..63
};
struct PriorChunks {
    void *state = nullptr;
    // Query only already-generated neighboring chunks at global coordinates.
    // Unknowns must not be interpreted as rock or stairs.
    Tile (*tile)(void *,int,int) = nullptr;
};
// Same per-layer seed produced by World.initWorld's descending Java Random.nextLong() loop.
uint64_t layerSeed(uint64_t worldSeed,int level);
// One call is one complete LevelGen.generateTopChunk mutation of the given 64x64 chunk.
// Unmade neighbor reads use the Java manager's empty value; this matters for stairs at borders.
void surface(SurfaceChunk &out,uint64_t levelSeed,int chunkX,int chunkY,
             Type type,Theme theme,PriorChunks prior = {});
// Bounded 128x128 (desktop default) initial surface. The canonical x-major generation
// order is independent of viewport traversal. Outside this square callers use expansion.
// This is a regenerable cache, NEVER part of a save or a message.
struct SurfaceSpec {
    uint64_t worldSeed=0;
    uint8_t generator=2; // unsupported IDs explicitly return false; never silently upgrade a map.
    Type type=Type::Island; Theme theme=Theme::Normal;
    int16_t originChunkX=0,originChunkY=0;
};
// The handheld query returns only Tile. Each world contains one liquid,
// so all eight possible tile kinds fit into three bit planes.
struct TileChunk {
    uint8_t bits[3][ChunkSide*ChunkSide/8]{};
    bool hell=false;
    void setTheme(Theme t) { hell=t==Theme::Hell; }
    uint8_t code(int index) const;
    void put(int index,uint8_t code);
    Cell at(int x,int y) const;
};
template<class Chunk> class Region {
    Chunk chunks_[4];
    SurfaceSpec key_{};
    uint64_t levelSeed_=0;
    uint8_t made_=0;
    bool valid_=false;
    static Tile prior(void *,int,int);
public:
    bool read(const SurfaceSpec &,int x,int y,Cell &out);
};
using SurfaceRegion=Region<SurfaceChunk>;
using TileRegion=Region<TileChunk>;
static_assert(sizeof(TileRegion)<=6200);
static_assert(sizeof(SurfaceChunk)==2560);
static_assert(sizeof(SurfaceRegion)<=10280);
} // namespace world::initial
