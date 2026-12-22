#include "domain/expansion.h"
#include "domain/initial_surface.h"
#include <cstdio>
#include <cinttypes>
#include <cstring>
using namespace world;
struct Window {
    int cx,cy,fixed;
    static bool inside(void *p,int x,int y){
        const auto w=*static_cast<Window*>(p);
        return x>=w.cx&&x<w.cx+2&&y>=w.cy&&y<w.cy+2;
    }
    static uint64_t clock(void *p,uint64_t seed,int x,int y){
        const int v=static_cast<Window*>(p)->fixed;
        return v<0?expansion::featureClock(seed,-4,x,y):uint64_t(v);
    }
};
int main(int argc,char **argv) {
    const bool pools=argc==2&&!std::strcmp(argv[1],"dungeon");
    int64_t worldSeed;int cx,cy,level,clock;
    while(std::scanf("%" SCNd64 "%d%d%d%d",&worldSeed,&cx,&cy,&level,&clock)==5){
        uint64_t seed=initial::layerSeed(uint64_t(worldSeed),level);
        if(pools){
            Window w{cx,cy,clock};const expansion::Neighbors region{&w,Window::inside,Window::clock};
            Tile out=TILE_COUNT;
            if(expansion::dungeon(seed,cx*64-1,cy*64,out,region)||out!=TILE_COUNT)return 3;
            for(int y=cy*64;y<cy*64+128;++y)for(int x=cx*64;x<cx*64+128;++x){
                if(!expansion::dungeon(seed,x,y,out,region))return 4;
                std::putchar(out);
            }
            continue;
        }
        for(int y=cy*64;y<cy*64+64;++y)for(int x=cx*64;x<cx*64+64;++x){
            expansion::Cell c{};
            bool ok=clock<0?expansion::sample(seed,level,x,y,c):
                            expansion::sampleAtClock(seed,level,x,y,uint64_t(clock),c);
            if(!ok)return 2;
            std::putchar(c.biome);std::putchar(c.tile);std::putchar(c.data);std::putchar(c.ornatePool);
        }
    }
}
