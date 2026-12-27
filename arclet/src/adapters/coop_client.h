// GPL-3.0. One game command protocol; two official Arclet transports.
#pragma once
#include "local_maps.h"
#include <arclet/arclet.h>
#include <arclet/sessions.h>
#include <stdio.h>
#include <string.h>
namespace coop {
// Singleplayer never needs the network snapshots or the host's world copy.
struct RoomState {
    Session authority{};
    TileWindow regions[4]{};
    TileWindow received{};
    WorldClock clock{};
    uint32_t lastMs = 0, savedMs = 0;
    Publisher pub{};
    Subscriber sub{};
    State solo{};
};
struct Client {
    localmaps::Maps *maps = nullptr;
    char invite[13]{};
    void inviteCode(const char *s);
    enum Step {
        Solo,
        Nearby,
        Creating,
        Starting,
        Finding,
        Joining,
        Resuming,
        Inviting,
        Online,
        Closing,
        Failed
    };
    Step step = Solo;
    bool host = false, playing = false, wasOnline = false, waiting = false;
    ArcLocal link{};
    arc::Sessions sessions;
    RoomState *state = nullptr;
    const View &remoteView() const { return state->sub.view; }
    bool soloDirty = false;
    uint32_t seq = 0, sendAt = 0, frame = 0, diskRev = 0;
    uint8_t key = 0, arg = 0;
    struct Intent {
        uint8_t key, arg;
    };
    static constexpr unsigned InputCapacity = 12;
    Intent queue[InputCapacity]{};
    unsigned qHead = 0, qSize = 0;
    uint8_t priorMask = 0;
    unsigned assignment=0, choice=0;
    uint8_t declined=0;
    bool confirmProfile=false;
    void guestSelection(int direction);
    void guestDecision(bool accept);
    void syncRoster();
    const char *guestDetail(char (&out)[48]) const;
    int pick = 0;
    char note[40] = "", room[13]{};
    void set(const char *s);
    void resetView();
    bool begin(Game &g, int option);
    bool store();
    void done(Game &g);
    void stop(Game &g);
    void hostCommand(unsigned seat, const uint8_t *p, int n);
    void poll(Game &g);
    bool send(Action a, uint8_t argument = 0);
    void lobbyAction();
    const char *status() const;
};
} // namespace coop
