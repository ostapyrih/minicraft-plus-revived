#include "domain/initial_region.h"
#include "domain/initial_surface.h"
#include "domain/initial_caves.h"
#include "domain/initial_extremes.h"
struct MinicraftPlace {};
inline void *operator new(__SIZE_TYPE__,void *address,MinicraftPlace) noexcept{return address;}
namespace world::initial {
namespace {
union Bank {
    uint8_t scratch[5120];
    SurfaceRegion surface;
    CaveRegion caves;
    ExtremeRegion extremes;
    constexpr Bank():surface{}{}
};
static_assert(sizeof(Bank)<=10280,"one finite-map layer must fit the documented handheld budget");
}
static Bank bank;
static unsigned active=0;
uint8_t *saveScratch() {
    active=3;
    bank.scratch[0]=0;
    return bank.scratch;
}
bool handheldRegion(uint64_t seed,int depth,int x,int y,Tile &out,unsigned generator) {
    if(unsigned(x)>=128 || unsigned(y)>=128)return false;
    Cell c{};
    if(depth==Surface){
        if(active!=0){new(&bank.surface,MinicraftPlace{}) SurfaceRegion{}; active=0;}
        SurfaceSpec spec;spec.worldSeed=seed;
        spec.type=Type(preset(generator)%4);
        spec.theme=Theme(preset(generator)/4);
        if(!bank.surface.read(spec,x,y,c))return false;
    }else if(depth>=IronCave&&depth<=GemCave){
        if(active!=1){new(&bank.caves,MinicraftPlace{}) CaveRegion{};active=1;}
        CaveSpec spec;spec.worldSeed=seed;spec.level=int8_t(elevation(depth));
        if(!bank.caves.read(spec,x,y,c))return false;
    }else if(depth==Sky||depth==Dungeon){
        if(active!=2){new(&bank.extremes,MinicraftPlace{}) ExtremeRegion{};active=2;}
        ExtremeSpec spec;spec.worldSeed=seed;spec.level=int8_t(elevation(depth));
        if(!bank.extremes.read(spec,x,y,c))return false;
    }else return false;
    out=c.tile;return true;
}
}
