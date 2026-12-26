#include "adapters/local_maps.h"
#include "storage/local_roster.h"

namespace localmaps {
namespace {
bool writeSlot(const char *key, const File &file) {
    // Preserve the complete legacy on-disk image, including padding. Larger formats use
    // a separate fixed size; the SDK write helper only commits after all bytes arrive.
    auto capacity = file.bytes[0]>=RECOVERY_IMAGE ? MAX_IMAGE : KEEP_IMAGE;
    if(file.size > capacity)return false;
    return arc_save_write(&arc::sys(),key,&file,2+capacity)==0;
}
}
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
    stage.open(g.s.seed);
    if (contains(name(n))) {
        if (arc::sys().saves->read(name(n), 0, &file.size, 2) != 2 || file.size > MAX_IMAGE ||
            arc::sys().saves->read(name(n), 2, file.bytes, file.size) != file.size ||
            !decode(file.bytes, file.size, view)) {
            damaged = true;
            slot = -1;
            return false;
        }
        localroster::loadDiskRoster(view, stage);
        g.s = view.state;
        g.s.bedVotes=0; // Ephemeral party consent never carries into a local/host restart.
        view.players[0].apply(g.s);
        g.dirty = false;
    } else if (n == 0 && contains("world2")) {
        V2State old;
        auto &prev = view.state;
        if (!arc::saveRead("world2", old) || !migrate(old, prev)) {
            damaged = true;
            slot = -1;
            return false;
        }
        g.s = prev;
    } else if (n == 0 && contains("world1")) {
        V1State old;
        auto &prev = view.state;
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

bool Maps::createSeeded(int n, uint64_t seed, Game &g,unsigned generator,bool deathChest) {
    if(n<0 || n>=3 || exists(n) || (generator!=2&&generator!=3))return false;
    if(!select(n,g))return false; // reset local roster and choose an unused slot
    if(!g.startSeeded(seed,generator))return false;
    g.s.recoverOnDeath=deathChest;
    return save(g);
}

bool Maps::put(const Session &s) {
    if (slot < 0)
        return false;
    if (&s != &stage)
        stage = s;
    stage.g.s.bedVotes = 0; // A saved party never carries consent into another room.
    localroster::markDiskRoster(stage);
    int n = encode(stage, file.bytes, MAX_IMAGE);
    if (!n)
        return false;
    // The SDK writes the complete fixed-size slot. Drop bytes from an older, longer
    // image when a fight ends or an actor's equipment changes.
    for (unsigned i = unsigned(n); i < sizeof file.bytes; ++i)
        file.bytes[i] = 0;
    file.size = n;
    return writeSlot(name(slot),file);
}

bool Maps::save(const Game &g) {
    if (slot < 0)
        return false;
    // Update the owner and shared world only; guests are not solo-session scratch data.
    stage.g.s = g.s;
    stage.players[0].read(g.s);
    return put(stage);
}
} // namespace localmaps

#include "adapters/local_checkpoint.h"
namespace localmaps {
namespace {
const char *restoreName(int n) {
    static const char *names[] = {"restore_a", "restore_b", "restore_c"};
    return n >= 0 && n < 3 ? names[n] : "";
}
} // namespace
// User controls when this secondary key is replaced. Never create it on open/autosave/host command.
bool Maps::hasCheckpoint(int n) const {
    return n >= 0 && n < 3 && contains(restoreName(n));
}
bool Maps::checkpoint(int n) {
    if (n < 0 || n > 2)
        return false;
    auto *saves = arc::sys().saves;
    if (saves->read(name(n), 0, &file.size, 2) != 2 || file.size < 2 || file.size > MAX_IMAGE ||
        saves->read(name(n), 2, file.bytes, file.size) != file.size || !decode(file.bytes, file.size, view))
        return false;
    uint8_t h[CheckHeader];
    stampCheckpoint(h, n, file.bytes, file.size);
    if (saves->begin(restoreName(n), CheckHeader + file.size) < 0)
        return false;
    if (saves->append(h, CheckHeader) < 0 || saves->append(file.bytes, file.size) < 0) {
        saves->finish(0);
        return false;
    }
    return saves->finish(1) == 0;
}
bool Maps::restore(int n) {
    if (n < 0 || n > 2)
        return false;
    auto *saves = arc::sys().saves;
    uint8_t h[CheckHeader];
    unsigned size = 0;
    if (saves->read(restoreName(n), 0, h, sizeof h) != int(sizeof h) ||
        !inspectCheckpoint(h, n, MAX_IMAGE, size) ||
        saves->read(restoreName(n), sizeof h, file.bytes, size) != int(size) ||
        !verifyCheckpoint(h, file.bytes, size) || !decode(file.bytes, size, view))
        return false;
    file.size = uint16_t(size);
    for (unsigned i = size; i < sizeof file.bytes; i++)
        file.bytes[i] = 0;
    // Do not touch the restore point even after success, and don't write a single byte before validation.
    return writeSlot(name(n),file);
}
} // namespace localmaps
