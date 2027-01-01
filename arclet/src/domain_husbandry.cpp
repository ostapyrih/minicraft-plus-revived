#include "domain/husbandry.h"
#include "domain/food.h"
#include "domain/game.h"
namespace play {
namespace {
constexpr Item dyes[]={Iwhitedye,Iblackdye,Ibluedye,Ibrowndye,Icyandye,Igraydye,Igreendye,Ilightbluedye,
                       Ilightgraydye,Ilimedye,Imagentadye,Iorangedye,Ipinkdye,Ipurpledye,Ireddye,Iyellowdye};
constexpr Item wool[]={Iwhitewool,Iblackwool,Ibluewool,Ibrownwool,Icyanwool,Igraywool,Igreenwool,Ilightbluewool,
                       Ilightgraywool,Ilimewool,Imagentawool,Iorangewool,Ipinkwool,Ipurplewool,Iredwool,Iyellowwool};
}
static Mob *reachableSheep(Game &g) {
    auto &s=g.s;
    for(auto &m:s.mobs) if(m.hp && m.depth==s.depth && (m.kind==Sheep || m.kind==ClippedSheep) &&
        s.inReach(m.x*16+8+m.offsetX(),m.y*16+8+m.offsetY(),12))return &m;
    return nullptr;
}
Item fleece(const Mob &m) {return wool[m.kindClock&15];}
bool dyeInFront(Game &g,Item item) {
    auto &s=g.s;
    for(unsigned i=0;i<16;++i) if(dyes[i]==item && s.items[item]) {
        auto m=reachableSheep(g);
        if (!m || (m->kind!=Sheep && m->kind!=ClippedSheep)) return false;
        m->kindClock=i;
        --s.items[item];
        s.pack.sync(s.items,s.wear);
        g.dirty=true;
        return true;
    }
    return false;
}
bool shearWhiteSheep(bool &clipped, bool shears, ShearEffects fx) {
    if (clipped || !shears)
        return false;
    clipped = true;
    fx.wool(fx.context);
    fx.wear(fx.context);
    return true;
}
bool shearInFront(Game &g) {
    auto &s = g.s;
    auto *m = reachableSheep(g);
    if (!m || (m->kind != Sheep && m->kind != ClippedSheep) || !s.items[Ishears])
        return false;
    if (!rewardRoom(s,1)) return false;
    bool clipped = m->kind == ClippedSheep;
    ShearEffects fx{&g,
                    [](void *ctx) {
                        auto &g = *static_cast<Game *>(ctx);
                        auto &s=g.s;
                        give(s, fleece(*reachableSheep(g)), 1 + random(g.s, 3));
                    },
                    [](void *ctx) {
                        auto &g = *static_cast<Game *>(ctx);
                        int remain = rules::maxDur(rules::Shears, 0) - g.s.wear[Ishears];
                        if (rules::spend(remain, false))
                            g.finishWear(Ishears, remain);
                    }};
    if (!shearWhiteSheep(clipped, true, fx))
        return false;
    m->kind = ClippedSheep;
    g.notice = Notice::Sheared;
    g.dirty = true;
    return true;
}
void grazeSheep(Game &g, Mob &m) {
    if ((m.kind != Sheep && m.kind != ClippedSheep) || g.tile(m.x, m.y, m.depth) != grass)
        return;
    // A coordinate/turn roll keeps passive grazing independent of player loot rolls.
    if (world::mix(g.s.seed ^ g.s.turn, m.x, m.y, m.depth) % 1000)
        return;
    if (recordHarvestChange(g.s, m.x, m.y, m.depth, dirt))
        m.kind = Sheep;
}
void collectSheepLoot(State &s, const Mob &m) {
    // Normal difficulty: two independent 1..2 rolls, rather than one replicated bundle.
    if (m.kind == Sheep)
        give(s, fleece(m), 1 + random(s, 2));
    give(s, Irawbeef, 1 + random(s, 2));
}
} // namespace play
