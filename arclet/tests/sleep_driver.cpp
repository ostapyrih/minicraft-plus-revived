#include "domain/sleep.h"
#include <cstdio>
int main() {
    unsigned in, t, old;
    while (scanf("%u%u%u", &in, &t, &old) == 3) {
        auto r = play::bedPermission(in, t, old);
        printf("%d %d\n", r.allowed, r.remainingSeconds);
    }
}
