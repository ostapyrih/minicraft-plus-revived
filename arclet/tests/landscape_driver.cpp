#include "domain/landscape.h"
#include <iostream>
using namespace play;
struct R {
    unsigned a, b, calls = 0;
    static unsigned roll(void *p, unsigned n) {
        auto &r = *static_cast<R *>(p);
        if (n != 2)
            std::abort();
        return r.calls++ ? r.b : r.a;
    }
};
int main() {
    const Tile tiles[] = {dirt, hole, water, lava, rawobsidian, obsidian};
    auto id = [&](Tile t) {
        for (int i = 0; i < 6; i++)
            if (tiles[i] == t)
                return i;
        return -1;
    };
    int src, axis, sign, w, e, n, s;
    while (std::cin >> src >> axis >> sign >> w >> e >> n >> s) {
        if (src >= 6) {
            auto item = bucketFor(tiles[w]);
            std::cout << (item == Iemptybucket   ? 0
                          : item == Iwaterbucket ? 1
                          : item == Ilavabucket  ? 2
                                                 : -1)
                      << "\n";
            continue;
        }
        FluidCross c{tiles[src], tiles[w], tiles[e], tiles[n], tiles[s]};
        R rng{unsigned(axis), unsigned(sign)};
        auto result = flowTick(c, {&rng, R::roll});
        std::cout << result << " " << rng.calls << " " << id(c.west) << " " << id(c.east) << " "
                  << id(c.north) << " " << id(c.south) << "\n";
    }
}
