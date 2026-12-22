#include "adapters/local_checkpoint.h"
namespace localmaps {
namespace {
uint32_t crc32(const uint8_t *p, unsigned n) {
    uint32_t v = ~uint32_t(0);
    for (unsigned i = 0; i < n; ++i) {
        v ^= p[i];
        for (int j = 0; j < 8; ++j)
            v = (v >> 1) ^ ((0u - (v & 1u)) & 0xedb88320u);
    }
    return ~v;
}
} // namespace
void stampCheckpoint(uint8_t *h, unsigned slot, const uint8_t *p, unsigned n) {
    h[0] = 'M';
    h[1] = 'C';
    h[2] = 'B';
    h[3] = 'K';
    h[4] = 1;
    h[5] = uint8_t(slot);
    h[6] = uint8_t(n);
    h[7] = uint8_t(n >> 8);
    auto c = crc32(p, n);
    for (unsigned i = 0; i < 4; i++)
        h[8 + i] = uint8_t(c >> (8 * i));
}
bool inspectCheckpoint(const uint8_t *h, unsigned slot, unsigned cap, unsigned &n) {
    n = h[6] + 256u * h[7];
    return slot < 3 && h[0] == 'M' && h[1] == 'C' && h[2] == 'B' && h[3] == 'K' && h[4] == 1 &&
           h[5] == slot && n >= 2 && n <= cap;
}
bool verifyCheckpoint(const uint8_t *h, const uint8_t *p, unsigned n) {
    auto c = crc32(p, n);
    for (unsigned i = 0; i < 4; i++)
        if (h[8 + i] != uint8_t(c >> (8 * i)))
            return false;
    return true;
}
} // namespace localmaps
