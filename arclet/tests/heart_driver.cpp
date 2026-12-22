#include "domain/health.h"
#include <cstdio>
int main() {
    int t, h, n, c;
    while (scanf("%d%d%d%d", &t, &h, &n, &c) == 4) {
        uint8_t tiers = t, hp = h;
        uint16_t count = n;
        auto out = play::useHeart(tiers, hp, count, c);
        printf("%d %d %d %d %d\n", out == play::HeartUse::Used, hp, 5 * tiers, count,
               out == play::HeartUse::AtLimit);
    }
}
