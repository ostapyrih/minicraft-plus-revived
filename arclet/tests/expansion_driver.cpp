#include "domain/expansion.h"
#include "domain/initial_surface.h"
#include <cstdio>
#include <cinttypes>
using namespace world;
int main() {
    int64_t worldSeed;int cx,cy,level,clock;
    while(std::scanf("%" SCNd64 "%d%d%d%d",&worldSeed,&cx,&cy,&level,&clock)==5){
        uint64_t seed=initial::layerSeed(uint64_t(worldSeed),level);
        for(int y=cy*64;y<cy*64+64;++y)for(int x=cx*64;x<cx*64+64;++x){
            expansion::Cell c{};
            bool ok=clock<0?expansion::sample(seed,level,x,y,c):
                            expansion::sampleAtClock(seed,level,x,y,uint64_t(clock),c);
            if(!ok)return 2;
            std::putchar(c.biome);std::putchar(c.tile);std::putchar(c.data);std::putchar(c.ornatePool);
        }
    }
}
