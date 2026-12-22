#include "adapters/screen.h"
#include "domain/chests.h"
#include <arclet/game_ui.h>
#include <stdio.h>
namespace handheld {
void Screen::chestInput(bool up, bool down, bool left, bool right) {
    const int natural=villageMenu ? facingVillage(game) : -1;
    if ((villageMenu ? natural<0 : !facingChest(game.s)) || arc::pressed(ARC_BTN_B)) {
        page(0);
        return;
    }
    if (!villageMenu && (left || right)) {
        takeFromChest = right;
        selection = 0;
        return;
    }
    const auto available=villageMenu ? villageOffers(game,unsigned(natural)) : village::Loot{};
    int n=villageMenu?int(available.size):int(ITEM_COUNT);
    if(!n){page(0);return;}
    if(selection>=n)selection=n-1;
    if (up || down) {
        selection = (selection + (down ? 1 : -1) + n) % n;
        return;
    }
    if (arc::pressed(ARC_BTN_A)) {
        Item item=villageMenu?available.slots[selection].item:Item(selection);
        // A remote withdrawal may have compacted the visible rows since the last frame.
        // Never reinterpret A as taking a different item than the player saw highlighted.
        if(villageMenu && shownVillageItem!=item)return;
        if (network.playing)
            network.send(takeFromChest ? coop::Withdraw : coop::Deposit, item);
        else
            transferItem(game, item, takeFromChest);
    }
}
void Screen::chestDraw() {
    auto *c = villageMenu ? nullptr : facingChest(game.s);
    int natural=villageMenu ? facingVillage(game) : -1;
    if (!c && natural<0)return;
    const auto available=villageMenu ? villageOffers(game,unsigned(natural)) : village::Loot{};
    int n=villageMenu?int(available.size):int(ITEM_COUNT);
    if(!n)return;
    if(selection>=n)selection=n-1;
    if(villageMenu)shownVillageItem=available.slots[selection].item;
    arc::game_ui::Painter ui(arc::sys());
    int w = arc::width(), h = arc::height();
    ui.label({0, 0, w, 8}, villageMenu ? "VILLAGE LOOT:TAKE" : takeFromChest ? "< PUT   CHEST:TAKE" : "CHEST:PUT   TAKE >");
    int first = selection < 2 ? 0 : selection - 2;
    if(n>=4 && first+4>n)first=n-4;
    for (int i = first; i<n && i<first+4; i++) {
        char line[45];Item item=villageMenu?available.slots[i].item:Item(i);
        unsigned q = villageMenu ? available.slots[i].count : takeFromChest ? countInChest(*c,item) : game.s.items[item];
        snprintf(line, sizeof line, "%s %u", names[item], q);
        ui.button({1, 10 + (i - first) * (mono ? 9 : 17), w - 2, mono ? 9 : 17}, line, i == selection);
    }
    ui.softkeys({0, h - 8, w, 8}, villageMenu ? "A:take 1" : "A:move 1", "B:back");
}
} // namespace handheld
