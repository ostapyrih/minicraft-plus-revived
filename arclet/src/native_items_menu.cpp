#include "adapters/screen.h"
#include <arclet/game_ui.h>

namespace handheld {
void Screen::openItems(int tab) {
    if (game.s.pack.hand.qty && !network.playing) {
        if (!stow(game.s)) { hint="No drop space"; return; }
        game.dirty=true;
    }
    page(tab);
    dropChoice=-1;
    rows.matches=rows.position=0;
    rows.query[0]=0;
    equipped=ITEM_COUNT;
    awaitingItems=network.playing && (network.waiting || network.qSize);
    if (awaitingItems) { rows.count=0; return; }
    if (tab==2) {
        game.s.pack.sync(game.s.items,game.s.wear);
        rows.inventory(game.s.pack);
    } else {
        unsigned stations=1;
        for (unsigned i=1;i<=7;++i) if (game.station(i)) stations|=1u<<i;
        rows.crafting(game.s,stations);
    }
}

void Screen::itemDraw() {
    arc::game_ui::Painter ui(arc::sys());
    int w=arc::width(),h=arc::height();
    auto &s=game.s;
    char line[52];
    if (dropChoice>=0) {
        snprintf(line,sizeof line,"%s x%u",names[dropping.item],unsigned(dropping.qty));
        ui.label({11,0,w-12,8},line);
        icon(dropping.item,1,0);
        const char *choices[]={"Cancel","Drop one","Drop stack"};
        int step=mono?13:19;
        for (int i=0;i<3;i++) ui.button({1,12+i*step,w-2,step},choices[i],i==dropChoice);
        ui.softkeys({0,h-8,w,8},"A:select","B:back");
        return;
    }
    snprintf(line,sizeof line,"%s %d/%d",mode==1?"Crafting":"Inventory",rows.count?selection+1:0,rows.count);
    if (mode==2) snprintf(line,sizeof line,"Inventory %d/%u",rows.count,BagSlots);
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
            snprintf(line,sizeof line,"Wear %u/%d",unsigned(s.pack.slots[selection].wear),wearLimit(Item(id)));
        else snprintf(line,sizeof line,"%s x%u",names[id],unsigned(s.pack.slots[selection].qty));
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
        } else snprintf(line,sizeof line,"%s %u",names[entry],unsigned(s.pack.slots[i].qty));
        icon(mode==1?recipes[entry].out:Item(entry),1,9+(i-first)*step);
        ui.button({10,9+(i-first)*step,w-11,step},line,i==selection);
    }
    ui.softkeys({0,h-8,w,8},mode==1?"A:craft > Bag":"A:equip >Drop","B:back");
}
} // namespace handheld
