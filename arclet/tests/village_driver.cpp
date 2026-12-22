#include "domain/villages.h"
#include <cassert>
#include <cstdio>
using namespace world;
using namespace world::village;
namespace {
constexpr play::Item table[]={play::Ibook,play::Igunpowder,play::Itorch,play::Ibread,play::Iwood,play::Istring,play::Icloth,play::Isteak};
void loot(const Loot &bag){
    std::putchar(bag.size);
    for(unsigned i=0;i<bag.size;++i){unsigned k=0;while(k<8&&table[k]!=bag.slots[i].item)++k;assert(k<8);std::putchar(k);std::putchar(bag.slots[i].count);}
}
void lng(uint64_t u){for(int i=56;i>=0;i-=8)std::putchar(int(u>>i)&255);}
}
int main(){
    int first;
    while((first=std::getchar())!=EOF){
        uint64_t seed=first;for(int i=0;i<7;++i){int b=std::getchar();assert(b>=0);seed=(seed<<8)|b;}
        int mode=std::getchar();LevelRandom r(seed);
        if(mode==1){loot(roll(r));lng(r.nextLong());continue;}
        uint8_t input[128*128];assert(std::fread(input,1,sizeof input,stdin)==sizeof input);
        auto base=[](void *ctx,int x,int y,Tile &v){v=Tile(static_cast<uint8_t*>(ctx)[y*128+x]);return true;};
        Plan p;assert(generate(r,input,base,p));
        std::putchar(p.nHouse);
        for(unsigned i=0;i<p.nHouse;++i){
            auto h=p.houses[i];std::putchar(h.x);std::putchar(h.y);std::putchar(h.twoDoors);std::putchar(h.ruinTwo);
        }
        // Halo beyond the finite square: no clipping of structures drawn over the boundary.
        for(int y=-8;y<136;++y)for(int x=-8;x<136;++x){
            Tile t;std::putchar(p.tile(x,y,t)?int(t):255);
        }
        std::putchar(p.nChest);
        for(unsigned i=0;i<p.nChest;++i){auto c=p.chests[i];std::putchar(c.pos.x);std::putchar(c.pos.y);loot(c.initial);}
        lng(r.nextLong());
    }
}
