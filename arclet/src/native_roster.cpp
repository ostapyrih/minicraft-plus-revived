#include "adapters/coop_client.h"
#include "storage/local_roster.h"
namespace coop {
void Client::syncRoster() {
    auto before = state->authority.rev;
    // All disappearing routes must be detached BEFORE offering their characters.
    for (unsigned i = 0; i < 4; i++)
        if (!(link.players & (1u << i))) {
            if (priorMask & (1u << i))
                state->authority.leave(i);
            declined &= ~(1u << i);
            if (assignment == i) {
                assignment = 0;
                confirmProfile = false;
            }
        }
    priorMask = link.players;
    if ((link.players & 1) && state->authority.seatMap[0] == 255)
        state->authority.join(0, localroster::key(0));
    for (unsigned i = 1; i < 4; i++)
        if ((link.players & (1u << i)) && state->authority.seatMap[i] == 255 && !(declined & (1u << i))) {
            if (localroster::hasReserved(state->authority) || !localroster::firstVacant(state->authority)) {
                if (!assignment) {
                    assignment = i;
                    choice = localroster::firstVacant(state->authority) ? localroster::New : localroster::Deny;
                    confirmProfile = false;
                }
            } else
                localroster::bind(state->authority, i, localroster::New);
        }
    // A disconnect/admission, without any further gameplay, is itself durable.
    if (before != state->authority.rev && !store()) {
        set("Host save failed; stopped");
        step = Failed;
        playing = false;
    }
}
void Client::guestSelection(int direction) {
    if (assignment && !confirmProfile)
        choice = localroster::nextChoice(state->authority, choice, direction);
}
void Client::guestDecision(bool accept) {
    if (!host || step != Nearby || !assignment || !(link.players & (1u << assignment)))
        return;
    if (!accept && confirmProfile) {
        confirmProfile = false;
        return;
    }
    if (!accept || choice == localroster::Deny) {
        declined |= 1u << assignment;
    } else {
        if (choice && !confirmProfile) {
            confirmProfile = true;
            return;
        }
        if (!localroster::bind(state->authority, assignment, choice))
            return;
        if (!store()) {
            step = Failed;
            playing = false;
            set("Host save failed; stopped");
        }
    }
    assignment = 0;
    confirmProfile = false;
}
const char *Client::guestDetail(char (&out)[48]) const {
    if (choice == localroster::New)
        return "New: empty profile";
    if (choice == localroster::Deny)
        return "Don't admit";
    const auto &p = state->authority.players[choice];
    // Compact reminder for a human decision, never an identity credential.
    for (unsigned i = 0; i < ITEM_COUNT; i++)
        if (p.items[i]) {
            snprintf(out, sizeof out, "%c: %u %.12s", int('A' + choice - 1), unsigned(p.items[i]), names[i]);
            return out;
        }
    snprintf(out, sizeof out, "%c: %u HP, at %d,%d", int('A' + choice - 1), unsigned(p.hp), p.x, p.y);
    return out;
}
} // namespace coop
