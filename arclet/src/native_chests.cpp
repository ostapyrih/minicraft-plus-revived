#include "adapters/screen.h"
#include "domain/chests.h"
#include <arclet/game_ui.h>
#include <stdio.h>
namespace handheld {
void Screen::chestInput(bool up, bool down, bool left, bool right) {
    if (!facingChest(game.s) || arc::pressed(ARC_BTN_B)) {
        page(0);
        return;
    }
    if (left || right) {
        takeFromChest = right;
        selection = 0;
        return;
    }
    if (up || down) {
        selection = (selection + (down ? 1 : -1) + ITEM_COUNT) % ITEM_COUNT;
        return;
    }
    if (arc::pressed(ARC_BTN_A)) {
        if (network.playing)
            network.send(takeFromChest ? coop::Withdraw : coop::Deposit, selection);
        else
            transferItem(game, Item(selection), takeFromChest);
    }
}
void Screen::chestDraw() {
    auto *c = facingChest(game.s);
    if (!c)
        return;
    arc::game_ui::Painter ui(arc::sys());
    int w = arc::width(), h = arc::height();
    ui.label({0, 0, w, 8}, takeFromChest ? "< PUT   CHEST:TAKE" : "CHEST:PUT   TAKE >");
    int first = selection < 2 ? 0 : selection - 2;
    if (first + 4 > ITEM_COUNT)
        first = ITEM_COUNT - 4;
    for (int i = first; i < first + 4; i++) {
        char line[45];
        unsigned q = takeFromChest ? countInChest(*c, Item(i)) : game.s.items[i];
        snprintf(line, sizeof line, "%s %u", names[i], q);
        ui.button({1, 10 + (i - first) * (mono ? 9 : 17), w - 2, mono ? 9 : 17}, line, i == selection);
    }
    ui.softkeys({0, h - 8, w, 8}, "A:move 1", "B:back");
}
} // namespace handheld
