#include "domain/farming.h"
#include <cstdio>
using namespace play;
int main() {
    unsigned mode, age, occupied;
    while (std::scanf("%u%u%u", &mode, &age, &occupied) == 3) {
        auto change = mode ? hurtSapling() : tickSapling(age, occupied);
        std::printf("%d %d %u\n", change.handled,
                    change.tile == world::treesapling ? 0
                    : change.tile == world::tree      ? 1
                                                      : 2,
                    change.age);
    }
}
