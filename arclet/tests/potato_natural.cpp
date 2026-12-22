#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace coop;
// Only the second seat acts. Hunt naturally generated zombies in the starter cave; no seeded resources or
// enemies.
int main(int argc, char **argv) {
    assert(argc == 2);
    for (unsigned attempt = 0; attempt < 24; ++attempt) {
        std::vector<unsigned> route;
        Session s;
        s.open(256);
        for (int i = 0; i < 4; i++)
            assert(s.join(i, 100 + i));
        auto &g = s.g;
        auto &a = s.players[1];
        unsigned count = 0;
        auto cmd = [&](Action op) {
            auto seq = a.ack + 1;
            assert(s.cmd(1, seq, op));
            route.push_back(op);
            ++count;
        };
        constexpr int dx[] = {-1, 1, 0, 0}, dy[] = {0, 0, -1, 1};
        for (unsigned j = 0; j < attempt; j++) {
            cmd(Down);
            cmd(Up);
        }
        while (count < 5000 && !(a.items[Ipotato] && a.items[Icloth])) {
            if (a.depth == Surface) {
                if (a.x == 1 && a.y == 0 && a.dx == 1)
                    cmd(Use);
                else if (a.y)
                    cmd(a.y > 0 ? Up : Down);
                else if (a.x < 1)
                    cmd(Right);
                else if (a.x > 1)
                    cmd(Left);
                else
                    cmd(Right);
                continue;
            }
            int closest = 99999, fx = 0, fy = 0;
            for (auto &m : g.s.mobs)
                if (m.hp && m.depth == a.depth) {
                    auto dist = abs(m.x - a.x) + abs(m.y - a.y);
                    // Adjacent threats first, then prioritize zombies over other distant mobs.
                    if (m.kind != Zombie && dist > 1)
                        dist += 100;
                    if (dist < closest) {
                        closest = dist;
                        fx = m.x;
                        fy = m.y;
                    }
                }
            int d = -1;
            if (closest < 99999) {
                int x = fx - a.x, y = fy - a.y;
                if (abs(x) + abs(y) == 1 && x == a.dx && y == a.dy) {
                    cmd(Use);
                    continue;
                }
                if (x && (!y || (g.s.turn % 5)))
                    d = x > 0 ? 1 : 0;
                else if (y)
                    d = y > 0 ? 3 : 2;
                if (d >= 0 && abs(x) + abs(y) > 1 && !g.traversable(a.x + dx[d], a.y + dy[d]))
                    d = -1;
            }
            if (d < 0) {
                if (a.x < 0)
                    d = 1;
                else if (a.x > 5)
                    d = 0;
                else if (a.y > 2)
                    d = 2;
                else if (a.y < -2)
                    d = 3;
                else
                    d = (g.s.turn / 3) % 4;
            }
            cmd(Action(Left + d));
        }
        if (!(a.items[Ipotato] && a.items[Icloth]))
            continue;
        for (unsigned i = 0; i < route.size(); ++i)
            printf("1 %u %u 0\n", i + 1, route[i]);
        for (int i = 0; i < 4; i++)
            if (i != 1)
                assert(!s.players[i].items[Ipotato] && !s.players[i].items[Icloth]);
        uint8_t bytes[MAX_IMAGE];
        int n = encode(s, bytes, sizeof bytes);
        assert(n);
        auto *f = fopen(argv[1], "wb");
        assert(f && fwrite(bytes, n, 1, f));
        fclose(f);
        fprintf(stderr,
                "%u legal commands; seat 1 hunted naturally generated zombies, got %u cloth and a planting "
                "potato. Others got none.\n",
                count, a.items[Icloth]);
        return 0;
    }
    fprintf(stderr, "No natural potato and cloth from a matched legal hunt.\n");
    return 1;
}
