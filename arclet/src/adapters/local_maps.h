#pragma once
#include "../coop/wire.h"
#include <arclet/arclet.h>
namespace localmaps {
using namespace coop;
const char *name(int n);
struct Maps {
    int slot = -1;
    uint8_t bytes[MAX_IMAGE]{};
    Session stage{};
    TileWindow window{};
    unsigned length = 0, records = 0;
    int16_t activeX = 0, activeY = 0;
    int activeDepth = -1;
    bool damaged = false;
    bool contains(const char *key) const;
    bool exists(int n) const;
    bool hasCheckpoint(int n) const;
    bool checkpoint(int n);
    bool restore(int n);
    bool select(int n, Game &g);
    bool createSeeded(int n, uint64_t seed, Game &g,unsigned generator=2,bool deathChest=false);
    bool loadRoom(Session &room, TileWindow *regions);
    bool put(Session &s, TileWindow *regions);
    bool save(Game &g);
    bool prepare(Game &g);
    bool loadCells(Game &g);
    bool commit(Game &game, const Session *room);
    bool copy(const char *from, const char *to);
};
} // namespace localmaps
