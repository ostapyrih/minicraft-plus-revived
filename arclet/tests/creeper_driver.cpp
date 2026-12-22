#include "domain/creeper.h"
#include <iostream>
using namespace play;
struct Draw {
    unsigned val;
    int bound = -1;
};
unsigned roll(void *c, unsigned n) {
    auto &d = *static_cast<Draw *>(c);
    d.bound = n;
    return d.val % n;
}
int main() {
    char op;
    int k, p, creative, dx, dy, rank, diff, rollValue;
    while (std::cin >> op >> k >> p >> creative >> dx >> dy >> rank >> diff >> rollValue) {
        uint8_t c = k;
        int hurt = 0, sound = 0, dead = 0, tiles = 0, loot = 0, stopped = 0;
        Draw r{unsigned(rollValue)};
        if (op == 'T') {
            auto a = tickFuse(c, p && dx > -4 && dx < 4 && dy > -4 && dy < 4, creative);
            stopped = a != FuseResult::Idle;
            if (a == FuseResult::Burst) {
                sound = 2;
                dead = 1;
                tiles = (2 * rank + 1) * (2 * rank + 1);
                if (dx >= -rank && dx <= rank && dy >= -rank && dy <= rank)
                    hurt = creeperDamage(rank, dx, dy, Difficulty(diff));
            }
        } else if (op == 'C') {
            hurt = touchCreeper(c, p, creative);
            if (!k && c)
                sound = 1;
        } else {
            loot = creeperLoot(c != 0, Difficulty(diff), {&r, roll});
            dead = 1;
        }
        std::cout << int(c) << ' ' << hurt << ' ' << sound << ' ' << dead << ' ' << tiles << ' ' << loot
                  << ' ' << stopped << ' ' << r.bound << '\n';
    }
}
