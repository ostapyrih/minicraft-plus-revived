#include "domain/world.h"
#include "domain/natural_stairs.h"
#include "domain/expansion.h"
#include "domain/level_random.h"
#include "generated/dungeon_structures.h"

namespace world::stairs {
namespace {
int block16(int x){return x>=0?x/16:-1-((-1-x)/16);}
int block64(int x){return x>=0?x/64:-1-((-1-x)/64);}
bool later(int ax,int ay,int bx,int by){
    int cx=block64(ax),cy=block64(ay),dx=block64(bx),dy=block64(by);
    return cx!=dx?cx>dx:cy!=dy?cy>dy:ax!=bx?ax>bx:ay>by;
}
Tile gate(int x,int y){
    const char c=dungeonGateTiles[(x+2)*5+y+2];
    return c=='W'?obsidianwall:c=='D'?obsidiandoor:obsidian;
}
}
Tile landing(int level,int x,int y,Tile raw,void *ctx,ParentDown parentDown){
    if(level>0||level< -4)return raw;
    // A landing is a bidirectional link even in the rare case of two adjacent Dungeon gates.
    if(parentDown(ctx,x,y))return stairsup;
    if(level!=-4){
        if(raw==stairsup||raw==stairsdown)return raw;
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)
            if((dx||dy)&&parentDown(ctx,x+dx,y+dy))return level==0?hardrock:dirt;
        return raw;
    }
    int winnerX=0,winnerY=0;bool hit=false;
    for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy)
        if((dx||dy)&&parentDown(ctx,x+dx,y+dy)&&(!hit||later(x+dx,y+dy,winnerX,winnerY))){
            hit=true;winnerX=x+dx;winnerY=y+dy;
        }
    return hit?gate(x-winnerX,y-winnerY):raw;
}
void Atlas::select(const initial::SurfaceSpec &s,Sources source){
    if(valid_&&key_.worldSeed==s.worldSeed&&key_.generator==s.generator&&key_.type==s.type&&
       key_.theme==s.theme&&key_.originChunkX==s.originChunkX&&key_.originChunkY==s.originChunkY&&
       sources_.context==source.context&&sources_.finite==source.finite&&sources_.covered==source.covered)return;
    for(auto &f:finite_)f={};
    for(auto &p:patches_)p={};
    valid_=true;error_=false;next_=0;key_=s;sources_=source;
}
bool Atlas::rawDown(int level,int x,int y){
    const int ox=int(key_.originChunkX)*64,oy=int(key_.originChunkY)*64;
    const unsigned ux=unsigned(x-ox),uy=unsigned(y-oy);
    if(ux<128&&uy<128){
        auto &f=finite_[level+3];
        if(!f.ready){
            for(int j=0;j<128;++j)for(int i=0;i<128;++i){
                Tile t=TILE_COUNT;
                if(!sources_.finite||!sources_.finite(sources_.context,key_,level,i+ox,j+oy,t)){error_=true;return false;}
                if(t==stairsdown){
                    if(f.count==12){error_=true;return false;} // broken provider or unsupported generator
                    f.points[f.count++]={uint8_t(i),uint8_t(j)};
                }
            }
            f.ready=true;
        }
        for(unsigned i=0;i<f.count;++i)if(ux==f.points[i].x&&uy==f.points[i].y)return true;
        return false;
    }
    const int bx=block16(x),by=block16(y);
    auto mask=[&](const Patch &p){return (p.rows[y-by*16]&(1u<<(x-bx*16)))!=0;};
    for(const auto &p:patches_)if(p.valid&&p.bx==bx&&p.by==by&&p.level==level)return mask(p);
    auto &p=patches_[next_++%8];p={};p.bx=bx;p.by=by;p.level=level;p.valid=true;
    const uint64_t ls=initial::layerSeed(key_.worldSeed,level);
    for(int j=0;j<16;++j)for(int i=0;i<16;++i){
        int xx=bx*16+i,yy=by*16+j;uint64_t clock=expansion::featureClock(ls,level,xx,yy);
        // No biome on a possible PARENT layer emits a down stair at roll >= 0.005.
        LevelRandom rng(clock);if(rng.nextDouble()>=0.005)continue;
        expansion::Cell c{};
        if(expansion::sampleAtClock(ls,level,xx,yy,clock,c)&&c.tile==stairsdown)
            p.rows[j]|=uint16_t(1u<<i);
    }
    return mask(p);
}
bool Atlas::down(int level,int x,int y){
    if(!rawDown(level,x,y))return false;
    // In v3 an initial village may straddle coordinate 127. Covered expansion stairs
    // are not parent entrances; otherwise a cave landing could lead back into a wall.
    if(sources_.covered&&sources_.covered(key_.worldSeed,key_.generator,level,x,y))return false;
    return level==1||!down(level+1,x,y);
}
bool Atlas::read(const initial::SurfaceSpec &s,Sources source,int level,int x,int y,Tile raw,Tile &out){
    if(!seeded(s.generator)||level>1||level< -4)return false;
    if(level==1){out=raw;return true;}
    select(s,source);
    if(error_)return false;
    struct Query{Atlas *self;int level;};
    Query q{this,level+1};
    Tile t=landing(level,x,y,raw,&q,[](void *ctx,int xx,int yy){
        auto &q=*static_cast<Query*>(ctx);
        return !q.self->error_&&q.self->down(q.level,xx,yy);
    });
    if(error_)return false;
    out=t;return true;
}
}
