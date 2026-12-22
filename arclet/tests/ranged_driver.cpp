#include "domain/archery.h"
#include <cstdio>
int main() {
    int k, a, p, d, r;
    while (scanf("%d%d%d%d%d", &k, &a, &p, &d, &r) == 5) {
        bool gone = r != 0;
        int out = k ? play::knightEntityDamage(a, p, d, gone) : play::mobEntityDamage(d);
        printf("%d %d\n", out, int(gone));
    }
}
