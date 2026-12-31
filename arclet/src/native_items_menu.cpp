#include "adapters/screen.h"
#include <arclet/game_ui.h>

namespace handheld {
void Screen::openItems(int tab) {
    page(tab);
    rows.matches=rows.position=0;
    rows.query[0]=0;
    equipped=ITEM_COUNT;
    awaitingItems=network.playing && (network.waiting || network.qSize);
    if (awaitingItems) { rows.count=0; return; }
    if (tab==2) {
        rows.inventory(game.s);
    } else {
        unsigned stations=1;
        for (unsigned i=1;i<=6;++i) if (game.station(i)) stations|=1u<<i;
        rows.crafting(game.s,stations);
    }
}

void Screen::itemDraw() {
    arc::game_ui::Painter ui(arc::sys());
    int w=arc::width(),h=arc::height();
    auto &s=game.s;
    char line[52];
    snprintf(line,sizeof line,"%s %d/%d",mode==1?"Crafting":"Inventory",rows.count?selection+1:0,rows.count);
    if (rows.query[0] && !rows.matches) snprintf(line,sizeof line,"No matches");
    if (rows.matches>1) snprintf(line,sizeof line,"B+<> %.6s %d/%d",rows.query,rows.position+1,rows.matches);
    ui.label({1,0,w-2,8},line);
    if (awaitingItems) {
        ui.label({1,h/2,w-2,8},"Syncing inventory");
        ui.softkeys({0,h-8,w,8},"","B:back");
        return;
    }
    if (!rows.count) {
        ui.label({2,h/2,w-4,8},"Empty");
        ui.softkeys({0,h-8,w,8},"< Craft","B:back");
        return;
    }
    int id=rows.ids[selection];
    int bottom=h-9;
    if (mode==1) {
        const auto &r=recipes[id];
        Item cost[]={r.a,r.b,r.c,r.d};
        int qty[]={r.qa,r.qb,r.qc,r.qd};
        for (int k=3;k>=0;--k) if (qty[k]) {
            bottom-=(mono && r.qd) ? 7 : 8;
            snprintf(line,sizeof line,"%s %u/%d",names[cost[k]],unsigned(s.items[cost[k]]),qty[k]);
            ui.label({1,bottom,w-2,8},line);
        }
        bottom-=8;
        snprintf(line,sizeof line,"Have %u  Make %u",unsigned(s.items[r.out]),unsigned(r.qty));
        ui.label({1,bottom,w-2,8},line);
    } else {
        bottom-=9;
        if (wearLimit(Item(id)))
            snprintf(line,sizeof line,"Wear %u/%d",unsigned(s.wear[id]),wearLimit(Item(id)));
        else snprintf(line,sizeof line,"%s x%u",names[id],unsigned(s.items[id]));
        ui.label({1,bottom,w-2,8},line);
    }
    int step=mono?9:12;
    int visible=(bottom-9)/step;
    if (visible<1) visible=1;
    int first=selection<visible ? 0 : selection-visible+1;
    for (int i=first;i<first+visible && i<rows.count;++i) {
        int entry=rows.ids[i];
        if (mode==1) {
            const auto &r=recipes[entry];
            snprintf(line,sizeof line,"%s%s",craftable(s,r)?"+ ":"",names[r.out]);
        } else snprintf(line,sizeof line,"%s %u",names[entry],unsigned(s.items[entry]));
        ui.button({1,9+(i-first)*step,w-2,step},line,i==selection);
    }
    ui.softkeys({0,h-8,w,8},mode==1?"A:craft > Bag":"A:equip","B:back");
}
} // namespace handheld
