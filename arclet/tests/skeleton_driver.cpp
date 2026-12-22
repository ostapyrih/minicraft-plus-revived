#include "domain/skeleton.h"
#include <cstdio>
using namespace play;
int main() {
    int mode, a, b, c, d, e;
    while (scanf("%d%d%d%d%d%d", &mode, &a, &b, &c, &d, &e) == 6) {
        if (mode == 0) {
            bool fired = skeletonClock(a, 83, b == 4, int64_t(c) * c + int64_t(d) * d);
            printf("%d %d\n", a, fired);
        } else {
            auto loot = skeletonDrops(Difficulty(a), b, c);
            printf("%u %u %u\n", loot.bone, loot.arrows, loot.books);
        }
    }
}
