// Fixed world creation only; all four players walk from spawn using canonical commands.
#include "coop/wire.h"
#include <cstdio>
#include <cassert>
#include <initializer_list>
using namespace coop;
int main(){
    Session s;s.open(0x100);assert(s.g.startSeeded(0x8000000100000707ULL,3));
    for(unsigned i=0;i<4;i++)assert(s.join(i,100+i));
    auto command=[&](unsigned i,Action a,int arg=0){
        auto seq=s.players[i].ack+1;assert(s.cmd(i,seq,a,arg));printf("%u %u %u %d\n",i,seq,a,arg);
    };
    Action route[]={Down,Right,Right,Down,Right};
    for(auto a:route)for(unsigned i=0;i<4;++i)command(i,a);
    for(unsigned i=0;i<4;i++)assert(s.players[i].x+s.players[i].dx==3&&s.players[i].y+s.players[i].dy==2);
    for(unsigned i:{2u,0u,3u,1u})command(i,Withdraw,Ibook);
    for(unsigned i=0;i<4;i++)assert(s.players[i].items[Ibook]==(i==2));
    uint8_t b[MAX_IMAGE];int n=encode(s,b,MAX_IMAGE);assert(n>0);printf("SNAP ");
    for(int i=0;i<n;i++)printf("%02x",b[i]);puts("");
}
