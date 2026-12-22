#include "domain/zombie.h"
#include "domain/farming.h"
#include <iostream>
using namespace play;
struct Tape {
    unsigned value[5], n = 0;
};
unsigned roll(void *p, unsigned n) {
    auto &r = *static_cast<Tape *>(p);
    std::cout << n << ":";
    return r.value[r.n++] % n;
}
int main() {
    unsigned mode, d;
    Tape t{};
    while (std::cin >> mode >> d >> t.value[0] >> t.value[1] >> t.value[2] >> t.value[3] >> t.value[4]) {
        t.n = 0;
        RandomDraw rng{&t, roll};
        if (!mode) {
            auto z = zombieDrops(Difficulty(d), rng);
            std::cout << " " << z.cloth << " " << z.iron << " "
                      << (z.clothes == ITEM_COUNT ? 0 : z.clothes - Igreenclothes + 1) << " " << z.potato;
        } else {
            auto y = cropYield((d >> 1) & 1, t.value[4], d & 1, rng);
            std::cout << " " << y.seeds << " " << y.produce << " " << y.baseScore << " " << y.soil;
        }
        std::cout << "\n";
    }
}
