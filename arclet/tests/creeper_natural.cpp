#include "coop/wire.h"
#include "domain/skeleton.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace coop;
// Independent native replay oracle for the real WASM host: only public Session commands, no injected state.
int main(int argc, char **argv) {
    assert(argc == 2);
    struct Input {
        unsigned seat, seq, op;
    };
    for (unsigned attempt = 0; attempt < 20; attempt++) {
        std::vector<Input> inputs;
        Session s;
        s.open(0x100);
        for (unsigned i = 0; i < 4; i++)
            assert(s.join(i, 100 + i));
        auto issue = [&](unsigned seat, Action op) {
            auto seq = s.players[seat].ack + 1;
            assert(s.cmd(seat, seq, op));
            inputs.push_back({seat, seq, op});
        };
        // Change only ordinary control timing; failed deterministic routes are never sent to the server.
        for (unsigned j = 0; j < attempt; j++) {
            issue(1, Down);
            issue(1, Up);
        }
        for (unsigned seat = 0; seat < 4; seat++) {
            issue(seat, Right);
            issue(seat, Use);
        }
        bool seen = false;
        for (unsigned step = 0; step < 2300; step++) {
            auto &g = s.g;
            auto &idle = s.players[0];
            auto &active = s.players[1];
            int ready = -1;
            for (unsigned k = 0; k < MAX_MOBS; k++) {
                const auto &m = g.s.mobs[k];
                if (m.hp && m.kind == Creeper)
                    seen = true;
                if (m.hp && m.kind == Creeper && m.kindClock > 0 && m.kindClock <= 4 &&
                    m.depth == idle.depth && abs(int(m.x) - idle.x) <= 1 && abs(int(m.y) - idle.y) <= 1)
                    ready = k;
            }
            auto hp = idle.hp;
            unsigned previous = g.s.count;
            const int x = active.x, y = active.y;
            Action a = (step % 2 == 0 ? Right : Left);
            if (y != idle.y)
                a = y < idle.y ? Down : Up;
            else if (x > idle.x + 1 || x < idle.x)
                a = x > idle.x + 1 ? Left : Right;
            issue(1, a);
            if (seen && ready >= 0 && !g.s.mobs[ready].hp && idle.hp < hp && g.s.count > previous) {
                bool crater = false;
                for (unsigned i = previous; i < g.s.count; i++)
                    if (g.s.edits[i].tile == hole)
                        crater = true;
                if (!crater)
                    continue;
                for (auto &p : s.players)
                    assert(!p.items[Igunpowder]);
                uint8_t bytes[MAX_IMAGE];
                int n = encode(s, bytes, sizeof bytes);
                auto *f = fopen(argv[1], "wb");
                assert(n && f && fwrite(bytes, n, 1, f));
                fclose(f);
                for (auto row : inputs)
                    printf("%u %u %u 0\n", row.seat, row.seq, row.op);
                fprintf(stderr,
                        "Natural lit Creeper detonated next to stationary seat 0 on seat 1 command, %u world "
                        "turns, HP "
                        "%u -> %u.\n",
                        g.s.turn, hp, idle.hp);
                return 0;
            }
        }
    }
    fprintf(stderr, "No naturally spawned Creeper detonation on the tested paths.\n");
    return 1;
}
