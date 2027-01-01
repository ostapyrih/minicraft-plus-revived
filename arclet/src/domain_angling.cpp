#include "domain/game.h"
namespace play {
namespace {
// Named bindings keep the output stable even when upstream reorders loot rows.
Item inventoryItem(fishing::Catch c) {
    switch (c) {
    case fishing::Catch::rawfish:
        return Irawfish;
    case fishing::Catch::cloth:
        return Icloth;
    case fishing::Catch::leather:
        return Ileather;
    case fishing::Catch::bone:
        return Ibone;
    case fishing::Catch::slime:
        return Islime;
    case fishing::Catch::wood:
        return Iwood;
    case fishing::Catch::woodpickaxe:
        return Iwoodpickaxe;
    case fishing::Catch::woodaxe:
        return Iwoodaxe;
    case fishing::Catch::woodshovel:
        return Iwoodshovel;
    case fishing::Catch::rockpickaxe:
        return Irockpickaxe;
    case fishing::Catch::rockaxe:
        return Irockaxe;
    case fishing::Catch::rockshovel:
        return Irockshovel;
    case fishing::Catch::ironpickaxe:
        return Iironpickaxe;
    case fishing::Catch::ironaxe:
        return Iironaxe;
    case fishing::Catch::ironshovel:
        return Iironshovel;
    case fishing::Catch::goldpickaxe:
        return Igoldpickaxe;
    case fishing::Catch::goldaxe:
        return Igoldaxe;
    case fishing::Catch::goldshovel:
        return Igoldshovel;
    case fishing::Catch::gempickaxe:
        return Igempickaxe;
    case fishing::Catch::gemaxe:
        return Igemaxe;
    case fishing::Catch::gemshovel:
        return Igemshovel;
    case fishing::Catch::gunpowder:
        return Igunpowder;
    case fishing::Catch::gem:
        return Igem;
    case fishing::Catch::book:
        return Ibook;
    case fishing::Catch::goldapple:
        return Igoldapple;
    case fishing::Catch::none:
    case fishing::Catch::message0:
        return ITEM_COUNT;
    }
    return ITEM_COUNT;
}
unsigned roll(void *context, unsigned n) {
    return random(*static_cast<State *>(context), n);
}
} // namespace
int wearLimit(Item item) {
    if (item==Iwateringcan) return 1801; // Per-can content, including 1800 when full.
    // After 121+6*tier casts every possible 0..99 breaking roll is above the threshold.
    if (item >= Iwoodfishingrod && item <= Igemfishingrod)
        return 121 + 6 * (int(item) - Iwoodfishingrod);
    auto a = gear(item);
    return rules::maxDur(a.t, a.level);
}
bool useFishingRod(Game &g, Item item) {
    auto &s = g.s;
    const auto level = unsigned(item - Iwoodfishingrod);
    if (level > 3 || !s.items[item] || s.fishingLine.active)
        return false;
    unsigned casts = s.wear[item];
    if (!fishing::cast(s.fishingLine, casts, level, g.tile(s.targetX(), s.targetY(), s.depth) == water,
                       g.tile(s.x, s.y, s.depth) == water)) {
        g.notice = Notice::NeedShore;
        return false;
    }
    s.wear[item] = casts;
    g.notice = Notice::LineCast;
    if (fishing::broken(casts, level, random(s, 100))) {
        s.pack.sync(s.items,s.wear);
        s.pack.remove(item,1,true);
        --s.items[item];
        s.wear[item]=s.pack.wearOf(item);
        s.fishingLine = {};
        g.notice = Notice::RodBroken;
    }
    g.dirty = true;
    return true;
}
void tickFishing(Game &g) {
    auto &s = g.s;
    auto &line = s.fishingLine;
    if (!line.active)
        return;
    if (g.tile(s.targetX(), s.targetY(), s.depth) != water || g.tile(s.x, s.y, s.depth) == water) {
        line = {};
        return; // A moved shore or teleport cannot award a catch on dry ground.
    }
    if (line.ticks > 4) {
        line.ticks -= 4;
        return;
    } // Four desktop fishing ticks per owner turn.
    if (!rewardRoom(s,1)) return;
    auto z = fishing::reel(line, {&s, roll});
    if (z.loot != fishing::Catch::none) {
        g.resultItem = inventoryItem(z.loot);
        if (g.resultItem==Irawfish) g.award(Award::fish);
        give(s, g.resultItem, 1);
        g.notice = Notice::FishLanded;
    } else
        g.notice = z.gotAway ? Notice::FishEscaped : z.stopped ? Notice::LineEnded : Notice::LineOut;
}
} // namespace play
