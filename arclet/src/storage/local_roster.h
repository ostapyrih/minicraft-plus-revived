#pragma once
#include "../coop/wire.h"
// A world owns its saved characters. A radio seat is only a route in the current room,
// never a proof of character ownership. None of these placeholders are account/device IDs.
namespace localroster {
using namespace coop;
constexpr unsigned New = 0, Deny = 4;
uint64_t key(unsigned character);
bool vacant(const Session &, unsigned character);
bool reserved(const Session &, unsigned character);
unsigned firstVacant(const Session &);
bool hasReserved(const Session &);
// True for any mapped or recoverable guest on disk. A pure single-player import must reject these worlds.
bool hasGuestProfile(const View &);
void loadDiskRoster(const View &, Session &);
void markDiskRoster(Session &);
void startHost(const Session &saved, const State &, Session &);
bool bind(Session &, unsigned seat, unsigned character);
unsigned nextChoice(const Session &, unsigned current, int direction);
} // namespace localroster
