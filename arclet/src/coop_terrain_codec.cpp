#include "coop/terrain_codec.h"
namespace coop {
void writeTerrain(Write &w, const play::TerrainPatches &ps) {
    w.u8(ps.count);
    for (unsigned i = 0; i < ps.count; i++) {
        const auto &p = ps.entries[i];
        w.u16(p.cx);
        w.u16(p.cy);
        w.u8(p.depth);
        w.u8(p.result);
        for (auto row : p.rows)
            w.u8(row);
    }
}
bool readTerrain(Read &r, play::TerrainPatches &ps) {
    ps.count = r.u8();
    if (ps.count > play::PATCHES)
        return false;
    for (unsigned i = 0; i < ps.count; i++) {
        auto &p = ps.entries[i];
        p.cx = int16_t(r.u16());
        p.cy = int16_t(r.u16());
        p.depth = r.u8();
        p.result = world::Tile(r.u8());
        for (auto &row : p.rows)
            row = r.u8();
    }
    return r.ok && play::validPatches(ps);
}
} // namespace coop
