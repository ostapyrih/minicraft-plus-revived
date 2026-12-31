#include "storage/local_roster.h"
#include <cassert>
#include <cstdio>
using namespace localroster;
static void roundtrip(const Session &s, View &v) {
    uint8_t bytes[KEEP_IMAGE];
    int n = encode(s, bytes, sizeof bytes);
    assert(n > 0 && decode(bytes, n, v));
}
int main(int argc, char **argv) {
    if (argc==3) {
        uint8_t bytes[KEEP_IMAGE];
        View v{};
        assert(argv[1][0]=='-' && argv[2][0]=='-');
        size_t n=fread(bytes,1,sizeof bytes,stdin);
        assert(decode(bytes,n,v));
        for(auto seat:v.map) printf("%u ",unsigned(seat));
        puts("");
        for(const auto &p:v.players) {
            printf("%d %d %d %d %d %d %d %d %d %u",p.x,p.y,p.dx,p.dy,p.depth,
                   p.hp|(p.hearts<<5),p.steps,p.hunger,p.stamina,unsigned(p.ack));
            for(auto item:p.items) printf(" %u",unsigned(item));
            puts("");
        }
        return 0;
    }
    Session saved;
    saved.open(256);
    if (argc == 2) { // Studio input fixture only: place two trees; never seed anyone's inventory or identity.
        assert(set(saved.g.s, 1, 0, 0, grass) && set(saved.g.s, 2, 0, 0, tree));
        uint8_t bytes[2 + KEEP_IMAGE]{};
        int n = encode(saved, bytes + 2, KEEP_IMAGE);
        assert(n > 0);
        bytes[0] = n & 255;
        bytes[1] = n >> 8;
        auto f = fopen(argv[1], "wb");
        assert(f && fwrite(bytes, sizeof bytes, 1, f) == 1 && fclose(f) == 0);
        return 0;
    }
    View unclaimed{};
    assert(!hasGuestProfile(unclaimed));
    unclaimed.map[1] = 3;
    assert(hasGuestProfile(unclaimed)); // Old mapped actor that never moved.
    unclaimed.map[1] = 255;
    unclaimed.players[2].home = {1, 2, true};
    assert(hasGuestProfile(unclaimed)); // Old disconnected guest with only a durable respawn.
    assert(saved.join(0, key(0)) && bind(saved, 1, New));
    saved.players[0].ack = 9;
    saved.players[1].items[Iplank] = 5;
    saved.players[1].ack = 17;
    saved.players[1].home = {7, 9, true};
    saved.g.s.bedVotes = 2;
    saved.leave(1);
    assert(!saved.g.s.bedVotes);
    assert(reserved(saved, 1) && saved.seatMap[1] == 255);
    auto disk = saved;
    markDiskRoster(disk);
    View v;
    roundtrip(disk, v);
    // Typical persisted map as well as a displaced older actor with no mapped seat.
    for (int legacy = 0; legacy < 2; legacy++) {
        if (legacy)
            v.map[1] = 255;
        Session load, room;
        assert(hasGuestProfile(v));
        loadDiskRoster(v, load);
        load.g.s.bedVotes = 3; // Simulate cold restart from an in-progress vote.
        startHost(load, load.g.s, room);
        assert(!room.g.s.bedVotes && room.players[1].home.set && room.players[1].home.x == 7);
        for (auto m : room.seatMap)
            assert(m == 255);
        assert(room.players[0].ack == 9 && room.join(0, key(0)) && reserved(room, 1));
        assert(!room.cmd(1, 18, Right) && bind(room, 1, New));
        assert(room.seatMap[1] == 2 && !room.players[2].items[Iplank] && room.players[1].ack == 17);
        assert(!bind(room, 1, 1) && !bind(room, 2, 2));
        assert(bind(room, 2, 1) && room.seatMap[2] == 1 && room.players[1].items[Iplank] == 5);
        assert(!room.cmd(2, 1, Right) && room.cmd(2, 18, Right));
        assert(bind(room, 3, New));
        room.leave(3);
        assert(!bind(room, 3, New) && nextChoice(room, Deny, -1) == 3);
        room.leave(2);
        auto d = room;
        markDiskRoster(d);
        roundtrip(d, v);
        assert(room.seatMap[2] == 255 && room.seatMap[3] == 255 && v.map[1] == 2 && v.map[2] == 1 &&
               v.map[3] == 3);
        // Return original view for next migration subcase.
        roundtrip(disk, v);
    }
    puts("PASS cold host preserves actors; seat reuse cannot claim saved profile; explicit rebinding, "
         "capacity, disconnect, migration.");
}
