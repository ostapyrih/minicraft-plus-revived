#include "coop/session.h"
#include "domain/chests.h"

namespace coop {
void Actor::read(const State &s) {
    effects=s.effects;
    pack=s.pack;
    pack.sync(s.items,s.wear);
    heldLamp=s.heldLamp;
    home=s.home;
    archery = s.archery;
    fishingLine=s.fishingLine;
    armor=s.armor;
    hearts=s.hearts;
    x = s.x;
    y = s.y;
    dx = s.dx;
    dy = s.dy;
    depth = s.depth;
    hp = s.hp;
    pixelX = s.pixelX; pixelY = s.pixelY;
    steps = s.steps;
    hunger = s.hunger;
    stamina = s.stamina;
    for (int i = 0; i < ITEM_COUNT; i++) {
        items[i] = s.items[i];
        wear[i] = s.wear[i];
    }
}

void Actor::apply(State &s) const {
    s.effects=effects;
    s.pack=pack;
    s.heldLamp=heldLamp;
    s.home=home;
    s.archery = archery;
    s.fishingLine=fishingLine;
    s.armor=armor;
    s.hearts=hearts;
    s.x = x;
    s.y = y;
    s.dx = dx;
    s.dy = dy;
    s.depth = depth;
    s.hp = hp;
    s.pixelX = pixelX; s.pixelY = pixelY;
    s.steps = steps;
    s.hunger = hunger;
    s.stamina = stamina;
    for (int i = 0; i < ITEM_COUNT; i++) {
        s.items[i] = items[i];
        s.wear[i] = wear[i];
    }
}

bool Actor::valid() const {
    return heldLamp<=Lamp::Gold && validHome(home) && fishing::validLine(fishingLine) && validArchery(archery) && validArmor(armor) && x >= -32000 && x <= 32000 && y >= -32000 &&
           y <= 32000 && dx * dx + dy * dy == 1 && validLayer(depth) && validVitality(hearts, hp) &&
           stamina <= 10 && hunger <= 10;
}

void Session::open(uint32_t seed) {
    regions = nullptr;
    g.start(seed);
    for (auto &p : players)
        p = Actor{};
    for (auto &i : ids)
        i = 0;
    for (auto &m : seatMap)
        m = 255;
    rev = 1;
}

bool Session::join(unsigned seat, uint64_t id) {
    if (seat >= 4 || !id || rev == UINT32_MAX)
        return false;
    unsigned index = 4;
    for (unsigned i = 0; i < 4; i++)
        if (ids[i] == id) {
            index = i;
            break;
        }
    if (index == 4)
        for (unsigned i = 0; i < 4; i++)
            if (!ids[i]) {
                index = i;
                break;
            }
    if (index == 4)
        return false;
    if (seatMap[seat] == index)
        return true;
    if (seatMap[seat] != 255)
        return false;
    for (unsigned i = 0; i < 4; i++)
        if (seatMap[i] == index)
            return false;
    g.s.bedVotes=0; // No votes transfer across roster changes.
    ids[index] = id;
    seatMap[seat] = index;
    ++rev;
    return true;
}

void Session::leave(unsigned seat) {
    if (seat < 4 && seatMap[seat] != 255 && rev < UINT32_MAX) {
        g.s.bedVotes=0;
        g.earned[seatMap[seat]]=0;
        seatMap[seat] = 255;
        bool occupied=false;for(auto ix:seatMap)if(ix<4&&players[ix].depth==KnightHall)occupied=true;
        if(!occupied)settleKnight(g);
        ++rev;
    }
}

void Session::bind(unsigned seat) {
    auto &p = players[seatMap[seat]];
    p.apply(g.s);
    g.otherHallPlayers=false;
    for(auto mapped:seatMap)if(mapped<4 && mapped!=seatMap[seat] && players[mapped].depth==KnightHall)g.otherHallPlayers=true;
    g.activeActor=seatMap[seat];
    if (regions) g.window=&regions[g.activeActor];
    for(auto ix:seatMap)if(ix<4 && ix!=g.activeActor) {
        auto &q=players[ix]; g.peers[ix]={&q.x,&q.y,&q.depth,&q.hp,&q.armor,&q.home,&q.fishingLine,q.items,q.wear,&q.archery,&q.heldLamp,&q.pixelX,&q.pixelY,&q.pack};
    }
}

// Exactly one shared world update per tick, independent of packet count.
void Session::advance(unsigned ticks) {
    if (!ticks || rev == UINT32_MAX) return;
    unsigned seat = 0;
    while (seat < 4 && seatMap[seat] >= 4) ++seat;
    if (seat == 4) return;
    bind(seat);
    for (unsigned i = 0; i < ticks; ++i) {
        g.tick();
        for (auto index : seatMap) if (index < 4 && index != g.activeActor) {
            auto &p = players[index];
            p.effects.advance(p.hp);
            advanceVitals(g.s.turn, p.stamina, p.hunger, p.hp, p.hearts);
            if (g.s.turn % 4 || (!p.fishingLine.active && !p.archery.shot.life)) continue;
            auto &primary = players[g.activeActor];
            primary.read(g.s);
            p.apply(g.s);
            auto owner=g.activeActor;
            g.activeActor=index;
            tickFishing(g);
            tickArrow(g);
            p.read(g.s);
            g.activeActor=owner;
            primary.apply(g.s);
        }
    }
    players[seatMap[seat]].read(g.s);
    for (auto &peer : g.peers) peer = {};
    g.activeActor = 0;
    ++rev;
}

bool Session::cmd(unsigned seat, uint32_t seq, Action key, unsigned arg) {
    const unsigned slot=unsigned(key)%32;
    const bool indexed=key>=EquipSlot && key<DropStack+BagSlots && slot<BagSlots;
    if (seat>=4 || seatMap[seat]>=4 || !seq || rev==UINT32_MAX || key<Left ||
        (key>DropHeldOne && !indexed) ||
        (key<=Down ? arg>3 : key==Craft ? arg>=unsigned(NR) :
         key==Use || key==Stow ? arg!=0 : arg>=ITEM_COUNT)) return false;
    auto &p = players[seatMap[seat]];
    if (seq != p.ack + 1u)
        return false;
    bind(seat);
    if(key!=Use)cancelRest(g,g.activeActor);
    switch (key) {
    case Left:
    case Right:
    case Up:
    case Down: {
        int dx = (key == Right) - (key == Left), dy = (key == Down) - (key == Up);
        if (!arg) g.move(dx, dy); // legacy packets
        else for (unsigned i = 0; i < arg*(g.s.effects.ticks[Effects::Speed]?3u:1u); ++i) g.walk(dx, dy);
        break;
    }
    case Use:
        g.action();
        break;
    case Craft:
        g.make(arg);
        break;
    case Deposit:
    case Withdraw:
        transferItem(g, Item(arg), key == Withdraw);
        break;
    case Place:
        if (!g.s.pack.hand.qty || g.s.pack.hand.item==Item(arg)) g.useItem(Item(arg));
        break;
    case Stow:
        stow(g.s);
        break;
    case DropHeld:
    case DropHeldOne:
        if (g.s.pack.hand.qty && g.s.pack.hand.item==Item(arg))
            discard(g.s,BagSlots,key==DropHeldOne);
        break;
    default:
        g.s.pack.sync(g.s.items,g.s.wear);
        if (slot<g.s.pack.count && g.s.pack.slots[slot].item==Item(arg)) {
            if (key<DropOne) equipSlot(g.s,slot);
            else discard(g.s,slot,key<DropStack);
        }
        break;
    }
    for(auto &peer:g.peers)peer={};
    g.activeActor=0;
    p.read(g.s);
    p.ack = seq;
    ++rev;
    return true; // Rejected gameplay actions still ACK; no repeated spend/drop.
}
} // namespace coop
