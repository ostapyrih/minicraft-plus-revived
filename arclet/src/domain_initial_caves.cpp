#include "domain/initial_caves.h"
#include "domain/level_random.h"
#include "generated/noise.h"

namespace world::initial {
namespace {
enum CaveTile:uint8_t {Blank,Stone,Earth,CaveWater,CaveLava,Ore,Lapis,Down};
double magnitude(double n){return n<0?-n:n;}
int max0(int n){return n>0?n:0;}
int min63(int n){return n<63?n:63;}
}
int CaveRegion::index(int x,int y) const{
    x-=int(key_.originChunkX)*64;y-=int(key_.originChunkY)*64;
    return unsigned(x)<128&&unsigned(y)<128 ? x+128*y:-1;
}
uint8_t CaveRegion::code(int x,int y) const {
    const int i=index(x,y);if(i<0)return Blank;
    return uint8_t(((low_[i/4]>>(2*(i&3)))&3)|(((high_[i/8]>>(i&7))&1)<<2));
}
void CaveRegion::put(int x,int y,uint8_t v){
    const int i=index(x,y);if(i<0)return;
    const int shift=(i&3)*2,flag=1<<(i&7);
    low_[i/4]=uint8_t((low_[i/4]&~(3<<shift))|((v&3)<<shift));
    high_[i/8]=uint8_t((high_[i/8]&~flag)|((v&4)?flag:0));
}
bool CaveRegion::select(const CaveSpec &spec){
    if(spec.generator!=2||spec.level>-1||spec.level< -3)return false;
    if(!valid_||key_.worldSeed!=spec.worldSeed||key_.generator!=spec.generator||
       key_.level!=spec.level||key_.originChunkX!=spec.originChunkX||key_.originChunkY!=spec.originChunkY){
        key_=spec;layerSeed_=layerSeed(key_.worldSeed,key_.level);generated_=0;valid_=true;
        for(auto &b:low_)b=0;
        for(auto &b:high_)b=0;
    }
    return true;
}
void CaveRegion::generateChunk(int cx,int cy){
    const int d=-key_.level,ox=64*cx,oy=64*cy;
    Noise noise{layerSeed_};LevelRandom rng(layerSeed_);
    for(int y=oy;y<oy+64;++y)for(int x=ox;x<ox+64;++x){
        auto sample=[&](int size,int i)->double{
            return noise.sample(double(x)/size,double(y)/size,double((d*11+i)*100));
        };
        auto tri=[&](int i){return magnitude(magnitude(sample(16,i)-sample(16,i+1))-sample(16,i+2))*3-2;};
        const double val=magnitude(sample(32,9)-sample(32,10))*3-2;
        uint8_t t=Stone;
        if(val> -1&&tri(6)< -1+d/2.0*3)t=d==1?Earth:d==2?CaveWater:CaveLava;
        else if(val> -2&&(tri(0)< -1.7||tri(3)< -1.4))t=Earth;
        put(x,y,t);
    }
    // Source deliberately leaves out its clip. Ores can replace rock placed by an earlier chunk.
    for(int i=0;i<64*64/200;++i){
        int x=ox+rng.bound(64),y=oy+rng.bound(64);
        for(int j=0;j<30;++j){
            int xx=x+rng.diff(5), yy=y+rng.diff(5);
            if(code(xx,yy)==Stone)put(xx,yy,Ore);
        }
        for(int j=0;j<10;++j){
            int a=rng.bound(3),xx=x+a-rng.bound(2);
            int b=rng.bound(3),yy=y+b-rng.bound(2);
            if(code(xx,yy)==Stone)put(xx,yy,Lapis);
        }
    }
    if(d==3)return;
    int count=0;
    for(int i=0;i<64*64/100 && count<64/32;++i){
        const int x=ox+rng.bound(64),y=oy+rng.bound(64);
        bool ok=true;
        for(int yy=y-1;ok&&yy<=y+1;++yy)for(int xx=x-1;xx<=x+1;++xx)
            if(code(xx,yy)!=Stone){ok=false;break;}
        // Preserve the pinned source's world-relative [0,63] clamp, even in later chunks.
        for(int yy=max0(y-15);ok&&yy<=min63(y+15);++yy)for(int xx=max0(x-15);xx<=min63(x+15);++xx)
            if(code(xx,yy)==Down){ok=false;break;}
        if(ok){put(x,y,Down);++count;}
    }
}
bool CaveRegion::warm(const CaveSpec &spec){
    if(!select(spec))return false;
    if(generated_<4){generateChunk(key_.originChunkX+generated_/2,key_.originChunkY+generated_%2);++generated_;}
    return generated_==4;
}
bool CaveRegion::read(const CaveSpec &spec,int x,int y,Cell &out){
    if(unsigned(x-int(spec.originChunkX)*64)>=128||unsigned(y-int(spec.originChunkY)*64)>=128||!select(spec))return false;
    while(generated_<4)warm(spec);
    static constexpr Tile kinds[]={grass,rock,dirt,water,lava,ironore,lapis,stairsdown};
    const uint8_t t=code(x,y);
    out={t==Ore ? (key_.level==-1?ironore:key_.level==-2?goldore:gemore) : kinds[t],0};
    return true;
}
}
