#include "domain/game.h"
#include "domain/husbandry.h"
#include "domain/construction.h"

namespace play {
bool Game::move(int dx, int dy) {
    if(s.fishingLine.active)s.fishingLine=fishing::Line{};
    s.dx = dx;
    s.dy = dy;
    int x = s.x + dx, y = s.y + dy;
    bool canStep=traversable(x,y) || (x>=-32000&&x<=32000&&y>=-32000&&y<=32000&&s.depth!=KnightHall&&tile(x,y,s.depth)==hole);
    bool ok = canStep && !mob(x, y) && !wizardAt(*this, x, y) && !knightAt(*this,x,y);
    if (ok) {
        s.x = x;
        s.y = y;
        ++s.steps;
        collectAtFeet(*this);
        s.damage = 0;
    }
    tick();
    return ok;
}

bool Game::takeStairs(Tile t, int x, int y) {
    int d = connectedLayer(s.depth, t);
    if (d == Dungeon && s.wizard.phase != WizardPhase::Beaten) {
        notice = Notice::DungeonLocked;
        return false;
    }
    if (d < 0)
        return false;
    Tile opposite=t==stairsdown?stairsup:stairsdown;
    if (tile(x,y,d)!=opposite && !set(s,x,y,d,opposite)) {
        notice = Notice::WorldEditLimit;
        return false;
    }
    s.depth = d;
    s.x = x;
    s.y = y;
    collectAtFeet(*this);
    s.damage = 0;
    notice = d == Dungeon ? Notice::EnteredDungeon
             : d == Sky   ? Notice::ReachedSky
             : d          ? Notice::Underground
                          : Notice::Surface;
    tick();
    return true;
}

bool Game::action() {
    if(s.fishingLine.active){notice=Notice::LineOut;tick();return true;}
    int x = s.x + s.dx, y = s.y + s.dy, d = s.depth;
    if(collectFrom(*this,s.x,s.y)||collectFrom(*this,x,y)){tick();return true;}
    if(s.heldLamp!=Lamp::None || lampAt(s.lamps,x,y,d)>=0) return placeOrTakeLamp(*this,x,y);
    if((s.bedVotes & (1u<<activeActor)) || tile(x,y,d)==whitebedtile)return useBed(*this);
    if (s.archery.equipped)
        return useBow(*this);
    if(knightPassage(*this))return true;
    if(knightAt(*this,x,y))return useKnight(*this);
    Tile t = tile(x, y, d);
    if (wizardAt(*this, x, y))
        return strikeWizard(*this);
    if(shearInFront(*this))return true;
    if (auto *m = mob(x, y))
        return strike(*m);
    if (t == stairsdown || t == stairsup)
        return takeStairs(t, x, y);
    Tile under = tile(s.x, s.y, d);
    if ((under == stairsdown || under == stairsup) && pass(t, false))
        return takeStairs(under, s.x, s.y);
    if (t == door || t == opendoor || t == obsidiandoor || t == openobsidiandoor) {
        bool wood = t == door || t == opendoor;
        int data = t == opendoor || t == openobsidiandoor;
        if (data && constructionOccupied(*this,x,y)) return false;
        hurtDoor(true, data);
        if (!set(s, x, y, d, wood ? (data ? opendoor : door) : (data ? openobsidiandoor : obsidiandoor)))
            return false;
        tick();
        return true;
    }
    if (t == workbench || t == furnacestation || t == anvilstation || t == ovenstation || t==loomstation || t==enchanterstation) {
        notice = Notice::BCrafting;
        return false;
    }
    if (t == wallplank || t == fence) {
        auto axe = best(rules::Axe);
        if (axe != ITEM_COUNT && !s.stamina) {
            notice = Notice::RecoveringStamina;
            tick();
            return false;
        }
        return axe != ITEM_COUNT && useConstruction(*this,axe);
    }
    if(t==treesapling) return uprootSapling(*this,x,y);
    if(isCrop(t)) return harvestCrop(*this,x,y);
    return harvest(t, x, y, d);
}
} // namespace play
