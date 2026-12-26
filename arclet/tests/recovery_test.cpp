#include "coop/wire.h"
#include "domain/targets.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace coop;
namespace rec = play::recovery;
int main() {
    struct Gearbag {
        uint16_t items[ITEM_COUNT]{}, wear[ITEM_COUNT]{};
        Armor armor{};
        Lamp held = Lamp::None;
        rec::Bag bag() {
            return {items, wear, &armor, &held};
        }
    } a, b;
    rec::Ledger l{};
    rec::Position here{7, -4, IronCave};
    a.items[Iwood] = 100;
    a.items[Iironpickaxe] = 2;
    a.wear[Iironpickaxe] = 7;
    a.armor = {3, 22, 1, 11};
    assert(rec::drop(l, 1, here, a.bag()) == rec::Transfer::Done && !a.items[Iwood] && !a.armor.rank &&
           rec::valid(l));
    a.items[Iwood] = 11;
    assert(rec::drop(l, 1, here, a.bag()) == rec::Transfer::Occupied && a.items[Iwood] == 11);
    b.items[Iwood] = 65530;
    b.items[Iironpickaxe] = 1;
    b.wear[Iironpickaxe] = 4;
    b.armor = {1, 10, 0, 9};
    assert(rec::reclaim(l, 1, {7, -4, Surface}, b.bag()) == rec::Transfer::Empty);
    assert(rec::reclaim(l, 1, here, b.bag()) == rec::Transfer::Partial && b.items[Iwood] == 65535 &&
           b.wear[Iironpickaxe] == 4);
    assert(rec::reclaim(l, 1, here, b.bag()) == rec::Transfer::Full);
    assert(rec::reclaim(l, 1, here, a.bag()) == rec::Transfer::Done && a.items[Iwood] == 106 &&
           a.items[Iironpickaxe] == 2 && a.wear[Iironpickaxe] == 7 && a.armor.points == 22);
    assert(rec::reclaim(l, 1, here, b.bag()) == rec::Transfer::Empty);
    b = {};
    for (unsigned i = 0; i < rec::Entries + 1; i++)
        b.items[i] = 2;
    assert(rec::drop(l, 3, here, b.bag()) == rec::Transfer::Full && !l.markers[3].open && b.items[0] == 2);
    Session party;
    party.open(256);
    assert(party.join(0, 40) && party.join(1, 41));
    auto &g = party.g;
    g.s.recoverOnDeath = true;
    auto &guest = party.players[1];
    guest.x = 5;
    guest.y = 0;
    guest.hp = 1;
    guest.items[Iwood] = 8;
    guest.heldLamp = Lamp::Gold;
    guest.items[Igoldlantern] = 2;
    g.peers[1] = {&guest.x,           &guest.y,    &guest.depth, &guest.hp,      &guest.armor,   &guest.home,
                  &guest.fishingLine, guest.items, guest.wear,   &guest.archery, &guest.heldLamp};
    contactDamage(g, 1, 20);
    g.peers[1] = {};
    assert(guest.heldLamp == Lamp::None && g.s.graves.markers[1].held == Lamp::Gold);
    assert(guest.hp == 10 && !guest.items[Iwood] && g.s.graves.markers[1].at.x == 5 && guest.x != 5);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(party, bytes, sizeof bytes);
    View view;
    assert(n > 0 && decode(bytes, n, view) && view.state.recoverOnDeath && view.state.graves.markers[1].open);
    assert(view.state.graves.markers[1].held == Lamp::Gold);
    assert(!decode(bytes, n - 1, view)); // truncated recovery cannot silently discard the grave
    party.players[0].x = 4;
    party.players[0].y = 0;
    set(g.s, 5, 0, 0, grass);
    assert(party.cmd(0, 1, Right) && party.players[0].items[Iwood] == 8 && !g.s.graves.markers[1].open);
    assert(!party.cmd(0, 1, Right) && party.players[0].items[Iwood] == 8);
    assert(party.players[0].items[Igoldlantern] == 3 && encode(party, bytes, sizeof bytes) > 0);
    // Lamp alone, fully saturated matching stack, occupied destination hand and retry.
    a = {};
    b = {};
    l = {};
    a.held = Lamp::Iron;
    assert(rec::drop(l, 0, here, a.bag()) == rec::Transfer::Done && a.held == Lamp::None);
    b.held = Lamp::Wood;
    b.items[Iironlantern] = 65535;
    assert(rec::reclaim(l, 0, here, b.bag()) == rec::Transfer::Full && l.markers[0].held == Lamp::Iron);
    a.held = Lamp::Gold;
    a.items[Igoldlantern] = 65535;
    assert(rec::drop(l, 0, here, a.bag()) == rec::Transfer::Occupied && a.held == Lamp::Gold &&
           a.items[Igoldlantern] == 65535);
    b.held = Lamp::None;
    assert(rec::reclaim(l, 0, here, b.bag()) == rec::Transfer::Done && b.held == Lamp::Iron &&
           b.items[Iironlantern] == 65535);
    for (unsigned i = 0; i < rec::Entries + 1; i++)
        a.items[i] = 1;
    assert(rec::drop(l, 0, here, a.bag()) == rec::Transfer::Full && a.held == Lamp::Gold && a.items[0] == 1);
    // Each family with an active sprout + held lamp / village metadata keeps or drops distinctly.
    for (unsigned gen = 1; gen <= 3; gen++)
        for (bool trees : {false, true})
            for (bool graves : {false, true}) {
                Session t;
                t.open(0x100);
                if (gen > 1)
                    assert(t.g.startSeeded(0xfedcba9800000100ULL, gen));
                assert(t.join(0, 77));
                t.players[0].heldLamp = Lamp::Iron;
                if (trees) {
                    assert(set(t.g.s, 8, -8, Surface, treesapling));
                    t.g.s.plots[0] = {uint8_t(findEdit(t.g.s, 8, -8, Surface) + 1), 103};
                }
                t.g.s.recoverOnDeath = graves;
                if (graves) {
                    auto &m = t.g.s.graves.markers[0];
                    m.at = {4, 2, IronCave};
                    m.held = Lamp::Gold;
                    m.open = true;
                }
                int len = encode(t, bytes, MAX_IMAGE);
                assert(len &&
                       bytes[0] == (graves     ? RECOVERY_IMAGE
                                    : trees    ? SAPLING_IMAGE
                                    : gen == 3 ? VILLAGE_IMAGE
                                               : BASE_IMAGE) &&
                       decode(bytes, len, view));
                assert(view.state.recoverOnDeath == graves && view.state.generator == gen &&
                       view.state.fullSeed() == t.g.s.fullSeed());
                assert(view.state.graves.markers[0].open == graves && view.players[0].heldLamp == Lamp::Iron);
                assert((view.state.plots[0].data == 103) == trees);
            }
    puts("PASS opt-in death: party member drops at the death location; full/second-grave refuses without "
         "loss, two worn tools, partial reclaim, active armor, remote-position denial, cold restore, "
         "contested/replayed pickup.");
}
