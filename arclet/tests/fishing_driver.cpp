#include "domain/fishing.h"
#include <iostream>
using namespace play::fishing;
struct Rng {
    uint32_t seed;
    int calls = 0;
    static unsigned roll(void *p, unsigned n) {
        auto &r = *(Rng *)p;
        r.seed = 1664525u * r.seed + 1013904223u;
        ++r.calls;
        return (r.seed >> 8) % n;
    }
};
int main() {
    char op;
    while (std::cin >> op) {
        if (op == 'C') {
            unsigned level, idx;
            std::cin >> level >> idx;
            std::cout << threshold(idx, level);
        } else if (op == 'I') {
            unsigned lvl, prev, uses, act, ticks, water, swim;
            std::cin >> lvl >> prev >> uses >> act >> ticks >> water >> swim;
            Line l{uint8_t(act), uint8_t(prev), uint8_t(ticks)};
            bool out = cast(l, uses, lvl, water, swim);
            std::cout << out << " " << uses << " " << int(l.active) << " " << int(l.level) << " "
                      << int(l.ticks);
        } else if (op == 'D') {
            unsigned level, n, roll;
            std::cin >> level >> n >> roll;
            bool result = broken(n, level, roll);
            std::cout << result << " " << result;
        } else {
            unsigned level, seed;
            std::cin >> level >> seed;
            Rng rng{seed};
            Line l{1, uint8_t(level), 0};
            auto v = reel(l, {&rng, Rng::roll});
            std::cout << int(l.active) << " " << int(l.ticks) << " "
                      << (v.loot == Catch::none ? "-" : names[unsigned(v.loot)]) << " " << v.gotAway << " "
                      << (v.loot == Catch::rawfish) << " " << rng.calls;
        }
        std::cout << "\n";
    }
}
