// Monotonic host wall time; do not report these numbers as ESP32 frame rates.
#include "domain/game.h"
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <vector>
using namespace play;
using Clock = std::chrono::steady_clock;
static uint64_t ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count();
}
static volatile uint64_t use;
int main() {
    // All coordinates miss the hand-authored starter. (8,8) lands in the last finite chunk.
    // Successive trials change seed, forcing a real rebuild; also reset the per-cell front cache.
    constexpr int M = 45, K = 50000;
    const char *names[] = {"surface", "iron", "gold", "gem", "sky", "dungeon"};
    uint64_t val[6][3][M]{}, start[M]{}, base = 0x8000000100000100ull;
    for (int rep = -3; rep < M; ++rep) {
        Game g{};
        auto ts = ns();
        g.startSeeded(base + rep);
        uint64_t t = ns() - ts;
        if (rep >= 0)
            start[rep] = t;
        for (int z = 0; z < 6; ++z) {
            g.cache.clear();
            ts = ns();
            auto v = g.tile(8, 8, z);
            t = ns() - ts;
            use += v;
            if (rep >= 0)
                val[z][0][rep] = t;
            // Each world-region query hits a warm bank but misses the 128-entry front cache.
            uint64_t sum = 0;
            ts = ns();
            for (int i = 0; i < K; ++i)
                sum += g.tile(8 + (i % 2) * 16, 8, z);
            t = ns() - ts;
            use += sum;
            if (rep >= 0)
                val[z][1][rep] = t / K;
            sum = 0;
            ts = ns();
            for (int i = 0; i < K; ++i)
                sum += g.tile(8, 8, z);
            t = ns() - ts;
            use += sum;
            if (rep >= 0)
                val[z][2][rep] = t / K;
        }
    }
    auto print = [](const char *n, const char *k, uint64_t *a) {
        std::sort(a, a + M);
        printf("%s %s %.3f %.3f\n", n, k, a[M / 2] / 1000., a[(M * 95 + 99) / 100 - 1] / 1000.);
    };
    puts("layer path p50_us p95_us");
    print("all", "start", start);
    for (int z = 0; z < 6; ++z)
        for (int n = 0; n < 3; ++n)
            print(names[z], n == 0 ? "cold" : n == 1 ? "warm_region" : "warm_cell", val[z][n]);
    printf("checksum %llu\n", (unsigned long long)use);
}
