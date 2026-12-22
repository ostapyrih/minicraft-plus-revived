#include "storage/online_catalog.h"

namespace persistent {
Status Catalog::list(Page &out, uint64_t cursor) const {
    return listOwned ? listOwned(context, cursor, out) : Status::Unavailable;
}

Status Catalog::make(const char *n, uint32_t seed, uint64_t id, ListedWorld &out) const {
    return createOwned ? createOwned(context, n, seed, id, out) : Status::Unavailable;
}

Status Catalog::enter(Key k, bool invited) const {
    return admit ? admit(context, k, invited) : Status::Unavailable;
}

Status Catalog::inviteFriend(Key k, const char *n) const {
    return invite ? invite(context, k, n) : Status::Unavailable;
}

Catalog productionCatalog() {
    return {};
}
} // namespace persistent
