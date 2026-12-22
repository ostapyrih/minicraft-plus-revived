#include "adapters/local_maps.h"

namespace localmaps {
const char *name(int n) {
    static const char *names[] = {"map_a", "map_b", "map_c"};
    return n >= 0 && n < 3 ? names[n] : "";
}

bool Maps::contains(const char *key) const {
    ArcSaveEntry e{};
    for (unsigned i = 0; arc::sys().saves->list(i, &e) == 1; i++)
        if (!__builtin_strcmp(e.name, key))
            return true;
    return false;
}

bool Maps::exists(int n) const {
    return contains(name(n)) || (n == 0 && (contains("world2") || contains("world1")));
}

bool Maps::select(int n, Game &g) {
    if (n < 0 || n >= 3)
        return false;
    damaged = false;
    g.start(0x100u + uint32_t(n) * 0x10001u);
    if (contains(name(n))) {
        if (arc::sys().saves->read(name(n), 0, &file.size, 2) != 2 || file.size > MAX_IMAGE ||
            arc::sys().saves->read(name(n), 2, file.bytes, file.size) != file.size ||
            !decode(file.bytes, file.size, view)) {
            damaged = true;
            slot = -1;
            return false;
        }
        g.s = view.state;
        view.players[0].apply(g.s);
        g.dirty = false;
    } else if (n == 0 && contains("world2")) {
        V2State old;
        State prev;
        if (!arc::saveRead("world2", old) || !migrate(old, prev)) {
            damaged = true;
            slot = -1;
            return false;
        }
        g.s = prev;
    } else if (n == 0 && contains("world1")) {
        V1State old;
        State prev;
        if (!arc::saveRead("world1", old) || !migrate(old, prev)) {
            damaged = true;
            slot = -1;
            return false;
        }
        g.s = prev;
    }
    slot = n;
    g.cache.clear();
    return true;
}

bool Maps::put(const Session &s) {
    if (slot < 0)
        return false;
    int n = encode(s, file.bytes, MAX_IMAGE);
    if (!n)
        return false;
    // The SDK writes the complete fixed-size slot. Drop bytes from an older, longer
    // image when a fight ends or an actor's equipment changes.
    for (unsigned i = unsigned(n); i < sizeof file.bytes; ++i)
        file.bytes[i] = 0;
    file.size = n;
    return arc::saveWrite(name(slot), file);
}

bool Maps::save(const Game &g) {
    if (slot < 0)
        return false;
    stage.open(g.s.seed);
    stage.g.s = g.s;
    stage.players[0].read(g.s);
    return put(stage);
}
} // namespace localmaps
