#include "domain/chests.h"
#include "domain/village_world.h"
#include "storage/local_import.h"
#include "fake_world_services.h"
using namespace coop;
static constexpr uint64_t seed=0x8000000100000707ULL;
static constexpr Key key{101,60};
static void pose(Actor &a){ a.x=3;a.y=1;a.dx=0;a.dy=1; }
static void identityAndOverlay(){
    Game g;assert(g.startSeeded(seed,3));auto &s=g.s;
    assert(!g.startSeeded(0,4)&&s.fullSeed()==seed&&s.generator==3);
    const auto *p=village::planFor(seed);assert(p);
    int i=villageChestAt(s,3,2,Surface);
    assert(i>=0&&p->chests[i].initial.size==1&&p->chests[i].initial.slots[0].item==Ibook);
    assert(g.tile(3,2,Surface)==chesttile && villageChestAt(s,3,2,IronCave)==-1);
    // Edits, compact patches, and authored landmarks always resolve before natural furniture.
    assert(set(s,3,2,Surface,workbench)&&g.tile(3,2,Surface)==workbench);
    assert(g.startSeeded(seed,3)&&recordHarvestChange(s,3,2,Surface,dirt)&&g.tile(3,2,Surface)==dirt);
    assert(g.startSeeded(seed,3));g.starter.build(s.seed);g.starter.put(3,2,Surface,rock);
    assert(g.tile(3,2,Surface)==rock);
    g.starter.ready=false;assert(g.tile(3,2,Surface)==chesttile);
    // All manufactured chests and all normal edit slots occupied: natural loot uses neither.
    for(int k=0;k<int(MAX_CHESTS);k++)assert(placeChest(g,12+k,12));
    while(s.count<MAX_EDITS)assert(set(s,s.count+111,180,Surface,grass));
    s.x=3;s.y=1;s.dy=1;s.dx=0;
    s.items[Ibook]=UINT16_MAX;auto before=s.villages;
    assert(!transferItem(g,Ibook,true)&&!memcmp(&before,&s.villages,sizeof before)&&s.items[Ibook]==UINT16_MAX);
    s.items[Ibook]=0;assert(!transferItem(g,Istring,true)&&!transferItem(g,Ibook,false));
    assert(transferItem(g,Ibook,true)&&g.tile(3,2,Surface)!=chesttile&&s.items[Ibook]==1);
    assert(!transferItem(g,Ibook,true)&&s.count==MAX_EDITS&&valid(s));
    for(auto &c:s.chests)assert(c.anchor&&!countInChest(c,Ibook));
}
static void codec(Session &s){
    uint8_t bytes[MAX_IMAGE];View v,original;int n=encode(s,bytes,sizeof bytes);
    assert(n>0&&bytes[0]==VILLAGE_IMAGE&&bytes[1]==3&&decode(bytes,n,v));
    original=v;auto hi=s.g.s.seedHigh;
    assert(v.state.lamps.count==1&&v.state.lamps.entries[0].kind==Lamp::Gold&&v.players[0].heldLamp==Lamp::Wood);
    assert(v.state.fullSeed()==seed&&v.state.generator==3&&v.players[0].items[Ibook]==1);
    assert(!memcmp(&s.g.s.villages,&v.state.villages,sizeof v.state.villages));
    for(int len=n-1;len>=n-4;--len)assert(!decode(bytes,len,v));
    // Include mandatory row mask, nonempty column mask and nonzero count. No restoring lost supply.
    for(int offset=1;offset<=3;offset++){
        auto save=bytes[n-offset];bytes[n-offset]=0;assert(!decode(bytes,n,v));bytes[n-offset]=save;
    }
    bytes[n-1]=2;assert(!decode(bytes,n,v));bytes[n-1]=1; // only one book initially
    bytes[n-3]=128;assert(!decode(bytes,n,v)); // invent an 8th chest
    assert(!memcmp(&v.state.villages,&original.state.villages,sizeof v.state.villages));
    for(unsigned gen:{1u,2u,4u}){bytes[1]=gen;assert(!decode(bytes,n,v));}
    bytes[1]=3;for(unsigned schema:{21,22,23,24,26,29,31}){bytes[0]=schema;assert(!decode(bytes,n,v));}
    s.g.s.generator=2;assert(!valid(s.g.s)&&!encode(s,bytes,sizeof bytes));
    s.g.s.generator=3;s.g.s.villages.taken[7][7]=99;
    assert(!valid(s.g.s)&&!encode(s,bytes,sizeof bytes));s.g.s.villages.taken[7][7]=0;
    s.g.startSeeded(seed,2);
    n=encode(s,bytes,sizeof bytes);assert(bytes[0]==BASE_IMAGE&&bytes[1]==2&&decode(bytes,n,v));
    assert(v.state.seedHigh==hi&&v.state.generator==2);
    bytes[n]=0;assert(!decode(bytes,n+1,v));bytes[1]=3;assert(!decode(bytes,n,v));
}
static void copyAndConflict(){
    char path[]="/tmp/minicraft-village-cloud-XXXXXX";assert(mkdtemp(path));Local store{path};auto api=store.api();
    Session s;s.open(0);assert(s.g.startSeeded(seed,3));assert(s.join(0,777));pose(s.players[0]);s.players[0].heldLamp=Lamp::Wood;
    s.g.s.lamps.count=1;s.g.s.lamps.entries[0]={12,13,IronCave,Lamp::Gold};
    uint8_t file[MAX_IMAGE+2]{};int n=encode(s,file+2,MAX_IMAGE);
    file[0]=n&255;file[1]=n>>8;Model a,b;
    assert(importLocalCopy(api,key,7,LocalCopyIntent::CreateNewCopy,file,sizeof file,a)==Status::OK);
    assert(load(api,key,b)==Status::OK && a.session.g.s.fullSeed()==seed && b.session.g.s.generator==3);
    assert(a.session.join(3,key.owner)&&b.session.join(1,key.owner));
    store.failCAS=true;
    assert(apply(api,a,7,3,1,Withdraw,Ibook)==Status::Unavailable&&!a.session.players[0].items[Ibook]);
    assert(a.session.g.tile(3,2,Surface)==chesttile);store.failCAS=false;
    assert(apply(api,b,7,1,1,Withdraw,Ibook)==Status::OK&&b.session.players[0].items[Ibook]==1);
    assert(apply(api,a,7,3,1,Withdraw,Ibook)==Status::Conflict&&!a.session.players[0].items[Ibook]);
    Local fresh{path};Model loaded;assert(load(fresh.api(),key,loaded)==Status::OK);
    assert(loaded.session.join(2,key.owner)&&loaded.session.g.tile(3,2,Surface)!=chesttile);
    assert(apply(fresh.api(),loaded,7,2,1,Withdraw,Ibook)==Status::Replay);
    assert(apply(fresh.api(),loaded,7,2,1,Withdraw,Istring)==Status::Conflict);
    assert(loaded.session.players[0].items[Ibook]==1&&loaded.revision==2);
    unsigned long long id=key.owner;
    for(unsigned seat=0;seat<4;seat++)if(seat!=2){
        assert(loaded.session.join(seat,++id));auto ix=loaded.session.seatMap[seat];pose(loaded.session.players[ix]);
        assert(loaded.session.cmd(seat,1,Withdraw,Ibook) && loaded.session.players[ix].items[Ibook]==0);
    }
    uint8_t blob[CAP];Manifest m{};unsigned len=0;
    assert(Local::readHead(&fresh,key,m)==Status::OK&&m.generator==3&&m.seed==seed);
    assert(Local::blob(&fresh,key,m.blob,blob,CAP,len)==Status::OK);
    m.generator=2;assert(!persistent::decode(m,blob,len,a));m.generator=3;m.seed^=1ULL<<32;
    assert(!persistent::decode(m,blob,len,a));codec(loaded.session);fs::remove_all(path);
}
int main(){identityAndOverlay();copyAndConflict();puts("PASS opt-in village identity, Java book, overlay ordering, full storage/actor, no-mint, strict sparse schema, imported cloud CAS, replay and reopened seat reassignment (offline adapter).");}
