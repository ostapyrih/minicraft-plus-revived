#pragma once
namespace play {
// Pass a bounded draw into deterministic gameplay rules; the world owns the actual RNG.
struct RandomDraw {
    void *ctx;
    unsigned (*next)(void *, unsigned);
};
} // namespace play
