#pragma once
#include "initial_surface.h"
#include "level_random.h"
namespace world::initial {
struct ExtremeSpec{
    uint64_t worldSeed=0;uint8_t generator=2;int8_t level=1; // +1 Sky or -4 Dungeon
    int16_t originChunkX=0,originChunkY=0;
};
// Reproduces a fresh Java process, without depending on which world happened to
// be opened beforehand. One active raw layer; no game state is serialized here.
class ExtremeRegion{
    uint8_t low_[128*128/4]{},high_[128*128/8]{};
    ExtremeSpec key_{};LevelRandom rng_{0};uint64_t noiseSeed_=0;
    uint8_t made_=0;bool valid_=false;
    int index(int,int) const;
    uint8_t code(int,int) const;
    void put(int,int,uint8_t);
    bool select(const ExtremeSpec &);
    void skyChunk(int,int);
    void dungeonChunk(int,int);
public:
    bool warm(const ExtremeSpec &);
    bool read(const ExtremeSpec &,int x,int y,Cell &out);
};
static_assert(sizeof(ExtremeRegion)<=6192);
}
