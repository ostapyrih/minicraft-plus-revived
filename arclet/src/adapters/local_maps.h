// GPL-3.0. Local slots are not the online catalog. One committed object per slot.
#pragma once
#include "../coop/wire.h"
#include "../storage/legacy.h"
#include <arclet/arclet.h>
namespace localmaps {
using namespace coop;
struct File {
    uint16_t size = 0;
    uint8_t bytes[MAX_IMAGE]{};
};
const char *name(int n);
struct Maps {
    int slot = -1;
    File file{};
    View view{};
    Session stage{};
    bool damaged = false;
    bool contains(const char *key) const;
    bool exists(int n) const;
    bool hasCheckpoint(int n) const;
    bool checkpoint(int n);
    bool restore(int n);
    bool select(int n, Game &g);
    bool createSeeded(int n, uint64_t seed, Game &g,unsigned generator=2,bool deathChest=false);
    bool put(const Session &s);
    bool save(const Game &g);
};
} // namespace localmaps
