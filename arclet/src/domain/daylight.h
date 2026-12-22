#pragma once
#include <stdint.h>
namespace play {
struct State;
enum Creature : uint8_t;
Creature hostileKind(unsigned roll);
Creature pickHostile(State &);
enum class DayPhase : uint8_t { Morning, Day, Evening, Night };
struct Daylight {
    int ticks = 0;
    bool pastFirst = false;
    DayPhase phase = DayPhase::Morning;
};
// One handheld day is 360 simulation turns; opening menus, rendering or reconnecting does not move time.
constexpr unsigned TurnsPerDay = 360;
constexpr unsigned DesktopDayTicks = 64800;
void setDayTime(Daylight &, int);
Daylight dayAt(uint32_t worldTurn);
const char *dayLabel(DayPhase);
bool canSpawnHostile(const State &, int x, int y);
} // namespace play
