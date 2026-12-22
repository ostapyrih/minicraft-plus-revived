#include "domain/initial_surface.h"
#include "generated/noise.h"

namespace world::initial {
namespace {
// java.util.Random as used for level generation only; no system-specific RNG calls.
class LevelRandom {
    uint64_t v;
    uint32_t bits(unsigned n) {
        v=(v*0x5deece66dULL+11)&0xffffffffffffULL;
        return uint32_t(v>>(48-n));
    }
public:
    explicit LevelRandom(uint64_t seed):v((seed^0x5deece66dULL)&0xffffffffffffULL) {}
    uint64_t nextLong() {
        uint64_t high=bits(32);
        uint32_t low=bits(32);
        return (high<<32)+low-((low>>31)?(uint64_t(1)<<32):0);
    }
    int bound(uint32_t n) {
        if (!(n&(n-1))) return int(uint64_t(n)*bits(31)>>31);
        for (;;) {
            uint32_t b=bits(31),r=b%n;
            if (b-r+n-1<0x80000000u) return int(r);
        }
    }
    int diff(int n) { int a=bound(n); return a-bound(n); }
};
enum Material:uint8_t { Grass, Water, Rock, Sand, Tree, Cactus, Stairs, Lava, Flower };
constexpr Tile materials[]={grass,water,rock,sand,tree,cactus,stairsdown,lava,flower};
constexpr int S=ChunkSide;
bool inside(int x,int y) { return unsigned(x)<S&&unsigned(y)<S; }

double absd(double x) { return x<0?-x:x; }
// Java removes by INDEX, retaining the relative order of other rocks. Store 1 bit per
// candidate, not a resizable list of thousands of Point objects. No heap is required.
struct CandidateRocks {
    uint32_t bits[S*S/32]{};
    int count=0;
    void add(int i) { bits[i/32]|=uint32_t(1)<<(i%32); ++count; }
    int take(int k) {
        for(int w=0;w<S*S/32;++w) {
            uint32_t val=bits[w]; int n=__builtin_popcount(val);
            if(k>=n) { k-=n; continue; }
            while(k-->0) val&=val-1;
            unsigned bit=__builtin_ctz(val);
            bits[w]&=~(uint32_t(1)<<bit); --count;
            return w*32+int(bit);
        }
        __builtin_trap(); // unreachable for a nonempty list and in-range index
    }
};
}
uint8_t SurfaceChunk::code(int i) const {
    return uint8_t(((low[i/2]>>((i&1)*4))&15)|(((high[i/8]>>(i&7))&1)<<4));
}
void SurfaceChunk::put(int i,uint8_t v){
    const int shift=(i&1)*4, flag=1<<(i&7);
    low[i/2]=uint8_t((low[i/2]&~(15<<shift))|((v&15)<<shift));
    high[i/8]=uint8_t((high[i/8]&~flag)|((v&16)?flag:0));
}
Cell SurfaceChunk::at(int x,int y) const {
    uint8_t raw=code(x+y*S);
    return raw>=Flower ? Cell{flower,uint8_t(raw-Flower)} : Cell{materials[raw],0};
}
uint64_t layerSeed(uint64_t seed,int level) {
    LevelRandom rng(seed);
    uint64_t s=0;
    for(int i=1;i>=level;--i) s=rng.nextLong();
    return s;
}
void surface(SurfaceChunk &out,uint64_t seed,int cx,int cy,Type type,Theme theme,PriorChunks prior) {
    LevelRandom rng(seed);
    Noise noise{seed};
    CandidateRocks rocks;
    const int originX=S*cx,originY=S*cy;
    const auto wet=theme==Theme::Hell?Lava:Water;
    for(int y=0;y<S;++y) for(int x=0;x<S;++x) {
        // Java promotes the float noise sample to double in LevelGen.values before subtraction.
        auto sample=[&](int size,int layer) -> double {
            return noise.sample(double(x+originX)/size,double(y+originY)/size,double(layer*100));
        };
        const double val=absd(sample(32,3)-sample(32,4))*3-1;
        const double mval=absd(absd(sample(16,0)-sample(16,1))-sample(16,2))*3-2;
        const bool mountain=val>0.5&&mval< -1.5;
        Material t;
        if(type==Type::Mountain) t=val< -0.4?Grass:mountain?wet:Rock;
        else {
            const bool sea=type==Type::Box ? val< -1.5 :
                           type==Type::Irregular ? val< -0.5&&mval< -0.5 : val< -0.5;
            t=sea?wet:mountain?Rock:Grass;
        }
        const int i=y*S+x;
        out.put(i,t); if(t==Rock)rocks.add(i);
    }
    auto replace=[&](int x,int y,Material from,Material to){
        if(inside(x,y) && out.code(x+y*S)==from)out.put(x+y*S,to);
    };
    for(int i=0;i<S*S/(theme==Theme::Desert?200:2800);++i) {
        int xs=rng.bound(S),ys=rng.bound(S);
        for(int k=0;k<10;++k) {
            int x=xs+rng.bound(21)-10,y=ys+rng.bound(21)-10;
            for(int j=0;j<100;++j) {
                int xx=x+rng.diff(5), yy=y+rng.diff(5);
                for(int b=yy-1;b<=yy+1;++b)for(int a=xx-1;a<=xx+1;++a)replace(a,b,Grass,Sand);
            }
        }
    }
    const int treePatches=S*S/(theme==Theme::Forest?200:theme==Theme::Plain?2800:1200)
                        +(theme==Theme::Plain?0:S*S/400);
    for(int i=0;i<treePatches;++i) {
        int x=rng.bound(S),y=rng.bound(S);
        for(int j=0;j<200;++j) {
            int xx=x+rng.diff(15),yy=y+rng.diff(15);replace(xx,yy,Grass,Tree);
        }
    }
    for(int i=0;i<S*S/400;++i) {
        int x=rng.bound(S),y=rng.bound(S),first=rng.bound(4),col=first*rng.bound(4);
        for(int j=0;j<30;++j) {
            int xx=x+rng.diff(5),yy=y+rng.diff(5);
            if(inside(xx,yy)&&out.code(xx+yy*S)==Grass)
                out.put(xx+yy*S,uint8_t(Flower+col+rng.bound(3)));
        }
    }
    for(int i=0;i<S*S/100;++i) {
        int x=rng.bound(S),y=rng.bound(S);replace(x,y,Sand,Cactus);
    }
    auto get=[&](int x,int y) {
        if(inside(x,y)) return out.at(x,y).tile;
        return prior.tile?prior.tile(prior.state,originX+x,originY+y):grass;
    };
    for(int count=0;rocks.count && count<S/21;) {
        const int i=rocks.take(rng.bound(rocks.count)), px=i%S,py=i/S;
        bool ok=true;
        for(int y=py-1;ok&&y<=py+1;++y)for(int x=px-1;x<=px+1;++x)
            if(get(x,y)!=rock){ok=false;break;}
        for(int y=py-15;ok&&y<=py+15;++y)for(int x=px-15;x<=px+15;++x)
            if(get(x,y)==stairsdown){ok=false;break;}
        if(ok) {out.put(i,Stairs);++count;}
    }
}
Tile SurfaceRegion::prior(void *p,int x,int y) {
    auto &r=*static_cast<SurfaceRegion*>(p);x-=int(r.key_.originChunkX)*S;y-=int(r.key_.originChunkY)*S;
    if(unsigned(x)>=2*S||unsigned(y)>=2*S)return grass;
    const unsigned i=unsigned((x/S)*2+y/S);
    return i<r.made_?r.chunks_[i].at(x%S,y%S).tile:grass;
}
bool SurfaceRegion::read(const SurfaceSpec &spec,int x,int y,Cell &out) {
    if(spec.generator!=2)return false;
    x-=int(spec.originChunkX)*S;y-=int(spec.originChunkY)*S;
    if(unsigned(x)>=2*S||unsigned(y)>=2*S)return false;
    if(!valid_ || key_.worldSeed!=spec.worldSeed || key_.generator!=spec.generator ||
       key_.type!=spec.type || key_.theme!=spec.theme ||
       key_.originChunkX!=spec.originChunkX || key_.originChunkY!=spec.originChunkY) {
        key_=spec;levelSeed_=layerSeed(spec.worldSeed,0);made_=0;valid_=true;
    }
    const int i=(x/S)*2+y/S;
    for(;made_<=i;++made_)
        surface(chunks_[made_],levelSeed_,spec.originChunkX+made_/2,spec.originChunkY+made_%2,spec.type,spec.theme,{this,prior});
    out=chunks_[i].at(x%S,y%S);
    return true;
}
} // namespace world::initial
