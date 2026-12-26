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
constexpr unsigned DesktopDayTicks = 64800;
constexpr unsigned TurnsPerDay = DesktopDayTicks;
void setDayTime(Daylight &, int);
Daylight dayAt(uint32_t worldTurn);
const char *dayLabel(DayPhase);
bool canSpawnHostile(const State &, int x, int y);
} // namespace play
