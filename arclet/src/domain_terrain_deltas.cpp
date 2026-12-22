#include "domain/terrain_deltas.h"
#include "domain/state.h"
namespace play {
namespace {
int cellBlock(int n) {
    return n >= 0 ? n / 8 : -((7 - n) / 8);
}
bool supported(world::Tile t) {
    return t == grass || t == dirt || t == asheddirt || t == obsidian;
}
struct Key {
    int cx, cy, z, row;
    uint8_t bit;
    Key(int x, int y, int depth)
        : cx(cellBlock(x)), cy(cellBlock(y)), z(depth), row(y - 8 * cy), bit(uint8_t(1u << (x - 8 * cx))) {}
    bool region(const TerrainPatch &p) const {
        return p.cx == cx && p.cy == cy && p.depth == z;
    }
};
int writeIndex(const TerrainPatches &ps, const Key &k, Tile result) {
    if (!supported(result))
        return -1;
    for (unsigned i = 0; i < ps.count; i++) {
        auto &p = ps.entries[i];
        if (k.region(p) && p.result == result)
            return int(i);
    }
    return ps.count < PATCHES ? ps.count : -1;
}
} // namespace
Tile patchedTile(const TerrainPatches &ps, int x, int y, int z) {
    Key k(x, y, z);
    for (unsigned i = 0; i < ps.count; i++) {
        const auto &p = ps.entries[i];
        if (k.region(p) && (p.rows[k.row] & k.bit))
            return p.result;
    }
    return TILE_COUNT;
}
unsigned patchCells(const TerrainPatches &ps) {
    unsigned n = 0;
    for (unsigned i = 0; i < ps.count; i++)
        for (auto row : ps.entries[i].rows)
            while (row) {
                n++;
                row = uint8_t(row & (row - 1));
            }
    return n;
}
bool validPatches(const TerrainPatches &ps) {
    if (ps.count > PATCHES)
        return false;
    for (unsigned i = 0; i < ps.count; i++) {
        const auto &a = ps.entries[i];
        if (!validLayer(a.depth) || !supported(a.result) || a.cx < -4000 || a.cx > 4000 || a.cy < -4000 ||
            a.cy > 4000)
            return false;
        uint8_t any = 0;
        for (unsigned row = 0; row < 8; row++) {
            auto mask = a.rows[row];
            any |= mask;
            if ((a.cx == 4000 && (mask & 0xfeu)) || (a.cy == 4000 && row && mask))
                return false;
        }
        if (!any)
            return false;
        for (unsigned j = 0; j < i; j++) {
            const auto &b = ps.entries[j];
            if (a.cx != b.cx || a.cy != b.cy || a.depth != b.depth)
                continue;
            if (a.result == b.result)
                return false;
            for (unsigned row = 0; row < 8; row++)
                if (a.rows[row] & b.rows[row])
                    return false;
        }
    }
    return true;
}
bool canHarvestChange(const State &s, int x, int y, int z, Tile result) {
    if (x < -32000 || x > 32000 || y < -32000 || y > 32000 || !validLayer(z) || !supported(result))
        return false;

    if (s.count < MAX_EDITS || findEdit(s, x, y, z) >= 0)
        return true;
    auto previous = patchedTile(s.patches, x, y, z);
    if (previous != TILE_COUNT)
        return previous == result;
    return writeIndex(s.patches, Key(x, y, z), result) >= 0;
}
bool recordHarvestChange(State &s, int x, int y, int z, Tile result) {
    if (x < -32000 || x > 32000 || y < -32000 || y > 32000 || !validLayer(z) || !supported(result))
        return false;

    if (s.count < DENSE_AFTER || findEdit(s, x, y, z) >= 0)
        return set(s, x, y, z, result);
    auto previous = patchedTile(s.patches, x, y, z);
    if (previous != TILE_COUNT)
        return previous == result || set(s, x, y, z, result);
    Key k(x, y, z);
    int i = writeIndex(s.patches, k, result);
    if (i < 0)
        return set(s, x, y, z, result);
    auto &p = s.patches.entries[i];
    if (unsigned(i) == s.patches.count) {
        p = {};
        p.cx = k.cx;
        p.cy = k.cy;
        p.depth = z;
        p.result = result;
        s.patches.count++;
    }
    p.rows[k.row] |= k.bit;
    return true;
}
} // namespace play
