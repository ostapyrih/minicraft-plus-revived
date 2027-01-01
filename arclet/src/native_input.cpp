#include "adapters/screen.h"
#include "domain/chests.h"

namespace handheld {
void Screen::dropInput(bool u,bool d) {
    if (u || d) dropChoice=(dropChoice+(u?2:1))%3;
    if (arc::pressed(ARC_BTN_B)) { dropChoice=-1; return; }
    if (!arc::pressed(ARC_BTN_A)) return;
    int choice=dropChoice;
    dropChoice=-1;
    if (!choice) return;
    unsigned index=dropHeld?BagSlots:unsigned(selection);
    auto &s=game.s;
    if (!dropHeld && index>=s.pack.count) return;
    Stack current=dropHeld?s.pack.hand:s.pack.slots[index];
    if (current.item!=dropping.item || current.qty!=dropping.qty || current.wear!=dropping.wear) return;
    bool one=choice==1;
    if (network.playing) {
        auto action=dropHeld?(one?coop::DropHeldOne:coop::DropHeld):
            coop::Action((one?coop::DropOne:coop::DropStack)+index);
        if (!network.send(action,current.item)) return;
    } else {
        if (!discard(s,index,one)) { hint="No drop space"; return; }
        game.dirty=true;
    }
    if (!dropHeld) {
        int old=selection;
        openItems(2);
        if (rows.count) selection=old<rows.count?old:rows.count-1;
    }
}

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
    if (dropChoice>=0) { dropInput(u,d); return; }
    if (!mode) {
        // Do not turn use/drop into a bare-handed attack while the server is
        // applying an equipment change. Movement can still be queued.
        auto changing=[](unsigned key) { return key>=coop::Stow; };
        bool pending=network.playing && network.waiting && changing(network.key);
        if (network.playing) for (unsigned i=0;i<network.qSize;i++)
            pending|=changing(network.queue[(network.qHead+i)%coop::Client::InputCapacity].key);
        if (pending && (arc::pressed(ARC_BTN_A) || arc::pressed(ARC_BTN_B))) return;
        const auto &hand=game.s.pack.hand;
        equipped=hand.qty?hand.item:ITEM_COUNT;
        if (hand.qty && arc::held(ARC_BTN_A) && arc::held(ARC_BTN_B) &&
            (arc::pressed(ARC_BTN_A) || arc::pressed(ARC_BTN_B))) {
            dropHeld=true; dropping=hand; dropChoice=0;
            return;
        }
    }
    if (mode==2 && !awaitingItems && network.playing) {
        bool changed=rows.count!=game.s.pack.count;
        for (int i=0;!changed && i<rows.count;i++) changed=rows.ids[i]!=game.s.pack.slots[i].item;
        rows.inventory(game.s.pack);
        if (changed) rows.matches=rows.position=0;
        if (selection>=rows.count) selection=0;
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
        if (mode) page(0);
        else {
            if (network.playing && (game.s.pack.hand.qty || network.waiting || network.qSize))
                if (!network.send(coop::Stow)) return;
            openItems(1);
        }
        return;
    }
    if (mode) {
        if (l || r) {
            if (mode==2 && r && rows.count) {
                dropHeld=false; dropping=game.s.pack.slots[selection]; dropChoice=0;
            } else if (mode==1 && l) page(Pause);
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
                if (network.playing) {
                    if (!network.send(coop::Action(coop::EquipSlot+selection),id)) return;
                } else {
                    if (!equipSlot(game.s,selection)) return;
                    game.dirty=true;
                }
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
                for (int i = 0; i < (game.s.effects.ticks[Effects::Speed]?9:3); ++i)
                    game.walk(l ? -1 : r ? 1 : 0, (l || r) ? 0 : u ? -1 : 1);
        }
        if (arc::pressed((preferences&16)?ARC_BTN_B:ARC_BTN_A)) {
            hint = nullptr;
            swingStart=game.s.turn;
            swingX=game.s.dx; swingY=game.s.dy;
            swingTicks=5;
            swingItem=equipped;
            if (equipped!=ITEM_COUNT && game.s.items[equipped]) {
                auto tool=gear(equipped).t;
                if(tool!=rules::Sword && tool!=rules::Claymore && tool!=rules::Axe && tool!=rules::Pickaxe)
                    swingTicks=10;
                if (equipped==Ibook || equipped==Iantidious) {
                    book=equipped==Ibook ? 4 : 5;
                    page(Book);
                    return;
                }
                bool used=network.playing ? network.send(coop::Place,equipped) : game.useItem(equipped);
                if (!network.playing) game.s.pack.sync(game.s.items,game.s.wear);
                if (!used) hint="Cannot use here";
                else if (gear(equipped).t==rules::Bow || itemLamp(equipped)!=Lamp::None)
                {
                    if (network.playing) network.send(coop::Stow);
                    else stow(game.s);
                    equipped=ITEM_COUNT;
                }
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
