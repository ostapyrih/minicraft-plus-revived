#pragma once
#include "session.h"
namespace coop {
// Wire format is explicit little-endian, not object layout. A snapshot holds one
// revision of shared edits, entities and four inventories, no account IDs.
enum {
    BASE_IMAGE = 29,  // Canonical body for generator 1/2: no village bytes.
    VILLAGE_IMAGE = 30, // Generator 3 without a growing sapling.
    SAPLING_IMAGE = 31, // Any generator with a live sapling plot.
    RECOVERY_IMAGE = 32,
    WALK_IMAGE = 33, // wraps a canonical body with four packed offsets
    WIRE = 29,          // Current command/page protocol; not necessarily the image body byte.
    COMMAND = 0xc1,
    SNAPSHOT = 0xc2,
    CHUNK = 211,
    KEEP_IMAGE = 3584,  // historical fixed disk-slot payload capacity for Keep bodies through 26
    MAX_IMAGE = 7168,
    MAX_FRAME = MAX_IMAGE + 9 + 2 + 4*(5+20*12),
    MAX_PAGE = (MAX_FRAME + CHUNK - 1) / CHUNK
};
static_assert(MAX_PAGE < 64, "snapshot page bitmask");
struct Write {
    uint8_t *p;
    int cap, n = 0;
    bool ok = true;
    void u8(unsigned v) {
        if (n == cap) {
            ok = false;
            return;
        }
        p[n++] = uint8_t(v);
    }
    void u16(unsigned v) {
        u8(v);
        u8(v >> 8);
    }
    void u32(uint32_t v) {
        u16(v);
        u16(v >> 16);
    }
};
struct Read {
    const uint8_t *p;
    int n, pos = 0;
    bool ok = true;
    unsigned u8() {
        if (pos == n) {
            ok = false;
            return 0;
        }
        return p[pos++];
    }
    unsigned u16() {
        unsigned a = u8();
        return a | (u8() << 8);
    }
    uint32_t u32() {
        uint32_t a = u16();
        return a | (uint32_t(u16()) << 16);
    }
};
struct View {
    State state{};
    Actor players[4]{};
    uint8_t map[4] = {255, 255, 255, 255};
    uint32_t rev = 0;
    bool forSeat(unsigned seat, State &out) const;
};
int encode(const Session &t, uint8_t *out, int limit);
// Disk loading uses a freshly opened, disposable session to avoid a stack-sized View.
bool decodeIntoSession(const uint8_t *, int, Session &);
bool decode(const uint8_t *p, int size, View &out);
int commandPacket(uint8_t *p, uint32_t seq, Action a, uint8_t arg);
bool applyPacket(Session &s, unsigned actualSeat, const uint8_t *p, int n);
struct Publisher {
    uint8_t bytes[MAX_FRAME]{};
    int length = 0, page = 0;
    uint32_t rev = 0;
    int next(const Session &s, uint8_t *p);
    int nextWorld(Session &s, TileWindow (&regions)[4], uint8_t *p);
};
struct Subscriber {
    View view{};
    uint16_t earned[4]{};
    uint8_t bytes[MAX_FRAME]{};
    uint64_t mask = 0;
    int len = 0;
    uint32_t assembling = 0;
    bool recv(const uint8_t *p, int n, TileWindow *window=nullptr, unsigned seat=0);
};
} // namespace coop
