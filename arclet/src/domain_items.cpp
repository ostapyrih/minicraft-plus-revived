#include "domain/game.h"
#include "domain/landscape.h"
#include "domain/construction.h"
#include "domain/husbandry.h"
#include "domain/food.h"
#include "domain/chests.h"
#include "domain/state.h"

namespace play {
Gear gear(Item i) {
    using namespace rules;
    switch (i) {
    case Iwoodpickaxe:
        return {Pickaxe, 0};
    case Irockpickaxe:
        return {Pickaxe, 1};
    case Iironpickaxe:
        return {Pickaxe, 2};
    case Igoldpickaxe:
        return {Pickaxe, 3};
    case Igempickaxe:
        return {Pickaxe, 4};
    case Iwoodsword:
        return {Sword, 0};
    case Irocksword:
        return {Sword, 1};
    case Iironsword:
        return {Sword, 2};
    case Igoldsword:
        return {Sword, 3};
    case Igemsword:
        return {Sword, 4};
    case Iwoodaxe:
        return {Axe, 0};
    case Irockaxe:
        return {Axe, 1};
    case Iironaxe:
        return {Axe, 2};
    case Igoldaxe:
        return {Axe, 3};
    case Igemaxe:
        return {Axe, 4};
    case Iwoodbow:
        return {Bow, 0};
    case Irockbow:
        return {Bow, 1};
    case Iironbow:
        return {Bow, 2};
    case Igoldbow:
        return {Bow, 3};
    case Igembow:
        return {Bow, 4};
    case Ishears:return {Shears,0};
    case Iironclaymore:return {Claymore,2};
    case Igoldclaymore:return {Claymore,3};
    case Igemclaymore:return {Claymore,4};
    case Irockhoe:return {Hoe,1};
    case Iironhoe:return {Hoe,2};
    case Igoldhoe:return {Hoe,3};
    case Igemhoe:return {Hoe,4};
    case Iwoodhoe: return {Hoe,0};
    case Irockshovel:return {Shovel,1};
    case Iironshovel:return {Shovel,2};
    case Igoldshovel:return {Shovel,3};
    case Igemshovel:return {Shovel,4};
    case Iwoodshovel:
        return {Shovel, 0};
    default:
        return {NoTool, 0};
    }
}

bool craftable(const State &s, const Recipe &r) {
    return s.items[r.a] >= r.qa && s.items[r.b] >= r.qb && s.items[r.c] >= r.qc && s.items[r.d] >= r.qd;
}

bool craft(State &s, const Recipe &r) {
    if (!craftable(s, r) || s.items[r.out] > 65535 - r.qty)
        return false;
    Pack next=s.pack;
    if (!next.sync(s.items,s.wear)) return false;
    Item cost[]={r.a,r.b,r.c,r.d};
    unsigned amounts[]={r.qa,r.qb,r.qc,r.qd};
    for (unsigned i=0;i<4;i++)
        if (next.remove(cost[i],amounts[i],false)) return false;
    unsigned excess=next.add(r.out,r.qty);
    // Java drops each product that cannot fit. Never spend the materials
    // unless all resulting entities can be represented.
    if (s.ground.count+excess>GroundSlots) return false;
    s.pack=next;
    for (unsigned i=0;i<4;i++) if (amounts[i]) {
        s.items[cost[i]]-=amounts[i];
        s.wear[cost[i]]=next.wearOf(cost[i]);
    }
    s.items[r.out]+=r.qty-excess;
    for (unsigned i=0;i<excess;i++) dropAt(s,{r.out,1,0});
    return true;
}

// Reserve the largest possible reward before any irreversible action.
// Existing partial stacks are a bonus. A full floor still allows bag pickups.
bool rewardRoom(State &s,unsigned stacks) {
    if (s.ground.room(stacks)) return true;
    if (!s.pack.sync(s.items,s.wear)) return false;
    unsigned free=BagSlots-s.pack.count;
    return stacks<=free || s.ground.room(stacks-free);
}

void give(State &s, Item i, int n) {
    if (n<=0) return;
    s.pack.sync(s.items,s.wear);
    unsigned extra=s.pack.add(i,unsigned(n),0,true);
    s.items[i]+=unsigned(n)-extra;
    while (extra) {
        unsigned q=extra<stackLimit(i)?extra:stackLimit(i);
        if (!dropAt(s,{i,uint8_t(q),0})) {
            if (s.ground.queue(i,extra,s.x,s.y,s.depth)) return;
            // Last resort for an exhausted deferred pool: combine only
            // identical unworn drops from this same floor and tile.
            for (unsigned j=0;j<s.ground.count && extra;j++) {
                auto &d=s.ground.entries[j];
                if (d.x!=s.x || d.y!=s.y || d.depth!=s.depth || d.stack.item!=i || d.stack.wear) continue;
                unsigned space=stackLimit(i)-d.stack.qty;
                unsigned n=space<extra?space:extra;
                d.stack.qty+=n;
                extra-=n;
            }
            return;
        }
        extra-=q;
    }
}

bool Game::station(unsigned type) {
    Tile target = type == 1 ? workbench : type == 2 ? furnacestation : type == 3 ? anvilstation : type==5 ? loomstation : type==6 ? enchanterstation : type==7 ? dyevatstation : ovenstation;
    return !type || tile(s.x + 1, s.y, s.depth) == target || tile(s.x - 1, s.y, s.depth) == target ||
           tile(s.x, s.y + 1, s.depth) == target || tile(s.x, s.y - 1, s.depth) == target;
}

Item Game::best(rules::Tool kind) const {
    if (selectedTool!=ITEM_COUNT)
        return s.items[selectedTool] && gear(selectedTool).t==kind ? selectedTool : ITEM_COUNT;
    auto &hand=s.pack.hand;
    return hand.qty && s.items[hand.item] && gear(hand.item).t==kind ? hand.item : ITEM_COUNT;
}

void Game::finishWear(Item i, int remain) {
    auto a = gear(i);
    int maximum = rules::maxDur(a.t, a.level);
    if (rules::depleted(remain, maximum)) {
        s.pack.sync(s.items,s.wear);
        s.pack.remove(i,1,true);
        --s.items[i];
        s.wear[i] = s.pack.wearOf(i);
    } else
        s.wear[i] = maximum - remain;
}

bool Game::make(unsigned i) {
    if (i >= unsigned(NR) || (recipes[i].station && !station(recipes[i].station))) {
        notice = i >= unsigned(NR)         ? Notice::NoRecipe
                 : recipes[i].station == 2 ? Notice::NeedFurnace
                 : recipes[i].station == 3 ? Notice::NeedAnvil
                 : recipes[i].station == 6 ? Notice::NeedEnchanter
                 : recipes[i].station == 5 ? Notice::NeedLoom
                 : recipes[i].station == 4 ? Notice::NeedOven
                                           : Notice::NeedWorkbench;
        return false;
    }
    if (!craft(s, recipes[i])) {
        notice = Notice::NeedMaterials;
        return false;
    }
    notice = Notice::Crafted;
    resultItem = recipes[i].out;
    switch (resultItem) {
    case Iplank: award(Award::planks); break;
    case Iworkbench: award(Award::benchmarking); break;
    case Iwooddoor: award(Award::doors); break;
    case Iboat: award(Award::boat); break;
    case Irockpickaxe: case Irockaxe: case Irocksword: case Irockbow: case Irockshovel:
        award(Award::upgrade); break;
    default: break;
    }
    dirty = true;
    return true;
}

namespace {
constexpr Item potions[]={Ispeedpotion,Ilightpotion,Iswimpotion,Ienergypotion,Iregenpotion,Ilavapotion,Ihastepotion};
constexpr uint16_t durations[]={4200,6000,4800,8400,1800,7200,4800};
bool clothing(Item id) {
    switch(id) {
    case Iregclothes: case Iredclothes: case Iblueclothes: case Igreenclothes:
    case Iyellowclothes: case Iblackclothes: case Iorangeclothes: case Ipurpleclothes: case Icyanclothes:
        return true;
    default: return false;
    }
}
int timed(Item id) {
    for(int k=0;k<Effects::Count;++k) if(potions[k]==id) return k;
    return -1;
}
}
bool Effects::active() const {
    for(auto time:ticks) if(time) return true;
    return shirt!=Iregclothes || regenTick;
}
bool Effects::valid() const {
    for(int k=0;k<Count;++k) if(ticks[k]>durations[k]) return false;
    return clothing(shirt) && regenTick<=60;
}
unsigned Effects::remaining(Item item) const {
    int k=timed(item);
    return k<0?0:ticks[k];
}
void Effects::advance(uint8_t &hp) {
    for(auto &time:ticks) if(time) --time;
    if(ticks[Regen] && ++regenTick>60) {
        regenTick=0;
        if(hp && hp<10) ++hp;
    }
}
static bool usePersonal(Game &g, Item item) {
    auto &s=g.s;
    auto &fx=s.effects;
    int k=timed(item);
    bool clothes=clothing(item);
    if (clothes && item==fx.shirt) return false;
    if (!rewardRoom(s,1)) return false;
    if (item==Iescapepotion) {
        if (s.depth==Surface) return false;
        int layer=s.depth==Sky?Surface:s.depth>=Dungeon?GemCave:s.depth-1;
        int x=s.x,y=s.y;
        if (!pass(g.tile(x,y,layer),s.items[Iboat])) {
            bool found=false;
            for(int r=1;r<=16 && !found;++r)
                for(int j=-r;j<=r && !found;++j) for(int i=-r;i<=r;++i) {
                    if(i!=r && i!=-r && j!=r && j!=-r) continue;
                    if(x+i < -32000 || x+i>32000 || y+j < -32000 || y+j>32000) continue;
                    if(pass(g.tile(x+i,y+j,layer),s.items[Iboat])) {x+=i;y+=j;found=true;break;}
                }
            if(!found)return false;
        }
        s.depth=layer; s.x=x; s.y=y; s.damage=0;
        s.fishingLine={}; s.pixelX=s.pixelY=0;
    } else if (item==Ihealthpotion) {
        unsigned hp=s.hp+5,limit=healthCeiling(s.hearts);
        s.hp=hp>limit?limit:hp;
    } else if (k>=0) fx.ticks[k]=durations[k];
    else if (!clothes) return false;
    give(s,clothes?fx.shirt:Iglassbottle,1);
    if(clothes) fx.shirt=item;
    --s.items[item];
    s.pack.sync(s.items,s.wear);
    g.dirty=true; g.notice=Notice::Used;
    return true;
}

bool Game::useItem(Item item) {
    if (itemLamp(item)!=Lamp::None)return equipLamp(*this,itemLamp(item));
    if (unsigned(item) >= ITEM_COUNT || !s.items[item])
        return false;
    if (item==Iwateringcan) return waterGround(*this,s.targetX(),s.targetY());
    if (item==Itnt) return plantCharge(*this,s.targetX(),s.targetY());
    if (dyeInFront(*this,item)) return true;
    if (clothing(item) || timed(item)>=0 || item==Ihealthpotion || item==Iescapepotion)
        return usePersonal(*this,item);
    if (item==Itotemofair) {
        if (s.depth!=Sky || s.wizard.phase==WizardPhase::Active) return false;
        int x=s.x+(s.pixelX>=0), y=s.y+(s.pixelY>=0);
        if (x>32000 || y>32000) return false;
        int st=s.stamina;
        if(!rules::payStamina(st,2,s.effects.ticks[Effects::Energy]))return false;
        bool defeated=s.wizard.defeated();
        s.wizard=Wizard{};
        enterSky(*this);
        s.wizard.beatenBefore=defeated;
        s.wizard.x=x;
        s.wizard.y=y;
        s.stamina=st; --s.items[item]; dirty=true;
        return true;
    }
    auto tool=gear(item).t;
    if (tool==rules::Shovel || tool==rules::Shears || tool==rules::Axe || tool==rules::Pickaxe) {
        int x=s.targetX(),y=s.targetY();
        if(!mob(x,y) && dismantle(*this,item,x,y,tile(x,y,s.depth))) return true;
    }
    if (buildingItem(item)) return useConstruction(*this,item);
    if (tool==rules::Axe) {
        Tile facing=tile(s.targetX(),s.targetY(),s.depth);
        if (facing==floorplank || facing==wallplank || facing==fence || facing==door || facing==opendoor)
            return useConstruction(*this,item);
    }
    if (tool==rules::Axe || tool==rules::Pickaxe || tool==rules::Sword || tool==rules::Claymore) {
        selectedTool=item;
        bool used=action();
        selectedTool=ITEM_COUNT;
        return used;
    }
    if (isLandscapeItem(item))return useLandscapeItem(*this,item);
    if (s.heldLamp!=Lamp::None && gear(item).t==rules::Bow)return false;
    if (gear(item).t == rules::Bow)
        return chooseBow(*this, gear(item).level);
    if(item>=Iwoodfishingrod && item<=Igemfishingrod)return useFishingRod(*this,item);
    if (item==Iobsidianpoppet)return summonKnightStatue(*this);
    if (item==Ishears)return shearInFront(*this);
    if (item == Iobsidianheart) {
        auto used = useHeart(s.hearts, s.hp, s.items[item], false);
        if (used != HeartUse::Used) {
            notice = Notice::HealthLimit;
            return false;
        }
        notice = Notice::Used;
        dirty = true;
        return true;
    }
    unsigned rank=item==Ileatherarmor?1:item==Isnakearmor?2:item==Iironarmor?3:item==Igoldarmor?4:item==Igemarmor?5:0;
    if(rank){
        int count=s.items[item],st=s.stamina;
        if(!equipArmor(s.armor,count,st,rank,false,s.effects.ticks[Effects::Energy]))return false;
        s.items[item]=count;s.stamina=st;notice=Notice::Used;dirty = true;return true;
    }
    if (item == Iacorn) return plantSapling(*this, s.targetX(), s.targetY());
    if(tool==rules::Hoe || item==Iwheatseeds || item==Ipotato)return useFarmItem(*this,item,s.targetX(),s.targetY());
    if (int feed = nutrition(item)) {
        int count = s.items[item], h = s.hunger, st = s.stamina;
        if (!rules::eat(count, h, st, feed, false, s.effects.ticks[Effects::Energy]))
            return false;
        s.hunger = h;
        s.stamina = st;
        s.items[item] = count;
        notice = item == Iapple ? Notice::AteApple : Notice::AteFood;
        dirty = true;
        return true;
    } else {
        Tile t = item == Ichest       ? chesttile
                 : item == Iworkbench ? workbench
                 : bedTile(itemTile(item)) ? itemTile(item)
                 : item == Iwhitebed ? whitebedtile
                 : item == Ienchanter ? enchanterstation
                 : item == Idyevat ? dyevatstation
                 : item == Iloom ? loomstation
                 : item == Ifurnace   ? furnacestation
                 : item == Ioven      ? ovenstation
                 : item == Ianvil     ? anvilstation
                 : item == Itorch     ? torch
                                      : TILE_COUNT;
        if (t == TILE_COUNT)
            return false;
        int x = s.targetX(), y = s.targetY();
        Tile old = tile(x, y, s.depth);
        if (mob(x, y) || (old != grass && old != dirt && old != sand && old != asheddirt))
            return false;
        if (t == chesttile ? !placeChest(*this, x, y) : !set(s, x, y, s.depth, t)) {
            notice = Notice::WorldEditLimit;
            return false;
        }
    }
    --s.items[item];
    notice = Notice::Used;
    dirty = true;
    return true;
}
} // namespace play
