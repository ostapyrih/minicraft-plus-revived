#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    assert(s.join(0, 100) && s.join(1, 101));
    for (auto &m : s.g.s.mobs)
        m = {};
    set(s.g.s, 0, 1, Surface, grass);
    // A sheep/pig/etc may move on tick 3; low test HP permits one exact kill on tick 2.
    s.g.s.mobs[0] = {0, 1, Surface, Slime, 1};
    auto &a = s.players[0];
    a.items[Iwoodbow] = 1;
    a.items[Iarrow] = 2;
    assert(s.cmd(0, 1, Place, Iwoodbow));
    assert(a.archery.equipped == 1 && !a.archery.shot.life);
    assert(s.cmd(0, 2, Use) && a.archery.shot.life && a.items[Iarrow] == 1 && a.wear[Iwoodbow] == 1);
    s.advance(4);
    auto inFlight = a.archery.shot;
    assert(!s.cmd(0, 2, Use));
    assert(a.archery.shot.life == inFlight.life);
    assert(s.cmd(1, 1, Left) && !s.players[1].items[Islime] && a.archery.shot.life == inFlight.life);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, MAX_IMAGE);
    View v;
    assert(n && decode(bytes, n, v));
    assert(v.players[0].archery.shot.x == inFlight.x && v.players[0].archery.shot.y == inFlight.y &&
           v.players[0].archery.equipped == 1);
    s.leave(0);
    assert(s.join(3, 100) && s.cmd(3, 3, Use));
    s.advance(4);
    const unsigned slimeLoot = a.items[Islime]; assert(slimeLoot>=1 && slimeLoot<=3);
    assert(!a.archery.shot.life && !s.g.s.mobs[0].hp && a.items[Islime] == slimeLoot && !s.players[1].items[Islime] &&
           a.items[Iarrow] == 1);
    assert(!s.cmd(3, 3, Use) && a.items[Islime] == slimeLoot);
    // A solid wall removes the shot, without spending a second arrow or wearing a melee weapon.
    a.wear[Iwoodbow] = rules::maxDur(rules::Bow, 0) - 1;
    set(s.g.s, 0, 1, Surface, wallplank);
    assert(s.cmd(3, 4, Use));
    assert(!a.items[Iwoodbow] && !a.archery.equipped && a.archery.shot.life);
    assert(s.cmd(3, 5, Down));
    s.advance(8);
    assert(!a.archery.shot.life && !a.items[Iarrow] && a.items[Islime] == slimeLoot);
    // No ammo, cheap stamina, and no vertical/layer wrap.
    Game g;
    g.start(256);
    g.s.items[Iwoodbow] = 1;
    assert(g.useItem(Iwoodbow) && !g.action() && !g.s.wear[Iwoodbow] && !g.s.archery.shot.life);
    g.s.items[Iarrow] = 1;
    g.s.stamina = 1;
    assert(!g.action() && g.s.items[Iarrow] == 1);
    g.s.stamina = 10;
    g.s.x = 32000;
    g.s.dx = 1;
    g.s.dy = 0;
    assert(g.action() && g.s.archery.shot.life);
    for(int i=0;i<8;i++)g.tick();
    assert(!g.s.archery.shot.life);
    assert(arrowTile(-16) == -1 && arrowTile(-1) == -1 && arrowTile(-17) == -2);
    Archery bad{};
    bad.equipped = 7;
    assert(!validArchery(bad));
    bad = {};
    bad.shot = {0, 0, 1, 1, 0, 1, 8};
    assert(!validArchery(bad));
    // Both boss phases use the same loot granting path as melee, without a second tick.
    g.start(256);
    g.s.depth = KnightHall;
    g.s.wizard.phase = WizardPhase::Beaten;
    g.s.knight.phase = KnightPhase::Active;
    g.s.knight.hp = KnightHealth;
    damageKnight(g, 8, 1, 0, true);
    assert(g.s.knight.hp == KnightHealth && !g.s.knight.hurt);
    g.s.knight.hp = 1;
    damageKnight(g, 8, 1, 0, true);
    damageKnight(g, 8, 1, 0, true);
    assert(g.s.knight.phase == KnightPhase::Beaten && g.s.items[Iobsidianheart] == 1);
    g.s.depth = Sky;
    g.s.wizard.phase = WizardPhase::Active;
    g.s.wizard.hp = 1;
    damageWizard(g, 8, 1, 0);
    damageWizard(g, 8, 1, 0);
    assert(g.s.wizard.phase == WizardPhase::Beaten && g.s.items[Icloudore] >= 5 &&
           g.s.items[Icloudore] <= 10);
    puts("PASS registered actor shot ownership, in-flight snapshot/rejoin, one spend/drop, no ammo, "
         "breakage, wall, signed bounds and both bosses.");
}
