#include "domain/villages.h"
#include "generated/village_tables.h"

namespace world::village {
namespace {
bool same(Marker a,Marker b){return a.x==b.x&&a.y==b.y&&a.sameTileOrdinal==b.sameTileOrdinal;}
bool same(WorldId a,WorldId b){for(unsigned i=0;i<16;++i)if(a.bytes[i]!=b.bytes[i])return false;return true;}
void add(Loot &loot,play::Item item,uint8_t count) {
    // All village loot fits a single stack of each kind. Book (non-stackable) occurs once.
    for(unsigned i=0;i<loot.size;++i)if(loot.slots[i].item==item){loot.slots[i].count+=count;return;}
    loot.slots[loot.size++]={item,count};
}
bool far(int a,int b){return a-b>16||b-a>16;}
}
bool Plan::tile(int x,int y,Tile &out)const{
    for(int i=int(nHouse)-1;i>=0;--i){
        auto h=houses[i];if(x<h.x-2||x>h.x+2||y<h.y-2||y>h.y+2)continue;
        // Structure.setData places string row on the X axis, column on Y.
        int offset=(x-h.x+2)*5+(y-h.y+2);
        char c=(h.ruinTwo?tables::villageRuinedOverlay2:tables::villageRuinedOverlay1)[offset];
        if(c=='*')c=(h.twoDoors?tables::villageHouseTwoDoor:tables::villageHouseNormal)[offset];
        out=c=='F'?floorplank:c=='W'?wallplank:c=='D'?door:grass;
        return true;
    }
    return false;
}
Loot roll(LevelRandom &r) {
    Loot loot;
    for(auto line:tables::rolls)if(r.bound(line.chance)==0)add(loot,line.item,line.count);
    if(!loot.size)for(auto st:tables::fallback)add(loot,st.item,st.count);
    return loot;
}
bool generate(LevelRandom &r,void *ctx,Base base,Plan &out){
    if(!base)return false;
    LevelRandom cursor=r;
    Plan p;int lastX=0,lastY=0;
    for(int i=0;i<2;++i)for(int t=0;t<10;++t){
        int x=cursor.bound(128),y=cursor.bound(128);Tile tile;
        if(!p.tile(x,y,tile)&&!base(ctx,x,y,tile))return false;
        if(tile!=grass||!far(x,lastX)||!far(y,lastY))continue;
        lastX=x;lastY=y;
        int n=cursor.bound(3)+2;
        for(int h=0;h<n;++h){
            bool hasChest=cursor.bound(2)!=0;
            bool two=cursor.bound(2)!=0,ruin=cursor.bound(2)!=0;
            int hx=x+(h==0||h==3?-4:4)+cursor.bound(5)-2;
            int hy=y+(h<2?-4:4)+cursor.bound(5)-2;
            p.houses[p.nHouse++]={int16_t(hx),int16_t(hy),two,ruin};
            if(hasChest){
                auto &c=p.chests[p.nChest];
                c.initial=roll(cursor);
                c.pos.x=int16_t(hx+cursor.bound(2));c.pos.y=int16_t(hy+cursor.bound(2));
                for(unsigned j=0;j<p.nChest;++j)if(p.chests[j].pos.x==c.pos.x&&p.chests[j].pos.y==c.pos.y)++c.pos.sameTileOrdinal;
                ++p.nChest;
            }
        }
        break;
    }
    r=cursor;out=p;return true;
}
bool Claims::used(const Marker &m)const{
    for(unsigned i=0;i<count_;++i)if(same(m,taken_[i]))return true;
    return false;
}
bool Claims::stage(const WorldId &id,const Plan &p,Marker m,Loot &initial){
    if(!same(id,world_)||used(m)||count_==Limit)return false;
    for(unsigned i=0;i<p.nChest;++i)if(same(p.chests[i].pos,m)){
        taken_[count_++]=m;initial=p.chests[i].initial;return true;
    }
    return false;
}
bool Claims::encode(uint8_t *dst,unsigned len)const{
    if(!dst||len!=Bytes)return false;
    dst[0]='V';dst[1]=Version;dst[2]=0;dst[3]=1; // surface, receipt encoding 1
    for(unsigned i=0;i<16;++i)dst[4+i]=world_.bytes[i];
    dst[20]=count_;
    for(unsigned i=0;i<Limit;++i){
        auto m=taken_[i];auto *b=dst+21+i*5;b[0]=uint8_t(m.x);b[1]=uint8_t(uint16_t(m.x)>>8);
        b[2]=uint8_t(m.y);b[3]=uint8_t(uint16_t(m.y)>>8);b[4]=m.sameTileOrdinal;
    }
    return true;
}
bool Claims::decode(const uint8_t *src,unsigned len){
    if(!src||len!=Bytes||src[0]!='V'||src[1]!=Version||src[2]!=0||src[3]!=1||src[20]>Limit)return false;
    for(unsigned i=0;i<16;++i)if(src[4+i]!=world_.bytes[i])return false;
    Claims copy(world_);
    for(unsigned i=0;i<Limit;++i){
        auto *b=src+21+i*5;Marker m{int16_t(uint16_t(b[0]|(b[1]<<8))),int16_t(uint16_t(b[2]|(b[3]<<8))),b[4]};
        if(i>=src[20]){if(m.x||m.y||m.sameTileOrdinal)return false;continue;}
        // Generator centers originate inside [0,127], then apply at most [-6,+7].
        if(m.x< -6||m.x>134||m.y< -6||m.y>134||m.sameTileOrdinal>=Limit||copy.used(m))return false;
        copy.taken_[copy.count_++]=m;
    }
    *this=copy;return true;
}
} // namespace world::village
