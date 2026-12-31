#include "domain/construction.h"
#include "domain/game.h"

namespace play {
namespace {
bool fenceGround(Tile t) {
    return t == dirt || t == floorplank || t == grass || t == sand || t == obsidian || t == ornateobsidian ||
           t == rawobsidian;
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

bool buildingItem(Item i) { return i == Iplank || i == Iplankwall || i == Iwooddoor || i == Iwoodfence; }
Tile constructionTarget(Item i, Tile t) {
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
bool useConstruction(Game &g, Item i) {
    auto &s = g.s;
    if (i >= ITEM_COUNT || !s.items[i] || s.depth == KnightHall)
        return false;
    int x = s.x + s.dx, y = s.y + s.dy;
    if (x < -32000 || x > 32000 || y < -32000 || y > 32000 || constructionOccupied(g, x, y))
        return false;
    Tile t = g.tile(x, y, s.depth);
    if (buildingItem(i)) {
        auto to = constructionTarget(i, t);
        if (to == TILE_COUNT)
            return false;
        if (!(to == floorplank ? set(s, x, y, s.depth, to) : overlay(s, x, y, t, to))) {
            g.notice = Notice::WorldEditLimit;
            return false;
        }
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
        if (!rules::payStamina(stamina, 4 - a.level, false) || !rules::spend(left, false))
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
