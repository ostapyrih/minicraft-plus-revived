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
    if ((mode==1 || mode==2) && awaitingItems && !network.waiting && !network.qSize)
        openItems(mode);
    if ((mode==1 || mode==2) && rows.count &&
        (arc::pressed(ARC_BTN_START) || (arc::held(ARC_BTN_UP) && arc::pressed(ARC_BTN_B)))) {
        editFrom=mode; editRow=selection; __builtin_strcpy(edit,rows.query); page(Keyboard);
        return;
    }
    if ((mode==1 || mode==2) && rows.matches && arc::held(ARC_BTN_B) && (l || r)) {
        selection=rows.pageMatch(r?1:-1,mode==1,selection);
        return;
    }
    if (arc::pressed(!mode && (preferences&16)?ARC_BTN_A:ARC_BTN_B)) {
        if (mode) page(0); else openItems(1);
        return;
    }
    if (mode) {
        if (l || r) {
            if (mode==1 && l) page(Pause);
            else openItems(mode==1?2:1);
            return;
        }
        if (!rows.count) return;
        if (u || d) selection=(selection+(d?1:-1)+rows.count)%rows.count;
        if (arc::pressed(ARC_BTN_A)) {
            int id=rows.ids[selection];
            if (mode==1) {
                if (network.playing) network.send(coop::Craft,id);
                else game.make(id);
            } else {
                equipped=Item(id);
                page(0);
            }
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
        if (arc::pressed((preferences&16)?ARC_BTN_B:ARC_BTN_A)) {
            hint = nullptr;
            if (equipped!=ITEM_COUNT && game.s.items[equipped]) {
                bool used=network.playing ? network.send(coop::Place,equipped) : game.useItem(equipped);
                if (!used) hint="Cannot use here";
                else if (gear(equipped).t==rules::Bow || itemLamp(equipped)!=Lamp::None)
                    equipped=ITEM_COUNT;
                return;
            }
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
