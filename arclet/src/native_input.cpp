#include "adapters/screen.h"
#include "domain/chests.h"

namespace handheld {
void Screen::input() {
    bool u = arc::repeat(ARC_BTN_UP), d = arc::repeat(ARC_BTN_DOWN), l = arc::repeat(ARC_BTN_LEFT),
         r = arc::repeat(ARC_BTN_RIGHT);
    if(network.assignment && network.host && network.step==coop::Client::Nearby){
        if(u||d)network.guestSelection(d?1:-1);
        if(arc::pressed(ARC_BTN_B))network.guestDecision(false);
        else if(arc::pressed(ARC_BTN_A))network.guestDecision(true);
        return;
    }
    if (mode == ChestPage) {
        chestInput(u, d, l, r);
        return;
    }
    if (mode >= Home) {
        menuInput(u, d, l, r);
        return;
    }
    if (mode == 4) {
        if (arc::pressed(ARC_BTN_B)) {
            network.stop(game);
            if (network.step == coop::Client::Solo)
                page(Home);
        } else if (arc::pressed(ARC_BTN_A))
            network.lobbyAction();
        else if (u || d)
            network.pick = (network.pick + (d ? 1 : 3)) % 4;
        return;
    }
    if (arc::pressed(ARC_BTN_B)) {
        mode = mode ? 0 : 1;
        selection = 0;
        hint = "A choose  <> tabs";
        return;
    }
    if (mode) {
        if (l || r) {
            mode = r ? (mode == 1 ? 2 : Pause) : (mode == 1 ? Pause : 1);
            selection = 0;
            return;
        }
        int n = mode == 1 ? NR : int(ITEM_COUNT);
        if (u || d)
            selection = (selection + (d ? 1 : -1) + n) % n;
        if (arc::pressed(ARC_BTN_A)) {
            hint = nullptr;
            if (network.playing)
                network.send(mode == 1 ? coop::Craft : coop::Place, selection);
            else if (mode == 1)
                game.make(selection);
            else if (!game.useItem(Item(selection)))
                hint = selection==Iobsidianheart && game.notice==Notice::HealthLimit ? nullptr : "Cannot use here";
        }
    } else {
        l |= arc::held(ARC_BTN_LEFT);
        r |= arc::held(ARC_BTN_RIGHT);
        u |= arc::held(ARC_BTN_UP);
        d |= arc::held(ARC_BTN_DOWN);
        if (l || r || u || d) {
            hint = nullptr;
            // Three 60 Hz simulation steps per 20 Hz display frame.
            if (network.playing)
                network.send(l ? coop::Left : r ? coop::Right : u ? coop::Up : coop::Down, 3);
            else
                for (int i = 0; i < 3; ++i)
                    game.walk(l ? -1 : r ? 1 : 0, (l || r) ? 0 : u ? -1 : 1);
        }
        if (arc::pressed(ARC_BTN_A)) {
            hint = nullptr;
            const bool natural=facingVillage(game)>=0;
            if (natural || facingChest(game.s)) {
                takeFromChest = villageMenu = natural;
                shownVillageItem=ITEM_COUNT;
                page(ChestPage);
                return;
            }
            if (network.playing)
                network.send(coop::Use);
            else
                game.action();
        }
    }
}
} // namespace handheld
