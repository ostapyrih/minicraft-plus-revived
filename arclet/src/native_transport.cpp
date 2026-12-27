#include "adapters/coop_client.h"

namespace coop {
void Client::resetView() {
    link = {};
    priorMask = declined = 0;
    assignment=choice=0; confirmProfile=false;
    frame = 0;
    playing = waiting = false;
    seq = sendAt = 0;
    qHead = qSize = 0;
    pick = 0;
}

bool Client::store() {
    if (state->authority.rev == diskRev)
        return true;
    if (!maps || !maps->put(state->authority,state->regions))
        return false;
    diskRev = state->authority.rev;
    return true;
}

void Client::hostCommand(unsigned seat, const uint8_t *p, int n) {
    if (!applyPacket(state->authority, seat, p, n))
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
        syncRoster();
        if (step!=Nearby)return;
        if (link.size && link.sender > 0 && link.sender < 4)
            hostCommand(link.sender, link.data, link.size);
        if (step != Nearby)
            return;
        uint32_t now = arc::sys().core->millis();
        if (state->lastMs)
            state->authority.advance(state->clock.elapse(now - state->lastMs));
        state->lastMs = now;
        if (now - state->savedMs >= 10000) {
            state->savedMs = now;
            if (!store()) { step = Failed; set("Host save failed"); return; }
        }
        int n = state->pub.next(state->authority, link.data);
        if (n) {
            state->sub.recv(link.data,n,&state->received,link.slot);
            link.size = n;
            arc::local::send(link);
        }
    } else if (link.size && link.sender == (wasOnline ? 255 : 0))
        state->sub.recv(link.data,link.size,&state->received,link.slot);
    unsigned seat = link.slot;
    if (!state->sub.view.forSeat(seat, g.s))
        return;
    g.window = state->received.depth>=0 ? &state->received : nullptr;
    g.dirty = false;
    playing = true;
    auto &actor = state->sub.view.players[state->sub.view.map[seat]];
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
    if (!playing || link.slot >= 4 || state->sub.view.map[link.slot] >= 4 || qSize >= InputCapacity)
        return false;
    queue[(qHead + qSize) % InputCapacity] = {uint8_t(a), argument};
    ++qSize;
    return true;
}
} // namespace coop
