#include "domain/game.h"
#include "domain/husbandry.h"
#include "domain/construction.h"

namespace play {
// Resolve the leading edge against every tile touched by the body. Keeping
// offsets centred makes existing tile queries and negative positions agree.
bool Game::walk(int dx, int dy) {
    if (dx * dx + dy * dy != 1) return false;
    s.dx = dx;
    s.dy = dy;
    ++s.steps;
    if (s.fishingLine.active) s.fishingLine = fishing::Line{};
    int px = s.pixelX + dx, py = s.pixelY + dy;
    auto tileDelta = [](int v) { return (v >= 8) - (v < -8); };
    auto open = [&](int x, int y) {
        if (x == s.x && y == s.y) return true;
        if (x < -32000 || x > 32000 || y < -32000 || y > 32000) return false;
        if (!traversable(x,y) && (s.depth == KnightHall || tile(x,y,s.depth) != hole)) return false;
        auto occupant=mob(x,y);
        return (!occupant || occupant->passive()) && !wizardAt(*this,x,y) && !knightAt(*this,x,y);
    };
    bool moved = true;
    const int front = dx ? tileDelta(px + dx * 4) : tileDelta(py + dy * 3);
    if (front) {
        int side = dx ? py : px, radius = dx ? 3 : 4;
        for (int i = tileDelta(side - radius); i <= tileDelta(side + radius); ++i)
            if (!open(s.x + (dx ? front : i), s.y + (dx ? i : front))) moved = false;
    }
    // Entity.moveByEntityHitBoxChecks only blocks newly entered bounds.
    int nextX=s.x*16+8+px,nextY=s.y*16+8+py;
    for(const auto &m:s.mobs) if(m.hp && m.depth==s.depth && m.passive() &&
        m.touchesPlayer(nextX,nextY) && !m.touchesPlayer(nextX-dx,nextY-dy)) return false;
    if (moved) {
        int tx = tileDelta(px), ty = tileDelta(py);
        s.pixelX = int8_t(px - tx * 16);
        s.pixelY = int8_t(py - ty * 16);
        s.x += tx;
        s.y += ty;
        if (s.ground.count) touchDrops(*this,s.x*16+8+s.pixelX-dx,s.y*16+8+s.pixelY-dy);
        if (tx || ty) {
            collectAtFeet(*this);
            s.damage = 0;
        }
    }
    dirty = true;
    return moved;
}

bool Game::move(int dx, int dy) {
    if(s.fishingLine.active)s.fishingLine=fishing::Line{};
    s.dx = dx;
    s.dy = dy;
    int x = s.x + dx, y = s.y + dy;
    bool canStep=traversable(x,y) || (x>=-32000&&x<=32000&&y>=-32000&&y<=32000&&s.depth!=KnightHall&&tile(x,y,s.depth)==hole);
    bool ok = canStep && !mob(x, y) && !wizardAt(*this, x, y) && !knightAt(*this,x,y);
    if (ok) {
        int ox=s.x*16+8+s.pixelX,oy=s.y*16+8+s.pixelY;
        s.pixelX = s.pixelY = 0;
        s.x = x;
        s.y = y;
        if (s.ground.count) touchDrops(*this,ox,oy);
        ++s.steps;
        collectAtFeet(*this);
        s.damage = 0;
    }
    dirty = true;
    return ok;
}

bool Game::takeStairs(Tile t, int x, int y) {
    int d = connectedLayer(s.depth, t);
    if (d == Dungeon && !s.wizard.defeated()) {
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
    if (d==GemCave) award(Award::lowest_caves);
    if (d==Dungeon) award(Award::obsidian_dungeon);
    s.pixelX = s.pixelY = 0;
    s.x = x;
    s.y = y;
    collectAtFeet(*this);
    s.damage = 0;
    notice = d == Dungeon ? Notice::EnteredDungeon
             : d == Sky   ? Notice::ReachedSky
             : d          ? Notice::Underground
                          : Notice::Surface;
    dirty = true;
    return true;
}

bool Game::action() {
    if(s.fishingLine.active){notice=Notice::LineOut;dirty = true;return true;}
    int x = s.targetX(), y = s.targetY(), d = s.depth;
    if(collectFrom(*this,s.x,s.y)||collectFrom(*this,x,y)){dirty = true;return true;}
    if(s.heldLamp!=Lamp::None || lampAt(s.lamps,x,y,d)>=0) return placeOrTakeLamp(*this,x,y);
    if((s.bedVotes & (1u<<activeActor)) || bedTile(tile(x,y,d)))return useBed(*this);
    if (s.archery.equipped)
        return useBow(*this);
    if(knightPassage(*this))return true;
    if(knightAt(*this,x,y))return useKnight(*this);
    Tile t = tile(x, y, d);
    if (t==tnttile) return ignite(*this,x,y);
    if (wizardAt(*this, x, y))
        return strikeWizard(*this);
    if(shearInFront(*this))return true;
    bool hit=false;
    for (auto &m:s.mobs)
        if(m.hp && m.depth==d && s.inReach(m.x*16+8+m.offsetX(),m.y*16+8+m.offsetY()))
            hit=strike(m)||hit;
    if(hit) {
        if(t==tree || t==rock || t==hardrock) harvest(t,x,y,d);
        return true;
    }
    if (t == stairsdown || t == stairsup)
        return takeStairs(t, x, y);
    Tile under = tile(s.x, s.y, d);
    if ((under == stairsdown || under == stairsup) && pass(t, false))
        return takeStairs(under, s.x, s.y);
    if(flowerTile(t)) return dismantle(*this,ITEM_COUNT,x,y,t);
    if (t==stonedoortile || t==openstonegate) {
        if (t==openstonegate && constructionOccupied(*this,x,y)) return false;
        if (!set(s,x,y,d,t==openstonegate?stonedoortile:openstonegate)) return false;
        dirty=true;
        return true;
    }
    if (t == door || t == opendoor || t == obsidiandoor || t == openobsidiandoor) {
        bool wood = t == door || t == opendoor;
        int data = t == opendoor || t == openobsidiandoor;
        if (data && constructionOccupied(*this,x,y)) return false;
        hurtDoor(true, data);
        if (!set(s, x, y, d, wood ? (data ? opendoor : door) : (data ? openobsidiandoor : obsidiandoor)))
            return false;
        dirty = true;
        return true;
    }
    if (t == workbench || t == furnacestation || t == anvilstation || t == ovenstation || t==loomstation || t==enchanterstation || t==dyevatstation) {
        notice = Notice::BCrafting;
        return false;
    }
    if (t == wallplank || t == fence) {
        auto axe = best(rules::Axe);
        if (axe != ITEM_COUNT && !s.stamina && !s.effects.ticks[Effects::Energy]) {
            notice = Notice::RecoveringStamina;
            dirty = true;
            return false;
        }
        return axe != ITEM_COUNT && useConstruction(*this,axe);
    }
    if(t==treesapling) return uprootSapling(*this,x,y);
    if(isCrop(t)) return harvestCrop(*this,x,y);
    return harvest(t, x, y, d);
}
} // namespace play
