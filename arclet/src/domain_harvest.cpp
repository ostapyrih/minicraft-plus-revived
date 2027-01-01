#include "domain/game.h"

namespace play {
bool Game::harvest(Tile t, int x, int y, int d) {
    if(d==KnightHall)return false; // preserved arena interior
    const bool wood = t == tree, stone = t == rock || t == hardrock || t == obsidianwall || t == lavastone,
               ore = t == ironore || t == goldore || t == gemore || t == lapis;
    if (!wood && !stone && !ore) {
        notice = Notice::FaceATreeOrRock;
        return false;
    }
    Tile after = wood ? grass : t == obsidianwall ? obsidian : (t == hardrock && d != Surface) ? asheddirt : dirt;
    if (!canHarvestChange(s,x,y,d,after)) {
        notice = Notice::WorldEditLimit;
        return false;
    }
    // Reserve the largest roll before consuming stamina, durability or RNG.
    if (!s.ground.room(wood?6u:8u)) return false;
    auto loot=[&](Item id,int amount) {
        while (amount>0 && spawnDrop(s,{id,1,0},x,y,d)) --amount;
        if (amount>0) s.ground.queue(id,amount,x,y,d);
    };
    Item tool = best(wood ? rules::Axe : rules::Pickaxe);
    if (t == hardrock && tool != Igempickaxe) {
        notice = Notice::NeedGemPick;
        return false;
    }
    if (t == obsidianwall && d == GemCave && !s.wizard.defeated()) {
        notice = Notice::DungeonLocked;
        return false;
    }
    if ((ore || t == obsidianwall) && tool == ITEM_COUNT) {
        notice = Notice::NeedPickaxe;
        return false;
    }
    if (s.hitX != x || s.hitY != y || s.hitD != d) {
        s.damage = 0;
        s.hitX = x;
        s.hitY = y;
        s.hitD = d;
    }
    int hit = wood ? 4 : 2;
    if (tool != ITEM_COUNT) {
        auto a = gear(tool);
        int st = s.stamina;
        int left = rules::maxDur(a.t, a.level) - s.wear[tool];
        if (!rules::payStamina(st,
                               t == hardrock       ? 2
                               : t == obsidianwall ? 4 - a.level
                                                   : (wood  ? 4
                                                      : ore ? 6
                                                            : 5) -
                                                         a.level,
                               s.effects.ticks[Effects::Energy])) {
            notice = Notice::RecoveringStamina;
            dirty = true;
            return false;
        }
        if (!rules::spend(left, false))
            return false;
        s.stamina = st;
        finishWear(tool, left);
        hit = rules::damage(a.level, random(s, 5));
    }
    if (t == obsidianwall) {
        unsigned damage = s.damage + hit;
        if (damage >= 100) {
            if (!recordHarvestChange(s, x, y, d, obsidian))
                return false;
            loot(Iobsidianbrick, 1);
            s.damage = 0;
        } else
            s.damage = damage;
        notice = Notice::Mining;
        dirty = true;
        return true;
    }
    if (wood || stone) {
        auto impact = t == hardrock ? rules::hardRockHurt(s.damage, hit, false, d == Surface)
                      : wood ? rules::treeHurt(s.damage, hit, false, random(s, 100))
                             : rules::rockHurt(s.damage, hit, false, tool != ITEM_COUNT, false, random(s, 3));
        if (impact.replace >= 0 && !recordHarvestChange(s, x, y, d,
                                        impact.replace == 0   ? grass
                                        : impact.replace == 2 ? asheddirt
                                                              : dirt)) {
            notice = Notice::WorldEditLimit;
            return false;
        }
        s.damage = impact.data;
        if (wood && impact.replace>=0) award(Award::woodcutter);
        static const Item dropItem[] = {Iapple, Iwood, Iacorn, Istone, Icoal};
        for (int i = 0; i < impact.nd; i++) {
            auto e = impact.drops[i];
            loot(dropItem[e.id], e.min + random(s, 1 + e.max - e.min));
        }
        notice = impact.replace >= 0 ? (wood ? Notice::GotWood : Notice::GotStone)
                                     : (wood ? Notice::Chopping : Notice::Mining);
    } else {
        int h = random(s, 10);
        int drop = random(s, 2);
        auto impact = rules::oreHurt(s.damage, hit, false, false, t == gemore, h, drop);
        if (impact.replace >= 0 && !recordHarvestChange(s, x, y, d, dirt)) {
            notice = Notice::WorldEditLimit;
            return false;
        }
        s.damage = impact.data;
        if (impact.gemAchievement) award(Award::find_gem);
        loot(t == ironore ? Iironore : t == goldore ? Igoldore : t == lapis ? Ilapis : Igem, impact.drop);
        notice = impact.replace >= 0 ? Notice::MinedOre : Notice::Mining;
    }
    dirty = true;
    return true;
}
} // namespace play
