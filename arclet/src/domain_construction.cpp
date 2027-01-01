#include "domain/construction.h"
#include "domain/game.h"

namespace play {
namespace {
constexpr Item placed[]={
    Istonebrick,Iornatestone,Iornatewood,Istonedoor,Istonewall,Istonefence,Iobsidianfence,
    Icactus,Itnt,Iblackbed,Ibluebed,Ibrownbed,Icyanbed,Igraybed,
    Igreenbed,Ilightbluebed,Ilightgraybed,Ilimebed,Imagentabed,Iorangebed,Ipinkbed,
    Ipurplebed,Iredbed,Iyellowbed,Iwhitewool,Iblackwool,Ibluewool,Ibrownwool,
    Icyanwool,Igraywool,Igreenwool,Ilightbluewool,Ilightgraywool,Ilimewool,Imagentawool,
    Iorangewool,Ipinkwool,Ipurplewool,Iredwool,Iyellowwool,Iallium,Iblueorchid,
    Icornflower,Idandelion,Ihydrangea,Iiris,Iorangetulip,Ioxeyedaisy,Ipeony,
    Iperiwinkle,Ipinklily,Ipinktulip,Ipoppy,Iredtulip,Irose,Isunflower,
    Iviolet,Iwhitelily,Iwhitetulip
};
static_assert(sizeof(placed)/sizeof(Item)==blasttile-stonebricktile);
}
Item placedItem(Tile t) {
    return t>=stonebricktile && t<blasttile ? placed[t-stonebricktile] : ITEM_COUNT;
}
Tile itemTile(Item i) {
    for(unsigned t=stonebricktile;t<blasttile;++t)
        if(placed[t-stonebricktile]==i) return Tile(t);
    return TILE_COUNT;
}
namespace {
bool fenceGround(Tile t) {
    return t == dirt || t == floorplank || t == grass || t == sand || t == obsidian || t == ornateobsidian ||
           t == rawobsidian || t==stonebricktile || t==ornatestonetile || t==whitewooltile ||
           t==redwooltile || t==bluewooltile || t==greenwooltile || t==yellowwooltile || t==blackwooltile;
}

// A foreground edit shadows an older edit at the same coordinate (last record wins).
// Keep indices stable for farm/chest anchors. Only admissible, inert construction bases can be hidden.
// A solitary fence/door/wall in an older save has no recorded substrate: never invent its contents.
int substrate(const State &s, int top) {
    if (top < 0)
        return -1;
    auto &e = s.edits[top];
    for (int n = top; n--;)
        if (s.edits[n].x == e.x && s.edits[n].y == e.y && s.edits[n].depth == e.depth)
            return n;
    return -1;
}
bool overlay(State &s, int x, int y, Tile base, Tile cover) {
    int top = findEdit(s, x, y, s.depth), below = substrate(s, top);
    if (below >= 0) {
        // Do not repurpose an unrelated anchor from a malformed/imported overlapping edit.
        if (!fenceGround(s.edits[below].tile))
            return false;
        s.edits[below].tile = base;
        s.edits[top].tile = cover;
        return true;
    }
    int needed = top < 0 ? 2 : 1;
    if (s.count + needed > MAX_EDITS)
        return false;
    if (top < 0 && !set(s, x, y, s.depth, base))
        return false;
    s.edits[s.count++] = {int16_t(x), int16_t(y), s.depth, cover};
    return true;
}
} // namespace

bool constructionOccupied(Game &g, int x, int y) {
    if (g.mob(x, y) || wizardAt(g, x, y) || knightAt(g, x, y))
        return true;
    for (unsigned i = 0; i < 4; ++i) {
        auto body = g.body(i);
        if (body.x && body.y && body.depth && *body.depth == g.s.depth && *body.x == x && *body.y == y)
            return true;
    }
    return false;
}

bool buildingItem(Item i) {
    Tile t=itemTile(i);
    return i==Iplank || i==Iplankwall || i==Iwooddoor || i==Iwoodfence ||
           i==Iobsidianbrick || i==Irawobsidian || i==Iornateobsidian ||
           i==Iobsidianwall || i==Iobsidiandoor || (t!=TILE_COUNT && !bedTile(t) && t!=tnttile);
}
Tile constructionTarget(Item i, Tile t) {
    Tile placed=itemTile(i);
    if (flowerTile(placed) && t==grass) return placed;
    if (woolTile(placed) && (t==hole || t==water)) return placed;
    if (i==Icactus && t==sand) return cactustile;
    if (t==hole || t==water || t==cloud || t==lava) {
        if (i==Iornatewood && t!=lava) return ornatewoodtile;
        if (i==Iornatestone || i==Istonebrick) return placed;
        if (i==Irawobsidian) return rawobsidian;
        if (i==Iornateobsidian) return ornateobsidian;
        if (i==Iobsidianbrick) return obsidian;
    }
    if (t==obsidian && i==Iobsidiandoor) return obsidiandoor;
    if (t==obsidian && i==Iobsidianwall) return obsidianwall;
    if (t==stonebricktile && (i==Istonewall || i==Istonedoor)) return placed;
    if ((i==Istonefence || i==Iobsidianfence) && fenceGround(t)) return placed;
    if (i == Iplank && (t == hole || t == water || t == cloud))
        return floorplank;
    if (i == Iplankwall && t == floorplank)
        return wallplank;
    if (i == Iwooddoor && t == floorplank)
        return door;
    if (i == Iwoodfence && fenceGround(t))
        return fence;
    return TILE_COUNT;
}
bool hurtDoor(bool player, int &data) {
    if (player)
        data = data == 0 ? 1 : 0;
    return false;
}
WallStrike strikeWoodWall(int data, int hit, bool creative) {
    const bool broken = creative || data + hit >= 100;
    return {broken ? 0 : data + hit, broken, broken ? 1 : 0, broken ? 3 : 0};
}
bool dismantle(Game &g,Item tool,int x,int y,Tile t) {
    auto &s=g.s;
    if(s.depth==KnightHall || !s.ground.room(2)) return false;
    Tile base=s.depth==Sky?cloud:hole;
    Item drop=placedItem(t);
    auto required=rules::Pickaxe;
    bool wall=false;
    int cost=4;
    switch(t) {
    case ornatewoodtile: required=rules::Axe; break;
    case ornatestonetile: case stonebricktile: break;
    case obsidian: drop=Iobsidianbrick;break;
    case rawobsidian: drop=Irawobsidian;break;
    case ornateobsidian: drop=Iornateobsidian;break;
    case stonewalltile: base=stonebricktile;drop=Istonebrick;wall=true;break;
    case stonedoortile: case openstonegate: base=stonebricktile;drop=Istonedoor;break;
    case obsidiandoor: case openobsidiandoor: base=obsidian;drop=Iobsidiandoor;break;
    case stonefencetile: case obsidianfencetile: {
        int below=substrate(s,findEdit(s,x,y,s.depth));
        if(below<0) return false;
        base=s.edits[below].tile;
        break;
    }
    default:
        if(woolTile(t)){required=rules::Shears;cost=3;base=hole;}
        else if(flowerTile(t)){required=rules::Shovel;cost=2;base=grass;}
        else return false;
    }
    Gear a=gear(tool);
    bool hand=tool==ITEM_COUNT && flowerTile(t);
    int stamina=s.stamina,left=0;
    if(!hand) {
        if(tool>=ITEM_COUNT || !s.items[tool] || a.t!=required) return false;
        left=rules::maxDur(a.t,a.level)-s.wear[tool];
        if(!rules::payStamina(stamina,cost-a.level,s.effects.ticks[Effects::Energy]) ||
           !rules::spend(left,false))return false;
    }
    unsigned count=1;
    if(wall) {
        int damage=s.hitX==x && s.hitY==y && s.hitD==s.depth?s.damage:0;
        damage+=rules::damage(a.level,random(s,5));
        s.hitX=x;s.hitY=y;s.hitD=s.depth;
        s.damage=damage<100?damage:0;
        count=s.damage?0:1+random(s,2);
    }
    if(count && !set(s,x,y,s.depth,base))return false;
    while(count--) {
        if(!spawnDrop(s,{drop,1,0},x,y,s.depth)) s.ground.queue(drop,1,x,y,s.depth);
    }
    if(!hand) g.finishWear(tool,left);
    s.stamina=stamina;
    g.dirty=true;
    return true;
}
bool useConstruction(Game &g, Item i) {
    auto &s = g.s;
    if (i >= ITEM_COUNT || !s.items[i] || s.depth == KnightHall)
        return false;
    int x = s.targetX(), y = s.targetY();
    if (x < -32000 || x > 32000 || y < -32000 || y > 32000 || constructionOccupied(g, x, y))
        return false;
    Tile t = g.tile(x, y, s.depth);
    if (buildingItem(i)) {
        auto to = constructionTarget(i, t);
        if (to == TILE_COUNT)
            return false;
        Plot *sprout=nullptr;
        if(to==cactustile) {
            for(auto &p:s.plots) if(!p.anchor) {sprout=&p;break;}
            if(!sprout) return false;
        }
        bool cover=to==wallplank || to==fence || to==door || to==stonedoortile || to==stonewalltile ||
                   to==stonefencetile || to==obsidianfencetile || to==obsidiandoor || to==obsidianwall;
        if (!(!cover ? set(s, x, y, s.depth, to) : overlay(s, x, y, t, to))) {
            g.notice = Notice::WorldEditLimit;
            return false;
        }
        if(sprout) *sprout={uint8_t(findEdit(s,x,y,s.depth)+1),0};
        --s.items[i];
    } else {
        auto a = gear(i);
        if (a.t != rules::Axe || !rewardRoom(s,1))
            return false;
        Tile after;
        Item drop;
        const bool wall = t == wallplank;
        if (t == floorplank) {
            after = s.depth == Sky ? cloud : hole;
            drop = Iplank;
        } else if (t == fence || t == door || t == opendoor || wall) {
            int below = substrate(s, findEdit(s, x, y, s.depth));
            if (below < 0)
                return false;
            after = s.edits[below].tile;
            if (t == fence ? !fenceGround(after) : after != floorplank)
                return false;
            drop = t == fence ? Iwoodfence : wall ? Iplank : Iwooddoor;
        } else
            return false;
        int left = rules::maxDur(a.t, a.level) - s.wear[i], stamina = s.stamina;
        if (!rules::payStamina(stamina, 4 - a.level, s.effects.ticks[Effects::Energy]) || !rules::spend(left, false))
            return false;
        // Preview rolls without spending RNG, wear or stamina on an uncommittable drop/edit.
        const auto rng = s.rng;
        int qty = 1;
        bool broken = true;
        WallStrike hit{};
        if (wall) {
            int prior = s.hitX == x && s.hitY == y && s.hitD == s.depth ? s.damage : 0;
            hit = strikeWoodWall(prior, rules::damage(a.level, random(s, 5)), false);
            broken = hit.broken;
            if (broken)
                qty = hit.minDrop + random(s, hit.maxDrop - hit.minDrop + 1);
        }
        if (broken && (s.items[drop] > 65535 - qty || !set(s, x, y, s.depth, after))) {
            s.rng = rng;
            return false;
        }
        if (wall) {
            s.hitX = x;
            s.hitY = y;
            s.hitD = s.depth;
            s.damage = hit.data;
        }
        if (broken)
            give(s, drop, qty);
        s.stamina = stamina;
        g.finishWear(i, left);
        if (!broken) {
            g.notice = Notice::Chopping;
            g.dirty = true;
            return true;
        }
    }
    g.notice = Notice::Used;
    g.dirty = true;
    return true;
}
} // namespace play
