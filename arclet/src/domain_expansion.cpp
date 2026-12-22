#include "domain/expansion.h"
#include "domain/level_random.h"
#include "generated/biomes.h"
namespace world::expansion {
namespace {
// Pinned Biomes.initBiomeList registers into java.util.HashMap. In a strict > tie,
// the first value in bucket/insertion order wins, not the first registration.
// Confirmed using original registry + JDK in expansion_pairs. GemCave2 and
// GemCave1 are distinct Java entries but have identical generation and weights.
constexpr Biome surface[]={BRock,BForest,BOcean,BRiver,BDesert,BRiverBank,BSurface};
constexpr Biome gold[]={BGoldCave,BIronCave};
constexpr Biome gem[]={BGemCave,BGemCave,BLavaStoneCave,BGoldCave};
}
Biome closest(int level,Field &f,Climate climate){
    if(level==1)return BSky;
    if(level==-1)return BIronCave;
    if(level==-4)return BDungeon;
    const auto *candidates=level==0?surface:level==-2?gold:gem;
    const int count=level==0?7:level==-2?2:4;
    Biome best=candidates[0];
    float score=weight(best,f,climate);
    for(int i=1;i<count;++i){
        float w=weight(candidates[i],f,climate);
        if(w>score){score=w;best=candidates[i];}
    }
    return best;
}
uint64_t featureClock(uint64_t seed,int level,int x,int y){
    // Unlike System.nanoTime(), this is stable across reloads, hosts and observer order.
    // These are generation-version constants, not a claim about a desktop save.
    uint64_t c=seed^(seed>>32);
    c^=uint64_t(uint32_t(x))*0x9e3779b97f4a7c15ULL;
    c^=uint64_t(uint32_t(y))*0xbf58476d1ce4e5b9ULL;
    c^=uint64_t(uint32_t(level))*0x94d049bb133111ebULL;
    return c^(c>>29);
}
bool sampleAtClock(uint64_t seed,int level,int x,int y,uint64_t clock,Cell &out){
    if(level< -4||level>1)return false;
    Field f{{seed},x,y};
    // Sky/Iron/Dungeon have only one registered class and do not read climate in
    // generate. Compute on demand rather than retain Java's >3 MiB noise per chunk.
    Climate cl=(level==1||level==-1||level==-4)?Climate{}:climate(f);
    Biome b=closest(level,f,cl);
    LevelRandom rng(clock);
    const double roll=rng.nextDouble(),next=b==BDungeon?rng.nextDouble():0;
    auto c=biomeCell(b,f,cl,roll,next);
    out={c.t,uint8_t(c.data),b,c.decor};
    return true;
}
bool sample(uint64_t seed,int level,int x,int y,Cell &out){
    return sampleAtClock(seed,level,x,y,featureClock(seed,level,x,y),out);
}
}
