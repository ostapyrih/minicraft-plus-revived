#include "domain/sleep.h"
#include "domain/daylight.h"
#include "domain/game.h"
namespace play {
SleepPermission bedPermission(bool inBed, unsigned ticks, bool pastDayOne) {
    constexpr unsigned end = DesktopDayTicks / 8, start = DesktopDayTicks / 2 + end;
    if (inBed)
        return {false, -1};
    if (ticks >= start || (ticks < end && pastDayOne))
        return {true, -1};
    return {false, int((start - ticks + 59) / 60)};
}

bool validHome(const HomeTile &h) {
    return h.set ? h.x >= -32000 && h.x <= 32000 && h.y >= -32000 && h.y <= 32000 : !h.x && !h.y;
}
void cancelRest(Game &g, unsigned actor) {
    if (actor < 4 && (g.s.bedVotes & (1u << actor))) {
        g.s.bedVotes &= ~(1u << actor);
        g.dirty = true;
    }
}
void expireRestAtDawn(Game &g) {
    if (g.s.bedVotes && dayAt(g.s.turn).ticks == DesktopDayTicks / 8) {
        g.s.bedVotes = 0;
        g.dirty = true;
    }
}
bool useBed(Game &g) {
    auto &s = g.s;
    if (s.bedVotes & (1u << g.activeActor)) {
        cancelRest(g, g.activeActor);
        g.notice = Notice::RestCancelled;
        return true;
    }
    const auto clock = dayAt(s.turn);
    if (!bedPermission(false, clock.ticks, clock.pastFirst).allowed) {
        g.notice = Notice::TooEarlyToSleep;
        return false;
    }
    unsigned joined = 0;
    for (unsigned i = 0; i < 4; i++)
        if (g.body(i).x)
            joined |= 1u << i;
    s.bedVotes |= 1u << g.activeActor;
    g.dirty = true;
    if ((s.bedVotes & joined) != joined) {
        g.notice = Notice::WaitingForSleep;
        return true;
    }
    // No implicit consent from disconnected accounts, no advance of inventories or farm/boss AI.
    const unsigned into = s.turn % TurnsPerDay, dawn = TurnsPerDay / 8;
    const unsigned skipped = into < dawn ? dawn - into : TurnsPerDay - into + dawn;
    if (s.turn > UINT32_MAX - skipped) {
        s.bedVotes = 0;
        g.notice = Notice::RestCancelled;
        return false;
    }
    for (unsigned i = 0; i < 4; i++) {
        auto body = g.body(i);
        if (!body.x)
            continue;
        *body.home = {*body.x, *body.y, true}; // Java stores player tile x/y, not bed tile or depth.
    }
    s.bedVotes = 0;
    s.turn += skipped;
    g.notice = Notice::WokeAtDawn;
    return true;
}
namespace {
bool spawnable(Game &g, int x, int y) {
    if (x < -32000 || x > 32000 || y < -32000 || y > 32000)
        return false;
    switch (g.tile(x, y, Surface)) {
    case grass:
    case dirt:
    case sand:
    case flower:
    case floorplank:
    case asheddirt:
        return true;
    default:
        return false;
    }
}
} // namespace
void respawnAtHome(Game &g, unsigned actor) {
    auto body = g.body(actor);
    if (!body.x)
        return;
    cancelRest(g, actor);
    if (body.pixelX && body.pixelY) *body.pixelX = *body.pixelY = 0;
    *body.depth = Surface;
    auto &h = *body.home;
    if (h.set && spawnable(g, h.x, h.y)) {
        *body.x = h.x;
        *body.y = h.y;
        return;
    }
    // Bounded fallback on our infinite map. Never put a player inside a new wall at their old home.
    if (!h.set || spawnable(g, 0, 0)) {
        *body.x = *body.y = 0;
        h = {};
        return;
    }
    for (int r = 1; r <= 16; r++)
        for (int y = -r; y <= r; y++)
            for (int x = -r; x <= r; x++) {
                if ((x != -r && x != r && y != -r && y != r) || !spawnable(g, x, y))
                    continue;
                *body.x = x;
                *body.y = y;
                h = {int16_t(x), int16_t(y), true};
                return;
            }
    *body.x = *body.y = 0;
    h = {}; // preserve previous emergency fallback.
}
} // namespace play
