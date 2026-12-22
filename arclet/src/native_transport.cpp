#include "adapters/coop_client.h"

namespace coop {
void Client::resetView() {
    sub = {};
    pub = {};
    link = {};
    priorMask = 0;
    frame = 0;
    playing = waiting = false;
    seq = sendAt = 0;
    qHead = qSize = 0;
    pick = 0;
}

bool Client::store() {
    if (authority.rev == diskRev)
        return true;
    if (!maps || !maps->put(authority))
        return false;
    diskRev = authority.rev;
    return true;
}

void Client::hostCommand(unsigned seat, const uint8_t *p, int n) {
    if (!applyPacket(authority, seat, p, n))
        return;
    if (!store()) {
        set("Host save failed; stopped");
        step = Failed;
        playing = false;
    } // Don't emit a snapshot ACK before save succeeds.
}

void Client::poll(Game &g) {
    if (step == Solo || step == Failed)
        return;
    ++frame;
    if (wasOnline && sessions.busy()) {
        int code = sessions.poll();
        if (!code)
            return;
        if (code != 200) {
            snprintf(note, sizeof note, "Arclet error %d", code);
            step = Failed;
            playing = false;
            return;
        }
        if (step == Closing) {
            done(g);
            return;
        }
        auto &r = sessions.result;
        if (step == Finding) {
            if (!r.count || !sessions.join(r.entries[0].code)) {
                step = Failed;
                set("No invited room");
                return;
            }
            step = Joining;
            return;
        }
        if (step == Creating || step == Joining || step == Resuming) {
            snprintf(room, sizeof room, "%.12s", r.code);
            if (!room[0]) {
                step = Failed;
                set("No room code");
                return;
            }
            arc::saveWrite("last_room", room);
            if (step == Creating) {
                if (!sessions.start(room)) {
                    step = Failed;
                    set("Start failed");
                    return;
                }
                step = Starting;
                return;
            }
        }
        step = Online;
    }
    if (step != Online && step != Nearby)
        return;
    if ((wasOnline ? arc::match::poll(link) : arc::local::poll(link)) < 0) {
        step = Failed;
        set("Transport unavailable");
        playing = false;
        return;
    }
    if (link.state == ARC_LOCAL_LOST) {
        step = Failed;
        set("Lost link; no solo switch");
        playing = false;
        return;
    }
    if (link.state != ARC_LOCAL_PLAYING)
        return;
    if (link.slot >= 4) {
        step = Failed;
        set("Invalid player seat");
        return;
    }
    if (host) {
        for (unsigned i = 0; i < 4; i++) {
            unsigned bit = 1u << i;
            if ((priorMask & bit) && !(link.players & bit)) {
                authority.leave(i);
                if (i)
                    for (unsigned j = 1; j < 4; j++) {
                        bool mapped = false;
                        for (auto ix : authority.seatMap)
                            if (ix == j)
                                mapped = true;
                        if (!mapped) {
                            authority.ids[j] = 0;
                            authority.players[j] = Actor{};
                        }
                    }
            }
            if ((link.players & bit) && !(priorMask & bit))
                authority.join(i, i ? ++nextGuest : 1);
        }
        priorMask = link.players;
        if (link.size && link.sender > 0 && link.sender < 4)
            hostCommand(link.sender, link.data, link.size);
        if (step != Nearby)
            return;
        int n = pub.next(authority, link.data);
        if (n) {
            sub.recv(link.data, n);
            link.size = n;
            arc::local::send(link);
        }
    } else if (link.size && link.sender == (wasOnline ? 255 : 0))
        sub.recv(link.data, link.size);
    unsigned seat = link.slot;
    if (!sub.view.forSeat(seat, g.s))
        return;
    g.dirty = false;
    playing = true;
    auto &actor = sub.view.players[sub.view.map[seat]];
    if (waiting && actor.ack >= seq)
        waiting = false;
    if (!waiting && qSize && actor.ack != UINT32_MAX) {
        auto intent = queue[qHead];
        qHead = (qHead + 1) % InputCapacity;
        --qSize;
        key = intent.key;
        arg = intent.arg;
        seq = actor.ack + 1u;
        sendAt = 0;
        waiting = true;
    }
    if (waiting && (!sendAt || frame - sendAt >= 4)) {
        int n = commandPacket(link.data, seq, Action(key), arg);
        link.size = n;
        if (host)
            hostCommand(seat, link.data, n);
        else if (wasOnline)
            arc::match::send(link);
        else
            arc::local::send(link);
        sendAt = frame;
    }
}

bool Client::send(Action a, uint8_t argument) {
    if (!playing || link.slot >= 4 || sub.view.map[link.slot] >= 4 || qSize >= InputCapacity)
        return false;
    queue[(qHead + qSize) % InputCapacity] = {uint8_t(a), argument};
    ++qSize;
    return true;
}
} // namespace coop
