#include "coop/wire.h"
#include <cassert>
#include <cstdio>

using namespace coop;

int main() {
    Session room;
    room.open(256);
    for (unsigned i = 0; i < 4; ++i) assert(room.join(i, 100 + i));
    uint8_t bytes[MAX_IMAGE];
    View view;
    int legacy = encode(room, bytes, MAX_IMAGE);
    assert(legacy > 0 && bytes[0] == BASE_IMAGE && decode(bytes, legacy, view));
    for (auto &p : view.players) assert(!p.pixelX && !p.pixelY);
    for (int i = 0; i < 4; ++i) {
        assert(room.cmd(i, 1, Action(Left + i), 3));
        assert(!room.cmd(i, 1, Action(Left + i), 3));
        assert(!room.cmd(i, 2, Action(Left + i), 4));
    }
    int size = encode(room, bytes, MAX_IMAGE);
    assert(size == legacy + 5 && bytes[0] == WALK_IMAGE);
    assert(!encode(room, bytes, size - 1));
    size = encode(room, bytes, MAX_IMAGE);
    for (int n = 0; n < size; ++n) assert(!decode(bytes, n, view));
    assert(decode(bytes, size, view));
    assert(view.players[0].pixelX == -3 && view.players[1].pixelX == 3);
    assert(view.players[2].pixelY == -3 && view.players[3].pixelY == 3);
    bytes[5] = WALK_IMAGE;
    assert(!decode(bytes, size, view));
    room.players[1].pixelX = 8;
    assert(!encode(room, bytes, MAX_IMAGE));
    room.players[1].pixelX = 7;

    Publisher pub;
    Subscriber sub;
    uint8_t packet[230];
    for (int i = 0; i < MAX_PAGE && !sub.view.rev; ++i) {
        int n = pub.next(room, packet);
        assert(n > 0);
        sub.recv(packet, n);
    }
    assert(sub.view.rev == room.rev && sub.view.players[1].pixelX == 7);
    State selected{};
    assert(sub.view.forSeat(2, selected) && selected.pixelY == -3 && selected.pixelX == 0);

    // Check negative coordinate ownership and a wall touched only by a corner.
    Game g{};
    g.start(256);
    for (auto &m : g.s.mobs) m.hp = 0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            assert(set(g.s, x, y, 0, x == 1 && y == -1 ? rock : grass));
    for (int i = 0; i < 9; ++i) assert(g.walk(0,-1));
    assert(g.s.y == -1 && g.s.pixelY == 7);
    for (int i = 0; i < 3; ++i) assert(g.walk(0,1));
    assert(g.s.y == 0 && g.s.pixelY == -6);
    for (int i = 0; i < 3; ++i) assert(g.walk(1,0));
    assert(!g.walk(1,0) && g.s.pixelX == 3);
    assert(g.walk(0,1) && g.walk(1,0));
    auto &animal=room.g.s.mobs[0];
    animal={-1,2,Surface,Sheep,8};
    animal.kindClock=9; animal.slimeHeading=0x78; animal.slimeWander=0x58;
    size=encode(room,bytes,MAX_IMAGE);
    assert(size>0 && decode(bytes,size,view));
    const auto &loaded=view.state.mobs[0];
    assert(loaded.offsetX()==-8 && loaded.offsetY()==7 && loaded.gait()==0x58 && loaded.kindClock==9);
    assert(!decode(bytes,size-1,view));
    g.start(256);
    for(int x=-1;x<=2;++x)assert(set(g.s,x,0,0,grass));
    auto &cow=g.s.mobs[0];
    cow={1,0,Surface,Cow,10};
    cow.slimeHeading=5;
    for(int i=0;i<12;++i)assert(g.walk(1,0));
    assert(!g.walk(1,0));
    assert(g.action() && cow.hp<10 && cow.x==1 && cow.offsetX()==5);
    for(int i=0;i<6;++i)g.tick();
    assert(!cow.kx && cow.hurtTime==4 && cow.x==1 && cow.offsetX()==5);
    puts("PASS walk offsets, truncation, revision, seats, negative coordinates and corner collision");
}
