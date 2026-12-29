#pragma once
#include "../coop/wire.h"
#include <arclet/arclet.h>
namespace localmaps {
using namespace coop;
struct Key {
    char text[24]{};
    Key(const char *prefix,int slot);
    operator const char *() const { return text; }
};
inline Key name(int slot) { return Key("map",slot); }
int slotNumber(const char *key);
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
    bool duplicate(int from,int to);
    bool erase(int n);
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
