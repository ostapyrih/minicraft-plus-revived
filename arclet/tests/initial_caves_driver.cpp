#ifdef TEST_EXTREME
#include "domain/initial_extremes.h"
using TestedRegion=world::initial::ExtremeRegion;
using TestedSpec=world::initial::ExtremeSpec;
#else
#include "domain/initial_caves.h"
using TestedRegion=world::initial::CaveRegion;
using TestedSpec=world::initial::CaveSpec;
#endif
#include <cinttypes>
#include <cstdio>
using namespace world;
using namespace world::initial;
int main(){
    TestedRegion r;int64_t seed;int ox,oy,level,unused;
    while(std::scanf("%" SCNd64 "%d%d%d%d",&seed,&ox,&oy,&level,&unused)==5){
        TestedSpec spec{uint64_t(seed),2,int8_t(level),int16_t(ox),int16_t(oy)};
        Cell c{TILE_COUNT,255};
        if(r.read(spec,64*ox-1,64*oy,c)||c.tile!=TILE_COUNT||c.data!=255)return 2;
        TestedSpec no=spec;no.generator=1;
        if(r.read(no,64*ox,64*oy,c)||c.tile!=TILE_COUNT||c.data!=255)return 3;
        // Real controller can spread eager generation across frames. No tile is exposed
        // before ore spill from later chunks has been applied; repeated warm is safe.
        for(int i=1;i<=5;++i)if(r.warm(spec)!=(i>=4))return 4;
        for(int y=64*oy;y<64*oy+128;++y)for(int x=64*ox;x<64*ox+128;++x){
            if(!r.read(spec,x,y,c))return 5;
            std::putchar(c.tile);std::putchar(c.data);
        }
    }
}
