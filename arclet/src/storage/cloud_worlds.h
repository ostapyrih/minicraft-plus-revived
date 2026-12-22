// GPL-3.0. All names below are GAME-SIDE types, not claims about Arclet's future wire ABI.
// The future privileged host supplies both capabilities; never a player-side arc::Files.
#pragma once
#include "../coop/wire.h"
namespace persistent {
using coop::Action;
using coop::Session;
using coop::View;
struct Key {
    uint64_t owner, world;
};
bool same(Key a, Key b);
struct BlobId {
    uint8_t opaque[32]{};
};
struct Manifest {
    Key key{};
    uint64_t revision = 0;
    uint64_t seed = 0;
    uint32_t generator = 0;
    BlobId blob{};
};
enum class Status { OK, Unavailable, NotFound, Denied, Conflict, Invalid, Replay };
// Storage.createImmutable chooses a collision-safe identity for the exact bytes;
// two competing revision-N candidates must NEVER alias under the same mutable path.
struct Storage {
    void *ctx = nullptr;
    Status (*createImmutable)(void *, Key, const uint8_t *, unsigned, BlobId &) = nullptr;
    Status (*read)(void *, Key, const BlobId &, uint8_t *, unsigned, unsigned &) = nullptr;
};
struct Database {
    void *ctx = nullptr;
    Status (*current)(void *, Key, Manifest &) = nullptr;
    Status (*replaceIfCurrent)(void *, Key, uint64_t /*lease*/, uint64_t /*expected revision*/,
                               const Manifest &) = nullptr;
};
struct Services {
    Database db{};
    Storage storage{};
    bool available() const;
};
// Deliberately unavailable until the platform exposes server-realm, scoped access to BOTH stores.
Services productionServices();
enum { SCHEMA = 1, CAP = coop::MAX_IMAGE + 100 };
struct Model {
    Key key{};
    Session session{};
    uint8_t verb[4]{}, arg[4]{};
    uint64_t revision = 0;
};
void u64(coop::Write &w, uint64_t v);
uint64_t u64(coop::Read &r);
int encode(const Model &m, uint8_t *p);
bool decode(const Manifest &head, const uint8_t *p, unsigned n, Model &out);
Status load(const Services &svc, Key key, Model &out);
Status publish(const Services &svc, const Model &next, uint64_t expected, uint64_t lease);
Status create(const Services &svc, Key key, uint32_t seed, uint64_t lease, Model &out);
Status apply(const Services &svc, Model &live, uint64_t lease, unsigned seat, uint32_t seq, Action key,
             unsigned arg = 0);
} // namespace persistent
