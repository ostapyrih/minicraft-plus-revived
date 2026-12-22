#pragma once
#include <stdint.h>
namespace localmaps {
// A local, manually managed recovery point. CRC detects accidental damage; it is not an authenticity check.
// Wire: magic "MCBK", envelope version, slot, little-endian payload length and CRC32, encoded game snapshot.
constexpr unsigned CheckHeader = 12;
void stampCheckpoint(uint8_t *header, unsigned slot, const uint8_t *payload, unsigned size);
bool inspectCheckpoint(const uint8_t *header, unsigned slot, unsigned cap, unsigned &size);
bool verifyCheckpoint(const uint8_t *header, const uint8_t *payload, unsigned size);
} // namespace localmaps
