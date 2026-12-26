#include "domain/lantern.h"
#include "domain/game.h"
namespace play {
void LightWindow::add(int x, int y, int r) {
    if (r < 1 || r > 32)
        return;
    int half = (r + 1) / 2, cx = x - left, cy = y - top;
    int x0 = cx - half < 0 ? 0 : cx - half, x1 = cx + half >= w ? w - 1 : cx + half;
    int y0 = cy - half < 0 ? 0 : cy - half, y1 = cy + half >= h ? h - 1 : cy + half;
    for (int j = y0; j <= y1 && j < 16; j++)
        for (int i = x0; i <= x1 && i < 32; i++)
            if (4 * ((i - cx) * (i - cx) + (j - cy) * (j - cy)) < r * r)
                lit[j] |= uint32_t(1) << i;
}
bool LightWindow::sees(int col, int row) const {
    return col >= 0 && col < 32 && row >= 0 && row < 16 && (lit[row] & (uint32_t(1) << col));
}
bool validLamps(const Lamps &ls) {
    if (ls.count > LampLimit)
        return false;
    for (unsigned i = 0; i < ls.count; i++) {
        auto &a = ls.entries[i];
        if (a.kind == Lamp::None || a.kind > Lamp::Gold || !world::validLayer(a.depth) || a.x < -32000 ||
            a.x > 32000 || a.y < -32000 || a.y > 32000)
            return false;
        for (unsigned j = 0; j < i; j++) {
            auto &b = ls.entries[j];
            if (a.x == b.x && a.y == b.y && a.depth == b.depth)
                return false;
        }
    }
    return true;
}
int lampAt(const Lamps &ls, int x, int y, int depth) {
    for (unsigned i = 0; i < ls.count; i++) {
        auto &a = ls.entries[i];
        if (a.x == x && a.y == y && a.depth == depth)
            return i;
    }
    return -1;
}
int lampRadius(Lamp k) {
    return k == Lamp::Gold ? 15 : k == Lamp::Iron ? 12 : k == Lamp::Wood ? 9 : 0;
}
int carriedRadius(int r) {
    return r > 5 ? r : 5;
}
bool litByLamp(int dx, int dy, Lamp k) {
    int r = lampRadius(k) - 1;
    return r > 0 && dx > -r && dx < r && dy > -r && dy < r && dx * dx + dy * dy < r * r;
}
bool placedLampsLight(const Lamps &ls, int x, int y, int depth) {
    for (unsigned i = 0; i < ls.count; i++) {
        auto &a = ls.entries[i];
        if (a.depth == depth && litByLamp(a.x - x, a.y - y, a.kind))
            return true;
    }
    return false;
}
Lamp itemLamp(Item i) {
    return i == Ilantern       ? Lamp::Wood
           : i == Iironlantern ? Lamp::Iron
           : i == Igoldlantern ? Lamp::Gold
                               : Lamp::None;
}
Item lampItem(Lamp k) {
    return k == Lamp::Wood   ? Ilantern
           : k == Lamp::Iron ? Iironlantern
           : k == Lamp::Gold ? Igoldlantern
                             : ITEM_COUNT;
}
world::Tile lampTile(Lamp k) {
    return k == Lamp::Wood ? woodlamp : k == Lamp::Iron ? ironlamp : goldlamp;
}
bool equipLamp(Game &g, Lamp k) {
    auto &s = g.s;
    Item i = lampItem(k);
    if (i == ITEM_COUNT)
        return false;
    auto old = lampItem(s.heldLamp);
    if (old != ITEM_COUNT && s.items[old] == 65535)
        return false;
    if (k == s.heldLamp) {
        ++s.items[old];
        s.heldLamp = Lamp::None;
    } else {
        if (!s.items[i])
            return false;
        if (old != ITEM_COUNT)
            ++s.items[old];
        --s.items[i];
        s.heldLamp = k;
        s.archery.equipped = 0;
    }
    g.notice = Notice::Used;
    g.dirty = true;
    return true;
}
bool placeOrTakeLamp(Game &g, int x, int y) {
    auto &s = g.s;
    auto &ls = s.lamps;
    int i = lampAt(ls, x, y, s.depth);
    if (s.heldLamp == Lamp::None) {
        if (i < 0)
            return false;
        s.heldLamp = ls.entries[i].kind;
        s.archery.equipped = 0;
        ls.entries[i] = ls.entries[--ls.count];
        ls.entries[ls.count] = {};
    } else {
        if (i >= 0 || ls.count == LampLimit || x < -32000 || x > 32000 || y < -32000 || y > 32000 ||
            g.mob(x, y) || g.s.depth == KnightHall)
            return false;
        for (unsigned p = 0; p < 4; p++) {
            auto a = g.body(p);
            if (a.x && *a.depth == s.depth && *a.x == x && *a.y == y)
                return false;
        }
        auto t = g.tile(x, y, s.depth);
        if (t != grass && t != sand && t != dirt && t != asheddirt && t != floorplank && t != cloud &&
            t != flower && t != obsidian)
            return false;
        ls.entries[ls.count++] = {int16_t(x), int16_t(y), s.depth, s.heldLamp};
        s.heldLamp = Lamp::None;
    }
    g.notice = Notice::Used;
    g.dirty = true;
    return true;
}
} // namespace play
