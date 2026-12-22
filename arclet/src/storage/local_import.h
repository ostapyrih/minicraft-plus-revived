#pragma once
#include "cloud_worlds.h"

namespace persistent {
// Trusted game adapter only. The caller supplies the authorized owner, a fresh world
// key and writer lease; none are parsed from the local file. No network/client binding.
enum class LocalCopyIntent { None, CreateNewCopy };
Status importLocalCopy(const Services &, Key destination, uint64_t lease, LocalCopyIntent,
                       const uint8_t *localMapFile, unsigned size, Model &out);
} // namespace persistent
