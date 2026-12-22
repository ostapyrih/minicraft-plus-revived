#include "domain/expansion.h"
#include "domain/level_random.h"
#include "generated/dungeon_structures.h"
namespace world::expansion {
namespace {
int chunkOf(int i){return i>=0?i/64:-1-((-1-i)/64);}
// Compare the physical final writer. Chunks expand in (chunkX,chunkY) order;
// inside each chunk, the pinned Java phase loops (localX,localY).
bool before(int x,int y,int xx,int yy){
    int cx=chunkOf(x),cy=chunkOf(y),ccx=chunkOf(xx),ccy=chunkOf(yy);
    if(cx!=ccx)return cx<ccx;
    if(cy!=ccy)return cy<ccy;
    return x!=xx?x<xx:y<yy;
}
Tile patternAt(int dx,int dy){
    switch(ornateLavaPoolTiles[(dx+3)*7+dy+3]){
        case 'L':return lava;
        case 'W':return obsidianwall;
        case 'D':return obsidiandoor;
        default:return ornateobsidian;
    }
}
}
bool dungeon(uint64_t seed,int x,int y,Tile &out,Neighbors scope){
    auto allowed=[&](int a,int b){
        return !scope.inExpansion||scope.inExpansion(scope.context,chunkOf(a),chunkOf(b));
    };
    if(!allowed(x,y))return false;
    auto clock=[&](int a,int b){
        return scope.clock?scope.clock(scope.context,seed,a,b):featureClock(seed,-4,a,b);
    };
    Cell base{};
    sampleAtClock(seed,-4,x,y,clock(x,y),base);
    out=base.ornatePool?patternAt(0,0):base.tile;
    int lastX=x,lastY=y;
    for(int ax=x-3;ax<=x+3;++ax)for(int ay=y-3;ay<=y+3;++ay){
        // A later cursor's ordinary setTile overwrites every earlier pool at this cell.
        if(!before(lastX,lastY,ax,ay)||!allowed(ax,ay))continue;
        uint64_t t=clock(ax,ay);
        LevelRandom rng(t);if(rng.nextDouble()>=0.001)continue;
        Cell origin{};
        sampleAtClock(seed,-4,ax,ay,t,origin);
        if(origin.ornatePool){
            lastX=ax;lastY=ay;out=patternAt(x-ax,y-ay);
        }
    }
    return true;
}
}
