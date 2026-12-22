#include "storage/local_import.h"
#include "storage/local_roster.h"

namespace persistent {
Status importLocalCopy(const Services &svc, Key destination, uint64_t lease, LocalCopyIntent intent,
                       const uint8_t *file, unsigned size, Model &out) {
    if (intent != LocalCopyIntent::CreateNewCopy)
        return Status::Denied;
    if (!destination.owner || !destination.world || !lease)
        return Status::Invalid;
    if (!svc.available())
        return Status::Unavailable;
    if (!file || size < 4 || size > 2 + coop::MAX_IMAGE)
        return Status::Invalid;
    const unsigned length = unsigned(file[0]) | (unsigned(file[1]) << 8);
    if (length < 2 || length > size - 2)
        return Status::Invalid;
    // Local map files can have zero padding to their slot size. They are not arbitrary archives.
    for (unsigned i = length + 2; i < size; ++i)
        if (file[i])
            return Status::Invalid;
    coop::View src;
    if (!coop::decode(file + 2, length, src))
        return Status::Invalid;
    if (localroster::hasGuestProfile(src))
        return Status::Denied;
    // Legacy standalone saves often have no owner seat; only seat zero may ever name actor zero.
    if (src.map[0] != 255 && src.map[0] != 0)
        return Status::Denied;
    for (unsigned seat = 1; seat < 4; ++seat)
        if (src.map[seat] != 255)
            return Status::Denied;

    // Avoid unnecessary blobs on repeat clicks; only the CAS below decides a concurrent creation.
    Manifest current;
    const auto exists = svc.db.current(svc.db.ctx, destination, current);
    if (exists != Status::NotFound)
        return exists == Status::OK ? Status::Conflict : exists;

    Model candidate;
    candidate.key = destination;
    candidate.revision = 1;
    candidate.session.open(src.state.seed);
    candidate.session.g.s = src.state; // keep terrain, chest contents, world time and simulation state
    candidate.session.g.s.bedVotes = 0;
    candidate.session.players[0] = src.players[0];
    candidate.session.players[0].ack = 0;
    candidate.session.ids[0] = destination.owner;
    // No routes, input queue, replay receipts, pending votes or local actor keys enter this realm.
    // The owner will bind the copied character through its first authenticated online join.
    auto st = publish(svc, candidate, 0, lease);
    if (st == Status::OK)
        out = candidate;
    return st;
}
} // namespace persistent
