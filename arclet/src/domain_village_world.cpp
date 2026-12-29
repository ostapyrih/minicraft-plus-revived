#include "domain/village_world.h"
#include "domain/initial_region.h"
#include "domain/initial_surface.h"

namespace world::village {
bool inReach(int x,int y) {
    // Village center 0..127, house center displaced up to 6, 5x5 structure.
    return x>=-8 && x<=135 && y>=-8 && y<=135;
}
const Plan *planFor(uint64_t seed,unsigned generator) {
    static Plan cached;static uint64_t key=0;static bool made=false;
    static unsigned last=0;
    if(made&&key==seed&&last==generator)return &cached;
    made=false;
    struct Context { uint64_t seed; unsigned generator; } config{seed,generator};
    LevelRandom rng(initial::layerSeed(seed,0));
    // generate() checks successive proposals against PREVIOUS houses but raw terrain otherwise.
    if(!generate(rng,&config,[](void *ctx,int x,int y,Tile &t){
        auto &c=*static_cast<Context*>(ctx);
        return initial::handheldRegion(c.seed,Surface,x,y,t,c.generator);
    },cached))return nullptr;
    key=seed;last=generator;made=true;return &cached;
}
}
