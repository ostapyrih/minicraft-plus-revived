#include "coop/wire.h"
#include <cassert>
#include <cstdio>
using namespace coop;
// Independent native oracle: four connected actors, a fresh world and four empty inventories.
int main(int argc, char **args) {
    assert(argc == 2);
    printf("wire %u\n", unsigned(WIRE));
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++)
        assert(s.join(i, 100 + i));
    auto issue = [&](unsigned i, Action a, unsigned arg = 0) {
        auto seq = s.players[i].ack + 1;
        assert(s.cmd(i, seq, a, arg));
        printf("%u %u %u %u\n", i, seq, a, arg);
    };
    issue(0, Down);
    for (int i = 0; i < 32 && s.g.tile(0, 2, Surface) == tree; i++)
        issue(0, Use);
    assert(s.players[0].items[Iacorn] && s.g.tile(0, 2, Surface) == grass);
    issue(0, Place, Iacorn);
    assert(s.g.tile(0, 2, Surface) == treesapling);
    issue(1, Down);
    issue(1, Down);
    for (unsigned i = 0; i < 135; i++)
        issue(2 + i % 2, (i / 2) % 2 ? Left : Right);
    Publisher pub;
    TileWindow regions[4];
    uint8_t packet[230];
    auto step = [&]() {
        s.advance(6);
        assert(pub.nextWorld(s,regions,packet)>0);
    };
    for(int i=0;i<80;i++){step();puts("tick");}
    while(pub.page){step();puts("tick");}
    assert(s.players[1].x == 0 && s.players[1].y == 2 && plotAt(s.g.s, 0, 2, Surface)->data == 110);
    assert(s.g.tile(0, 2, Surface) == treesapling);
    issue(1, Up);
    step();
    assert(s.g.tile(0, 2, Surface) == tree && !plotAt(s.g.s, 0, 2, Surface));
    auto *f = fopen(args[1], "wb");
    assert(f);
    for(int i=0;i<2;++i){
        if(i) step();
        assert(fwrite(pub.bytes,pub.length,1,f));
        while(pub.page) step();
    }
    fclose(f);
}
