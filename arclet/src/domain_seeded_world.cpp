#include "domain/initial_region.h"
#include "domain/natural_stairs.h"
#include "domain/expansion.h"
#include "domain/village_world.h"

namespace world::initial {
namespace {
// This adapter never queries finished terrain. The atlas indexes parent down-stairs
// once per finite layer using the same single scratch region as the child.
bool rawParent(void *,const SurfaceSpec &spec,int level,int x,int y,Tile &out){
    if(level>1 || level< -3)return false;
    if(spec.generator==3 && level==0) {
        const auto *v=village::planFor(spec.worldSeed);
        if(!v)return false;
        if(v->tile(x,y,out))return true;
    }
    return handheldRegion(spec.worldSeed,level==1?int(Sky):-level,x,y,out);
}
bool expansionChunk(void*,int cx,int cy){return unsigned(cx)>=2 || unsigned(cy)>=2;}
}
bool handheldTile(uint64_t seed,int depth,int x,int y,Tile &out,unsigned generator) {
    if((generator!=2 && generator!=3)||!validLayer(depth)||depth==KnightHall)return false;
    const int jx=x+64,jy=y+64,level=elevation(depth);
    Tile raw=TILE_COUNT;
    if(unsigned(jx)<128 && unsigned(jy)<128) {
        if(!handheldRegion(seed,depth,jx,jy,raw))return false;
    } else {
        const auto ls=layerSeed(seed,level);
        if(depth==Dungeon) {
            if(!expansion::dungeon(ls,jx,jy,raw,{nullptr,expansionChunk,nullptr}))return false;
        }else{
            expansion::Cell next{};
            if(!expansion::sample(ls,level,jx,jy,next))return false;
            raw=next.tile;
        }
    }
    if(generator==3 && level==0 && village::inReach(jx,jy)) {
        const auto *plan=village::planFor(seed);
        if(!plan)return false;
        plan->tile(jx,jy,raw);
    }
    static stairs::Atlas atlas;
    SurfaceSpec spec;spec.worldSeed=seed;spec.generator=generator;
    stairs::Sources source{nullptr,rawParent};
    if(generator==3)source.covered=[](uint64_t s,int lv,int xx,int yy) {
        if(lv!=0||!village::inReach(xx,yy))return false;
        Tile t{};const auto *plan=village::planFor(s);return plan&&plan->tile(xx,yy,t);
    };
    return atlas.read(spec,source,level,jx,jy,raw,out);
}
}
