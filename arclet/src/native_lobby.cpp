#include "adapters/coop_client.h"

namespace coop {
void Client::inviteCode(const char *s) {
    snprintf(invite, sizeof invite, "%.12s", s);
}

void Client::set(const char *s) {
    snprintf(note, sizeof note, "%s", s);
}

bool Client::begin(Game &g, int option) {
    if (step != Solo)
        return false;
    solo = g.s;
    soloDirty = g.dirty;
    resetView();
    host = option == 0;
    wasOnline = option >= 2;
    set("");
    if (option < 2) {
        if ((host ? arc::local::host(link, WIRE) : arc::local::scan(link, WIRE)) < 0) {
            step = Failed;
            set("Nearby unavailable");
            return false;
        }
        step = Nearby;
        if (host) {
            authority.open(g.s.seed);
            diskRev = 0;
            nextGuest = 10;
            authority.g.s = g.s;
            authority.g.cache.clear();
            authority.players[0].read(g.s);
            authority.ids[0] = 1;
        }
        return true;
    }
    bool ok = false;
    if (option == 2) {
        arc::SessionOptions o;
        o.maxPlayers = 4;
        o.isPublic = false;
        o.allowLateJoin = true;
        o.mode = ARC_SESSION_WASM;
        o.tag = "minicraft";
        ok = sessions.create(o);
        step = Creating;
    } else if (option == 3) {
        ok = invite[0] && sessions.join(invite);
        step = Joining;
    } else {
        if (!arc::saveRead("last_room", room) || !room[0] || room[12]) {
            set("No previous online room");
            step = Failed;
            return false;
        }
        ok = sessions.resume(room);
        step = Resuming;
    }
    if (!ok) {
        set("Online unavailable");
        step = Failed;
    }
    return ok;
}

void Client::done(Game &g) {
    if (!wasOnline)
        arc::local::leave(link);
    g.s = solo;
    g.cache.clear();
    g.dirty = soloDirty;
    if (host && maps && maps->slot >= 0 && diskRev)
        maps->select(maps->slot, g);
    resetView();
    step = Solo;
    host = false;
    set("");
}

void Client::stop(Game &g) {
    if (step == Solo)
        return;
    if (wasOnline && room[0] && !sessions.busy() && sessions.leave(room)) {
        step = Closing;
        playing = false;
        return;
    }
    if (sessions.busy()) {
        set("Wait for request");
        return;
    }
    done(g);
}

void Client::lobbyAction() {
    if (step != Nearby)
        return;
    if (link.state == ARC_LOCAL_SEARCH && link.rooms[pick])
        arc::local::join(link, link.rooms[pick]);
    else if (link.state == ARC_LOCAL_LOBBY) {
        if (host)
            arc::local::start(link);
        else
            arc::local::ready(link);
    }
}

const char *Client::status() const {
    if (*note)
        return note;
    if (step != Nearby)
        return step == Online ? "Sync online game" : "Contacting Arclet...";
    switch (link.state) {
    case ARC_LOCAL_SEARCH:
        return link.rooms[pick] ? "A: join listed room" : "Looking for host...";
    case ARC_LOCAL_LOBBY:
        return host ? "A: start when ready" : "A: mark ready";
    case ARC_LOCAL_PLAYING:
        return "Sync nearby game";
    default:
        return "Joining nearby...";
    }
}
} // namespace coop
