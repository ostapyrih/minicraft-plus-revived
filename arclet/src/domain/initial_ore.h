#pragma once
#include "level_random.h"
namespace world::initial {
// Gem is the last seeded finite level. Dungeon inherits the RNG cursor *after*
// the final Gem chunk's ore scatters. Share the actual draw stream rather than
// estimating a fixed number of RNG steps (Java's bounded draws may reject).
template<class Visit> void scatterOres(LevelRandom &rng,int ox,int oy,Visit visit){
    for(int i=0;i<64*64/200;++i){
        int x=ox+rng.bound(64),y=oy+rng.bound(64);
        for(int j=0;j<30;++j){
            int xx=x+rng.diff(5), yy=y+rng.diff(5);visit(xx,yy,false);
        }
        for(int j=0;j<10;++j){
            int a=rng.bound(3),xx=x+a-rng.bound(2);
            int b=rng.bound(3),yy=y+b-rng.bound(2);visit(xx,yy,true);
        }
    }
}
}
