#include "domain/armor.h"
#include <cstdio>
int main() {
    unsigned want, old, hp, buff, imm, creative, energy;
    int count, st;
    while (scanf("%u %u %u %u %u %d %d %u %u", &want, &old, &hp, &buff, &imm, &count, &st, &creative,
                 &energy) == 9) {
        play::Armor a{uint8_t(old), uint8_t(hp), uint8_t(buff), uint8_t(imm)};
        bool ok = play::equipArmor(a, count, st, want, creative, energy);
        printf("%d %d %d %u %u %u %u\n", ok, count, st, a.rank, a.points, a.buffer, a.invuln);
    }
}
