#include "storage/local_roster.h"
namespace localroster {
uint64_t key(unsigned character) {
    return character + 1;
}
bool vacant(const Session &s, unsigned i) {
    return i > 0 && i < 4 && !s.ids[i];
}
bool reserved(const Session &s, unsigned i) {
    if (i < 1 || i >= 4 || !s.ids[i])
        return false;
    for (auto bound : s.seatMap)
        if (bound == i)
            return false;
    return true;
}
unsigned firstVacant(const Session &s) {
    for (unsigned i = 1; i < 4; i++)
        if (vacant(s, i))
            return i;
    return 0;
}
bool hasReserved(const Session &s) {
    for (unsigned i = 1; i < 4; i++)
        if (reserved(s, i))
            return true;
    return false;
}
namespace {
// Historical snapshots did not carry an offline identity registry. Preserve any guest data
// discoverable even when an old save omitted its seat. Never guess which guest it was.
bool hasLegacyProgress(const Actor &p) {
    if (p.ack || p.x || p.y || p.dx || p.dy != 1 || p.depth || p.steps || p.hp != 10 || p.stamina != 10 ||
        p.hunger != 10 || p.home.set || p.hearts || p.armor.rank || p.armor.invuln || p.archery.equipped ||
        p.archery.shot.life || p.fishingLine.active)
        return true;
    for (auto q : p.items)
        if (q)
            return true;
    return false;
}
bool guestInImage(const View &v, unsigned i) {
    for (auto mapped : v.map)
        if (mapped == i)
            return true;
    return hasLegacyProgress(v.players[i]);
}
} // namespace
bool hasGuestProfile(const View &v) {
    for (unsigned i = 1; i < 4; ++i)
        if (guestInImage(v, i))
            return true;
    return false;
}
void loadDiskRoster(const View &v, Session &s) {
    s.open(v.state.seed);
    s.rev = v.rev;
    s.g.s = v.state;
    s.g.s.bedVotes = 0;
    for (unsigned i = 0; i < 4; i++) {
        s.players[i] = v.players[i];
        s.seatMap[i] = v.map[i];
        if (i && guestInImage(v, i))
            s.ids[i] = key(i);
        if (!v.map[i])
            s.ids[0] = key(0);
    }
}
// Existing map bytes can represent every character retained by one local slot. This is
// ONLY for the disk copy. It never gives a disconnected character a live network seat.
void markDiskRoster(Session &s) {
    for (unsigned i = 1; i < 4; i++)
        if (reserved(s, i)) {
            if (s.seatMap[i] == 255)
                s.seatMap[i] = i;
            else
                for (unsigned seat = 1; seat < 4; seat++)
                    if (s.seatMap[seat] == 255) {
                        s.seatMap[seat] = i;
                        break;
                    }
        }
}
void startHost(const Session &saved, const State &world, Session &out) {
    out.open(world.seed);
    out.g.s = world;
    out.g.s.bedVotes = 0;
    out.players[0] = saved.players[0];
    out.players[0].read(world);
    out.ids[0] = key(0);
    for (unsigned i = 1; i < 4; i++) {
        out.players[i] = saved.players[i];
        if (saved.ids[i])
            out.ids[i] = key(i);
    }
    // Never restore transient seat numbers into a new room. Owner is fixed to character zero.
}
bool bind(Session &s, unsigned seat, unsigned c) {
    if (!seat || seat >= 4 || c >= 4 || s.seatMap[seat] != 255)
        return false;
    if (c == New) {
        c = firstVacant(s);
        if (!c)
            return false;
    } else if (!reserved(s, c))
        return false;
    if (s.rev == UINT32_MAX)
        return false;
    s.ids[c] = key(c);
    // Session::join is the same authoritative admission path used by other transports.
    return s.join(seat, key(c));
}
unsigned nextChoice(const Session &s, unsigned current, int direction) {
    for (int count = 0; count < 5; count++) {
        current = (current + (direction > 0 ? 1 : 4)) % 5;
        if (current == Deny || (current == New ? firstVacant(s) != 0 : reserved(s, current)))
            return current;
    }
    return Deny;
}
} // namespace localroster
