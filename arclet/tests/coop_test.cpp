#include "collect_fixture.h"
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
// Receiving a world snapshot replaces State, not the renderer-owned Game/cache. This is
// the same path used by a nearby guest who played a different local map first.
static void guestWorldSwitch() {
    Game handheld;
    handheld.start(256);
    int x=64, y=57;
    unsigned remoteSeed=65793;
    while (x<270 && natural(256,x,y,Surface)==natural(remoteSeed,x,y,Surface)) ++x;
    assert(x<270 && handheld.tile(x,y,Surface)==natural(256,x,y,Surface));
    Session host;
    host.open(remoteSeed);
    assert(host.join(1,556));
    uint8_t bytes[MAX_IMAGE];
    int n=encode(host,bytes,sizeof bytes);
    View remote;
    assert(n>0 && decode(bytes,n,remote) && remote.forSeat(1,handheld.s));
    assert(handheld.tile(x,y,Surface)==host.g.tile(x,y,Surface));
    // Joining world A again must also invalidate cached B, even after an unrelated lookup.
    handheld.cache.read(remoteSeed,x,y+1,IronCave);
    handheld.s.seed=256;
    assert(handheld.tile(x,y,Surface)==natural(256,x,y,Surface));
}
int main(){guestWorldSwitch();Session s;s.open(0x100);assert(s.join(0,100)&&s.join(1,200)&&s.join(2,300)&&s.join(3,400));assert(!s.join(4,500)&&!s.join(0,500));
 uint8_t pkt[230]{};auto run=[&](unsigned seat,uint32_t seq,Action a,int arg=0){return applyPacket(s,seat,pkt,commandPacket(pkt,seq,a,arg));};
 assert(run(0,1,Down)&&run(1,1,Down));for(unsigned i=2;i<=5;i++)assert(run(0,i,Use));
 assert(run(1,2,Use));assert(!s.players[1].items[Iwood] && s.g.s.ground.count);collectFixture(s,1);auto gain=s.players[1].items[Iwood];assert(gain>0&&s.players[0].items[Iwood]==0&&s.g.tile(0,2,0)==grass);
 assert(!run(1,2,Use)&&!run(1,4,Use)&&!run(1,3,Place,250)&&s.players[1].items[Iwood]==gain);
 s.leave(1);assert(!run(1,3,Craft,2));assert(s.join(1,200));assert(run(1,3,Craft,2)&&s.players[1].items[Iplank]==2);
 Publisher pub;Subscriber sub;uint8_t pages[MAX_PAGE][230];int ns[MAX_PAGE];ns[0]=pub.next(s,pages[0]);int count=(pub.length+CHUNK-1)/CHUNK;
 for(int i=1;i<count;i++)ns[i]=pub.next(s,pages[i]);for(int i=count-1;i>=1;i--)assert(!sub.recv(pages[i],ns[i]));
 assert(!sub.view.rev);assert(sub.recv(pages[0],ns[0]));assert(sub.view.rev==s.rev&&sub.view.players[1].items[Iplank]==2&&sub.view.players[0].items[Iwood]==0);
 assert(!sub.recv(pages[0],ns[0]));State local;assert(sub.view.forSeat(1,local)&&local.items[Iwood]==gain-1&&local.edits[findEdit(local,0,2,0)].tile==grass);
 puts("PASS 4 seats; shared tree, single recipient, duplicate/gap rejection, craft, account reconnect, reordered snapshot and same revision.");}
