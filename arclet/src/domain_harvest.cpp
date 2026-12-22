#include "domain/game.h"

namespace play {
bool Game::harvest(Tile t, int x, int y, int d) {
    const bool wood = t == tree, stone = t == rock || t == hardrock || t == lavastone,
               ore = t == ironore || t == goldore || t == gemore || t == lapis;
    if (!wood && !stone && !ore) {
        notice = Notice::FaceATreeOrRock;
        return false;
    }
    if (s.count >= MAX_EDITS && findEdit(s, x, y, d) < 0) {
        notice = Notice::WorldEditLimit;
        return false;
    }
    Item tool = best(wood ? rules::Axe : rules::Pickaxe);
    if (t == hardrock && tool != Igempickaxe) {
        notice = Notice::NeedGemPick;
        return false;
    }
    if (ore && tool == ITEM_COUNT) {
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
        if (!rules::payStamina(st, t == hardrock ? 2 : (wood ? 4 : ore ? 6 : 5) - a.level, false)) {
            notice = Notice::RecoveringStamina;
            tick();
            return false;
        }
        if (!rules::spend(left, false))
            return false;
        s.stamina = st;
        finishWear(tool, left);
        hit = rules::damage(a.level, random(s, 5));
    }
    if (wood || stone) {
        auto impact = t == hardrock ? rules::hardRockHurt(s.damage, hit, false, d == Surface) : wood ? rules::treeHurt(s.damage, hit, false, random(s, 100))
                           : rules::rockHurt(s.damage, hit, false, tool != ITEM_COUNT, false, random(s, 3));
        if (impact.replace >= 0 && !set(s, x, y, d, impact.replace == 0 ? grass : impact.replace == 2 ? asheddirt : dirt)) {
            notice = Notice::WorldEditLimit;
            return false;
        }
        s.damage = impact.data;
        static const Item dropItem[] = {Iapple, Iwood, Iacorn, Istone, Icoal};
        for (int i = 0; i < impact.nd; i++) {
            auto e = impact.drops[i];
            give(s, dropItem[e.id], e.min + random(s, 1 + e.max - e.min));
        }
        notice = impact.replace >= 0 ? (wood ? Notice::GotWood : Notice::GotStone)
                                     : (wood ? Notice::Chopping : Notice::Mining);
    } else {
        int h = random(s, 10);
        int drop = random(s, 2);
        auto impact = rules::oreHurt(s.damage, hit, false, false, t == gemore, h, drop);
        if (impact.replace >= 0 && !set(s, x, y, d, dirt)) {
            notice = Notice::WorldEditLimit;
            return false;
        }
        s.damage = impact.data;
        give(s, t == ironore ? Iironore : t == goldore ? Igoldore : t == lapis ? Ilapis : Igem, impact.drop);
        notice = impact.replace >= 0 ? Notice::MinedOre : Notice::Mining;
    }
    tick();
    return true;
}
} // namespace play
