#pragma once
#include "initial_surface.h"
namespace world::initial {
struct CaveSpec {
    uint64_t worldSeed=0;
    uint8_t generator=2;
    int8_t level=-1; // Java elevation -1, -2 or -3, not Arclet's wire depth ID
    int16_t originChunkX=0,originChunkY=0;
};
// ONE active cave depth, not three. May share storage with the finite surface cache
// when integrated by the runtime. Three bits/cell; never serialized.
class CaveRegion {
    uint8_t low_[128*128/4]{},high_[128*128/8]{};
    CaveSpec key_{};
    uint64_t layerSeed_=0;
    uint8_t generated_=0;
    bool valid_=false;
    int index(int,int) const;
    uint8_t code(int,int) const;
    void put(int,int,uint8_t);
    bool select(const CaveSpec &);
    void generateChunk(int,int);
public:
    // The full initial region is finalized only after every chunk's ore spill into
    // earlier chunks. Prewarm one chunk at a time; true => all chunks ready.
    bool warm(const CaveSpec &);
    bool read(const CaveSpec &,int x,int y,Cell &out);
};
static_assert(sizeof(CaveRegion)<=6184);
}
