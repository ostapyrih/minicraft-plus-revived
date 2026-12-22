#include "domain/natural_stairs.h"
#include "domain/initial_caves.h"
#include "domain/initial_extremes.h"
#include "domain/expansion.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>
#include <variant>
using namespace world;
using namespace world::initial;
using Points=std::set<std::pair<int,int>>;
struct Active {
    std::variant<SurfaceRegion,CaveRegion,ExtremeRegion> view;
    unsigned reads=0;
    template<class T>T& as(){if(!std::holds_alternative<T>(view))view.emplace<T>();return std::get<T>(view);}
    static bool tile(void *p,const SurfaceSpec& s,int l,int x,int y,Tile &t){
        auto &g=*static_cast<Active*>(p);++g.reads;Cell c{};bool ok=false;
        if(l==0)ok=g.as<SurfaceRegion>().read(s,x,y,c);
        else if(l==-4||l==1)ok=g.as<ExtremeRegion>().read({s.worldSeed,s.generator,int8_t(l),s.originChunkX,s.originChunkY},x,y,c);
        else ok=g.as<CaveRegion>().read({s.worldSeed,s.generator,int8_t(l),s.originChunkX,s.originChunkY},x,y,c);
        if(ok)t=c.tile;return ok;
    }
};
struct Reference{
    SurfaceSpec spec;Points effective[5];int level;
    bool down(int l,int x,int y)const{
        if(unsigned(x)<128&&unsigned(y)<128)return effective[l+3].count({x,y})!=0;
        expansion::Cell c{};
        assert(expansion::sample(layerSeed(spec.worldSeed,l),l,x,y,c));
        return c.tile==stairsdown&&(l==1||!down(l+1,x,y));
    }
    static bool query(void *p,int x,int y){auto &r=*static_cast<Reference*>(p);return r.down(r.level,x,y);}
};
int main(){
    stairs::Atlas atlas;Active active,baseline;
    unsigned finiteLinks=0,tour=0,wilderness=0;
    for(uint64_t seed:{uint64_t(256),uint64_t(0x700000001),uint64_t(256)}){
        Reference r{};r.spec.worldSeed=seed;
        for(int l=1;l>=-3;--l){
            for(int y=0;y<128;++y)for(int x=0;x<128;++x){
                Tile t=TILE_COUNT;assert(Active::tile(&baseline,r.spec,l,x,y,t));
                if(t==stairsdown && (l==1||!r.down(l+1,x,y)))r.effective[l+3].insert({x,y});
            }
            if(l>=0)assert(!r.effective[l+3].empty());
            for(auto pt:r.effective[l+3]){
                Tile up=TILE_COUNT;assert(atlas.read(r.spec,{&active,Active::tile},l-1,pt.first,pt.second,rock,up)&&up==stairsup);++finiteLinks;
            }
        }
        // Real late-stage expansion parent (not an index populated from the implementation).
        // Exercise both sides of finite bounds, negative chunk join, travel back and a distant chunk.
        for(int l=0;l>=-4;--l){
            r.level=l+1;
            for(int bx:{-65,-1,127,998,-65,-1,127})for(int y=8;y<72;y+=2)for(int x=bx-2;x<bx+4;++x){
                Tile raw=(x+y)%11==0?stairsdown:rock,res=TILE_COUNT;
                assert(atlas.read(r.spec,{&active,Active::tile},l,x,y,raw,res));
                assert(res==stairs::landing(l,x,y,raw,&r,Reference::query));++tour;
                wilderness+=res==stairsup&&(unsigned(x)>=128||unsigned(y)>=128);
            }
        }
        const unsigned warmed=active.reads;
        for(int i=0;i<1000;++i){
            Tile out=TILE_COUNT;assert(atlas.read(r.spec,{&active,Active::tile},-2,40+i%8,40+i%8,dirt,out));
        }
        assert(active.reads==warmed); // no rescanning 128x128 parents per screen/tile
        auto legacy=r.spec;legacy.generator=1;Tile out=TILE_COUNT;
        assert(!atlas.read(legacy,{&active,Active::tile},0,5,5,rock,out)&&out==TILE_COUNT);
    }
    assert(wilderness&&finiteLinks);
    std::printf("PASS: %u natural finite down/up pairs; %u source-checked transitions/seam/revisit samples (%u actual expansion up stairs). No repeated finite lookup after warm; Atlas %zu bytes.\n",finiteLinks,tour,wilderness,sizeof atlas);
}
