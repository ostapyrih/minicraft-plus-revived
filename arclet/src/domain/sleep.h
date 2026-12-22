#pragma once
#include <stdint.h>
namespace play {
// Mirrors the value and optional localized notification of the pinned Java Bed.checkCanSleep.
struct SleepPermission {
    bool allowed;
    int remainingSeconds;
}; // -1: no notification
SleepPermission bedPermission(bool inBed, unsigned desktopTicks, bool pastDayOne);
struct HomeTile {
    int16_t x = 0, y = 0;
    bool set = false;
};
struct Game;
struct TargetBody;
bool validHome(const HomeTile &);
bool useBed(Game &); // caller must face a placed bed
void cancelRest(Game &, unsigned actor);
void expireRestAtDawn(Game &);
void respawnAtHome(Game &, unsigned actor);
} // namespace play
