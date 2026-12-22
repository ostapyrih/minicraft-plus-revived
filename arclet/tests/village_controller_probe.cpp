// Read-only observer of real Studio saves. Rejected/available transfers are exercised
// on a disposable decoded copy only; the probe never creates or writes any named save.
#include "domain/chests.h"
#include "storage/local_roster.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace coop;
constexpr uint64_t Solo = 0x80000001000004beull, Room = 0x8000000100000707ull;
View readView(const char *file) {
    auto *f = fopen(file, "rb");
    uint8_t bytes[KEEP_IMAGE + 2];
    assert(f && fread(bytes, 1, sizeof bytes, f) == sizeof bytes && fgetc(f) == EOF);
    fclose(f);
    unsigned n = bytes[0] + bytes[1]*256;
    View v; assert(n && n<=KEEP_IMAGE && decode(bytes+2,n,v));
    for (auto &c:v.state.chests) assert(!c.anchor); // no crafted slots occupied
    return v;
}
void stock(const View &v,int y,int torches,int strings,int books) {
    Game g; g.s=v.state;v.players[0].apply(g.s);
    // Inspect the natural contents at this coordinate without altering the observed map.
    g.s.x=2;g.s.y=y;g.s.depth=Surface;g.s.dx=1;g.s.dy=0;
    assert((g.tile(3,y,Surface)==chesttile) == bool(torches+strings+books));
    for(int id=0;id<ITEM_COUNT;++id) {
        auto before=g.s.items[id]; unsigned got=0;
        while(transferItem(g,Item(id),true)) assert(++got<=255);
        unsigned want=id==Itorch?torches:id==Istring?strings:id==Ibook?books:0;
        assert(got==want && g.s.items[id]==before+got);
    }
}
int main(int argc,char **argv){
    if(argc==2 && !strcmp(argv[1],"ids")){printf("%d %d %d %d\n",Itorch,Istring,Ibook,ITEM_COUNT);return 0;}
    assert(argc>=3);auto v=readView(argv[2]);auto &s=v.state;
    const auto &p=v.players[0];
    if(!strcmp(argv[1],"v2")) {
        assert(s.generator==2 && s.fullSeed()==Solo && !p.x && !p.y);
        stock(v,-2,0,0,0);return 0;
    }
    if(!strcmp(argv[1],"solo")) {
        assert(argc==4 && s.generator==3 && s.fullSeed()==Solo);
        unsigned stage=atoi(argv[3]); assert(stage<5);
        assert(p.x==(stage==4?1:2) && p.y==-2 && p.depth==Surface && p.dx==(stage==4?-1:1) && p.dy==0);
        int expectedTorches[]={0,1,1,2,1},expectedStrings[]={0,0,1,1,1};
        assert(p.items[Itorch]==expectedTorches[stage] && p.items[Istring]==expectedStrings[stage]);
        stock(v,-2,stage==0?2:stage<3?1:0,stage<2,0);
        if(stage==4){Game g;g.s=s;assert(g.tile(0,-2,Surface)==torch);}
        return 0;
    }
    const bool moved=!strcmp(argv[1],"room-moved");
    if(moved || !strcmp(argv[1],"room")) {
        assert(s.generator==3 && s.fullSeed()==Room);
        bool seen[4]{};unsigned total=0;
        for(unsigned i=0;i<4;i++){
            assert(v.map[i]<4 && !seen[v.map[i]]);seen[v.map[i]]=true;
            auto &a=v.players[v.map[i]];
            fprintf(stderr,"seat %u player %u: (%d,%d), ack %u, books %u\n",i,v.map[i],a.x,a.y,a.ack,a.items[Ibook]);
            const bool walked=moved && i==0;
            assert(a.x==2 && a.y==(walked?1:2) && a.dx==(walked?0:1) && a.dy==(walked?-1:0) && a.depth==Surface && a.ack==6);
            total+=a.items[Ibook];
        }
        assert(total==1);stock(v,2,0,0,0);
        // Replay each already-acknowledged command against its restored authority. This
        // is separate from the real four controller presses, never packet injection.
        Session replay;localroster::loadDiskRoster(v,replay);
        uint8_t a[KEEP_IMAGE],b[KEEP_IMAGE];int n=encode(replay,a,KEEP_IMAGE);
        assert(n>0);
        for(unsigned i=0;i<4;++i)assert(!replay.cmd(i,6,Withdraw,Ibook));
        assert(encode(replay,b,KEEP_IMAGE)==n && !memcmp(a,b,n));
        // Actual persisted state, new room with every guest on a different seat.
        // Old command receipts belong to the characters, not the radio seats.
        Session rebound;localroster::startHost(replay,v.state,rebound);
        assert(rebound.join(0,localroster::key(0)));
        for(unsigned i=1;i<4;i++)assert(localroster::bind(rebound,i,1+i%3));
        for(unsigned i=0;i<4;i++){
            auto who=rebound.seatMap[i];assert(rebound.players[who].ack==6);
            assert(!rebound.cmd(i,6,Withdraw,Ibook));
            assert(rebound.cmd(i,7,Withdraw,Ibook)); // empty target still ACKs the fresh command
            assert(rebound.players[who].items[Ibook]==v.players[who].items[Ibook]);
        }
        return 0;
    }
    return 2;
}
