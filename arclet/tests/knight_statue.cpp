#include "domain/knight.h"
#include <cstdio>
int main() {
    unsigned touches, active, health;
    while (scanf("%u %u %u", &touches, &active, &health) == 3) {
        auto z = play::touchStatue(touches, active, health);
        printf("%d %u %d %u %d\n", z.handled, touches, z.remove, z.spawnHealth, int(z.notice));
    }
}
