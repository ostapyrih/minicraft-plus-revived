#include "coop/wire.h"
#include "domain/initial_region.h"
#include "domain/initial_surface.h"
#include "domain/expansion.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    // All four maps share coordinates and low seed bits. Only the complete key may hit.
    constexpr uint64_t A=0xfedcba9800000100ULL,B=0x100;
    Game client;client.start(256);
    int matched=0,distinct=0;
    initial::SurfaceRegion raw;
    Tile a[144],b[144];
    for(int world=0;world<4;++world){
        uint64_t seed=world==0||world==3?A:B;
        unsigned gen=world==1?1:2;
        for(int y=12;y<24;++y)for(int x=20;x<32;++x){
            int i=(y-12)*12+x-20;
            auto got=client.cache.readWorld(seed,gen,x,y,Surface);
            if(world==0){
                initial::SurfaceSpec spec;spec.worldSeed=A;initial::Cell c;
                assert(raw.read(spec,x+64,y+64,c)&&got==c.tile);a[i]=got;++matched;
            }else if(world==1){assert(got==natural(256,x,y,Surface));}
            else if(world==2){b[i]=got;distinct+=a[i]!=b[i];}
            else assert(got==a[i]);
        }
    }
    assert(distinct>8);
    Session host;host.open(256);host.g.startSeeded(A);assert(host.join(0,77));
    assert(set(host.g.s,129,-133,Surface,workbench));
    uint8_t bytes[MAX_IMAGE];int n=encode(host,bytes,sizeof bytes);
    View view;assert(n>0&&bytes[0]==BASE_IMAGE&&bytes[1]==2);
    assert(decode(bytes,n,view)&&view.state.fullSeed()==A&&view.state.generator==2);
    assert(view.forSeat(0,client.s)&&client.tile(129,-133,Surface)==workbench);
    assert(!decode(bytes,n-1,view));
    bytes[1]=3;assert(!decode(bytes,n,view));
    bytes[1]=2;bytes[0]=20;assert(!decode(bytes,n,view)); // never reinterpret a v20 v1 map
    bytes[0]=BASE_IMAGE;bytes[1]=1;assert(!decode(bytes,n,view)); // stale v2 tail
    Tile outside=grass;assert(!initial::handheldRegion(A,Surface,128,64,outside));
    for(unsigned theme=0;theme<5;++theme) for(unsigned type=0;type<4;++type) {
        initial::SurfaceSpec spec;
        spec.worldSeed=A; spec.type=initial::Type(type); spec.theme=initial::Theme(theme);
        for(unsigned j=0;j<2;++j) {
            unsigned id=generatorId(type,theme,j);
            assert(preset(id)==theme*4+type && withVillages(id)==bool(j));
            Session room;
            room.open(256);
            assert(room.g.startSeeded(A,id));
            room.players[0].read(room.g.s);
            int size=encode(room,bytes,sizeof bytes);
            assert(size>0 && decode(bytes,size,view));
            assert(view.state.generator==id && view.state.fullSeed()==A);
            for (int k=0;k<8;++k) {
                int x=(k*21)%128,y=(k*43)%128;
                Tile tile{};
                initial::Cell cell{};
                assert(raw.read(spec,x,y,cell));
                assert(initial::handheldRegion(A,Surface,x,y,tile,id) && tile==cell.tile);
                assert(initial::handheldTile(A,Surface,x-64,y-64,tile,id));
            }
        }
    }
    assert(!client.startSeeded(A,102));
    puts("PASS 40 presets, seed and generator wire round trips, alternating cached regions");
    printf("PASS full generator key, %d terrain checks, %d differing on high seed bits, new-world edit survives join; future IDs, mismatched and truncated saves rejected.\n", matched,distinct);
}
