#include "domain/initial_region.h"
#include "domain/natural_stairs.h"
#include "domain/expansion.h"

namespace world::initial {
namespace {
// This adapter never queries finished terrain. The atlas indexes parent down-stairs
// once per finite layer using the same single scratch region as the child.
bool rawParent(void *,const SurfaceSpec &spec,int level,int x,int y,Tile &out){
    if(level>1 || level< -3)return false;
    return handheldRegion(spec.worldSeed,level==1?int(Sky):-level,x,y,out);
}
bool expansionChunk(void*,int cx,int cy){return unsigned(cx)>=2 || unsigned(cy)>=2;}
}
bool handheldTile(uint64_t seed,int depth,int x,int y,Tile &out) {
    if(!validLayer(depth)||depth==KnightHall)return false;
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
    static stairs::Atlas atlas;
    SurfaceSpec spec;spec.worldSeed=seed;
    return atlas.read(spec,{nullptr,rawParent},level,jx,jy,raw,out);
}
}
