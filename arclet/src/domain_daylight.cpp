#include "domain/daylight.h"
#include "domain/state.h"
#include "domain/food.h"
namespace play {
void setDayTime(Daylight &clock, int ticks) {
    if (ticks < 0)
        ticks = 0;
    if (ticks < int(DesktopDayTicks / 4))
        clock.phase = DayPhase::Morning;
    else if (ticks < int(DesktopDayTicks / 2))
        clock.phase = DayPhase::Day;
    else if (ticks < int(DesktopDayTicks * 3 / 4))
        clock.phase = DayPhase::Evening;
    else if (ticks < int(DesktopDayTicks))
        clock.phase = DayPhase::Night;
    else {
        clock.phase = DayPhase::Morning;
        ticks = 0;
        clock.pastFirst = true;
    }
    clock.ticks = ticks;
}
Daylight dayAt(uint32_t turn) {
    Daylight result;
    result.pastFirst = turn >= TurnsPerDay;
    setDayTime(result, int(turn % TurnsPerDay) * int(DesktopDayTicks / TurnsPerDay));
    return result;
}
const char *dayLabel(DayPhase phase) {
    switch (phase) {
    case DayPhase::Day:
        return "Day";
    case DayPhase::Evening:
        return "Dusk";
    case DayPhase::Night:
        return "Night";
    case DayPhase::Morning:
        return "Dawn";
    }
    return "";
}
Creature hostileKind(unsigned roll) {
    if (roll <= 40) return Slime;
    if (roll <= 75) return Zombie;
    return roll >= 85 ? Skeleton : Creeper;
}
Creature pickHostile(State &s) {
    // Dungeon-specific Snake/Knight actors are not ported. Keep the pre-existing fallback there.
    constexpr Creature dungeonFallback[]{Zombie,Slime,Skeleton};
    return s.depth==Dungeon ? dungeonFallback[random(s,3)] : hostileKind(random(s,100));
}
bool canSpawnHostile(const State &s, int x, int y) {
    if (s.depth == Surface) {
        const auto time = dayAt(s.turn);
        if (!time.pastFirst || time.phase != DayPhase::Night)
            return false;
    }
    // Torch tiles are placed edits; search those, not 49 generated terrain samples per spawn.
    // The full desktop isLight rule also checks Lantern entities, which aren't present in this port.
    for (unsigned i = 0; i < s.count; ++i) {
        const auto &e = s.edits[i];
        if (e.depth == s.depth && e.tile == torch && e.x >= x - 3 && e.x <= x + 3 && e.y >= y - 3 &&
            e.y <= y + 3)
            return false;
    }
    return true;
}
} // namespace play
