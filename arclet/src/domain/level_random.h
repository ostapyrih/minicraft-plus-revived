#pragma once
#include <stdint.h>
namespace world {
// Java's level-generation RNG; only used to reproduce game-world decisions.
class LevelRandom {
    uint64_t v;
    uint32_t bits(unsigned n);
public:
    explicit LevelRandom(uint64_t seed);
    uint64_t nextLong();
    double nextDouble();
    int bound(uint32_t n);
    int diff(int n);
};
}
