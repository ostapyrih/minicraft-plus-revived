#include "domain/initial_surface.h"
#include <cstdio>
#include <cstdlib>
#include <cinttypes>
using namespace world;
using namespace world::initial;
int main() {
    int64_t seed;int ox,oy,ty,th; SurfaceRegion r; TileRegion compact;
    while(std::scanf("%" SCNd64 "%d%d%d%d",&seed,&ox,&oy,&ty,&th)==5) {
        SurfaceSpec spec{uint64_t(seed),2,Type(ty),Theme(th),int16_t(ox),int16_t(oy)};
        for(int i=1;i>=-4;--i) {
            uint64_t v=layerSeed(uint64_t(seed),i);
            for(int byte=7;byte>=0;--byte)std::putchar(int(v>>(byte*8))&255);
        }
        Cell c{TILE_COUNT,255};
        if(r.read(spec,ox*64-1,oy*64,c)||r.read(spec,ox*64,oy*64+128,c)||c.tile!=TILE_COUNT||c.data!=255)return 2;
        SurfaceSpec unsupported=spec;unsupported.generator=1;
        if(r.read(unsupported,ox*64,oy*64,c)||c.tile!=TILE_COUNT||c.data!=255)return 5;
        // First query may be the far corner, but canonical map must equal a sequential scan.
        if(!r.read(spec,ox*64+127,oy*64+127,c))return 3;
        for(int y=0;y<128;++y)for(int x=0;x<128;++x) {
            if(!r.read(spec,ox*64+x,oy*64+y,c))return 4;
            Cell actual{}; if(!compact.read(spec,ox*64+x,oy*64+y,actual)||actual.tile!=c.tile)return 6;
            std::putchar(c.tile);std::putchar(c.data);
        }
    }
}
