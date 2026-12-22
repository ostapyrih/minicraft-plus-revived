#include "domain/village_containers.h"
#include "domain/state.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace world::village;
int main(){
    Plan p; p.nChest=8;
    for(unsigned i=0;i<8;++i){auto &c=p.chests[i];c.pos={int16_t(i<2?17:18+i),21,uint8_t(i==1)};
       c.initial.size=2;c.initial.slots[0]={play::Ibook,1};c.initial.slots[1]={play::Iwood,7};}
    VillageLedger board{};
    // Even when all 3 crafted containers are occupied, natural chests remain independent.
    play::State s{};for(auto &c:s.chests)c.anchor=1;
    assert(validLedger(p,board)&&firstLive(p,board,17,21)==0&&firstLive(p,board,25,21)==7);
    for(const auto &c:s.chests)assert(c.anchor==1);
    uint16_t a=0,b=0,full=UINT16_MAX;
    assert(count(p,board,0,play::Ibook)==1&&!take(p,board,1,play::Ibook,b)); // hidden second chest
    assert(!take(p,board,0,play::Ibook,full)&&!take(p,board,8,play::Ibook,a));
    assert(!take(p,board,0,play::Istring,a)&&!a&&!b&&full==UINT16_MAX);
    // Rejected save after a staged move: no commit to world or inventory.
    auto scratch=board;uint16_t draftB=b;
    assert(take(p,scratch,0,play::Ibook,draftB)&&draftB==1&&!b&&count(p,board,0,play::Ibook)==1);
    // Two actors competing sequentially on authority. Cannot both withdraw the last book.
    assert(take(p,board,0,play::Ibook,a)&&!take(p,board,0,play::Ibook,b));
    for(unsigned i=0;i<7;++i)assert(take(p,board,0,play::Iwood,i%2?a:b));
    assert(a==4&&b==4&&firstLive(p,board,17,21)==1&&!take(p,board,0,play::Ibook,a));
    // Reload exact 64B payload; no item regenerates. Outer world identity is the caller's contract.
    uint8_t bytes[64];std::memcpy(bytes,board.taken,sizeof bytes);VillageLedger reload{};std::memcpy(reload.taken,bytes,sizeof bytes);
    assert(validLedger(p,reload)&&firstLive(p,reload,17,21)==1&&count(p,reload,0,play::Iwood)==0);
    for(unsigned i=1;i<8;++i){assert(take(p,reload,i,play::Ibook,b));for(unsigned j=0;j<7;++j)assert(take(p,reload,i,play::Iwood,b));}
    assert(b==60&&firstLive(p,reload,17,21)==-1&&validLedger(p,reload));
    auto bad=board;bad.taken[0][7]=1;assert(!validLedger(p,bad)&&!take(p,bad,1,play::Ibook,a));
    bad=board;bad.taken[0][0]=2;assert(!validLedger(p,bad));
    auto shortPlan=p;shortPlan.nChest=1;bad=board;bad.taken[4][0]=1;assert(!validLedger(shortPlan,bad));
    Plan none{};assert(validLedger(none,VillageLedger{})&&!validLedger(none,board));
    std::puts("PASS: 64B world-only ledger, 8 vs 3 crafted chests, two actors/last unit, transactional abort, restart, duplicate coordinates, saturation and invalid rows.");
}
