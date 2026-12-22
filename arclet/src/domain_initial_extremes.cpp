#include "domain/initial_extremes.h"
#include "domain/initial_ore.h"
#include "generated/noise.h"
#include "generated/dungeon_structures.h"
namespace world::initial {
namespace ends {
enum SkyCode:uint8_t{Void,Cloud,Fall,Cactus,Down};
enum DungeonCode:uint8_t{Empty,Wall,Lava,Floor,Raw,Dirt,Ornate,Door};
constexpr Tile skyTiles[]={grass,cloud,infinitefall,cloudcactus,stairsdown};
constexpr Tile dungeonTiles[]={grass,obsidianwall,lava,obsidian,rawobsidian,dirt,ornateobsidian,obsidiandoor};
double magnitude(double n){return n<0?-n:n;}
}
int ExtremeRegion::index(int x,int y) const{
    x-=int(key_.originChunkX)*64;y-=int(key_.originChunkY)*64;
    return unsigned(x)<128&&unsigned(y)<128 ? x+128*y:-1;
}
uint8_t ExtremeRegion::code(int x,int y)const{
    const int i=index(x,y);if(i<0)return 0;
    return uint8_t(((low_[i/4]>>(2*(i&3)))&3)|(((high_[i/8]>>(i&7))&1)<<2));
}
void ExtremeRegion::put(int x,int y,uint8_t v){
    const int i=index(x,y);if(i<0)return;
    const int shift=(i&3)*2,mask=1<<(i&7);
    low_[i/4]=uint8_t((low_[i/4]&~(3<<shift))|((v&3)<<shift));
    high_[i/8]=uint8_t((high_[i/8]&~mask)|((v&4)?mask:0));
}
bool ExtremeRegion::select(const ExtremeSpec &s){
    if(s.generator!=2||(s.level!=1&&s.level!=-4))return false;
    if(!valid_||s.worldSeed!=key_.worldSeed||s.generator!=key_.generator||s.level!=key_.level||
       s.originChunkX!=key_.originChunkX||s.originChunkY!=key_.originChunkY){
        key_=s;made_=0;valid_=true;
        for(auto &b:low_)b=0;
        for(auto &b:high_)b=0;
        // generateSkyChunk and generateDungeonChunk do NOT reseed either static
        // generator. Java's first sky starts at 0. Dungeon follows the last Gem chunk,
        // which did reseed both and consumed exactly the ordinary gem ore draw stream.
        noiseSeed_=s.level==1?0:layerSeed(s.worldSeed,-3);rng_=LevelRandom(noiseSeed_);
        if(s.level==-4)scatterOres(rng_,0,0,[](int,int,bool){});
    }
    return true;
}
void ExtremeRegion::skyChunk(int cx,int cy){
    Noise noise{noiseSeed_};const int ox=cx*64,oy=cy*64;
    for(int y=oy;y<oy+64;++y)for(int x=ox;x<ox+64;++x){
        const double a=noise.sample(x/8.,y/8.,0),b=noise.sample(x/8.,y/8.,100);
        double v=ends::magnitude(a-b)*3-2;v=-v-2.2;v+=1.75;
        put(x,y,v< -0.25?ends::Fall:ends::Cloud);
    }
    for(int i=0;i<64*64/50;++i){
        const int x=ox+rng_.bound(62)+1,y=oy+rng_.bound(62)+1;
        bool ok=true;
        for(int yy=y-1;ok&&yy<=y+1;++yy)for(int xx=x-1;xx<=x+1;++xx)
            if(code(xx,yy)==ends::Fall){ok=false;break;}
        if(ok)put(x,y,ends::Cactus);
    }
    for(int i=0;i<64*64;++i){
        // No chunk offset on these two coordinates in upstream.
        const int x=rng_.bound(62)+1,y=rng_.bound(62)+1;
        bool ok=true;
        for(int yy=y-1;ok&&yy<=y+1;++yy)for(int xx=x-1;xx<=x+1;++xx)
            if(code(xx,yy)!=ends::Cloud){ok=false;break;}
        for(int yy=y-15<0?0:y-15;ok&&yy<=63&&yy<=y+15;++yy)for(int xx=x-15<0?0:x-15;xx<=63&&xx<=x+15;++xx)
            if(code(xx,yy)==ends::Down){ok=false;break;}
        if(ok){put(x,y,ends::Down);break;}
    }
}
void ExtremeRegion::dungeonChunk(int cx,int cy){
    Noise noise{noiseSeed_};const int ox=cx*64,oy=cy*64;
    for(int y=oy;y<oy+64;++y)for(int x=ox;x<ox+64;++x){
        const double a=noise.sample(x/10.,y/10.,0),b=noise.sample(x/10.,y/10.,100);
        const double v=ends::magnitude(a-b)*-3+3.5;
        auto t=ends::Dirt;
        if(v< -0.05)t=ends::Wall;
        else if(v< -0.03)t=ends::Lava;
        else if(rng_.bound(2)==1)t=rng_.bound(2)==1?ends::Floor:ends::Raw;
        put(x,y,t);
    }
    for(int i=0;i<64*64/450;++i){
        const int x=rng_.bound(62)+1,y=rng_.bound(62)+1;
        bool ok=true;
        for(int yy=y-1;ok&&yy<=y+1;++yy)for(int xx=x-1;xx<=x+1;++xx)
            if(code(xx,yy)!=ends::Floor){ok=false;break;}
        if(!ok||x<=8||y<=8||x>=56||y>=56||rng_.bound(2)!=0)continue;
        for(int dx=-3;dx<=3;++dx)for(int dy=-3;dy<=3;++dy){
            char c=ornateLavaPoolTiles[(dx+3)*7+dy+3];
            put(x+dx,y+dy,c=='W'?ends::Wall:c=='D'?ends::Door:c=='L'?ends::Lava:ends::Ornate);
        }
    }
}
bool ExtremeRegion::warm(const ExtremeSpec &s){
    if(!select(s))return false;
    if(made_<4){
        int cx=key_.originChunkX+made_/2,cy=key_.originChunkY+made_%2;
        if(key_.level==1)skyChunk(cx,cy);else dungeonChunk(cx,cy);++made_;
    }
    return made_==4;
}
bool ExtremeRegion::read(const ExtremeSpec &s,int x,int y,Cell &out){
    if(unsigned(x-int(s.originChunkX)*64)>=128||unsigned(y-int(s.originChunkY)*64)>=128||!select(s))return false;
    while(made_<4)warm(s);
    uint8_t c=code(x,y);out={s.level==1?ends::skyTiles[c]:ends::dungeonTiles[c],0};return true;
}
}
