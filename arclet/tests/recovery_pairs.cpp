#include "domain/recovery.h"
#include "domain/state.h"
#include <iostream>
using namespace play;
struct Carry {
    uint16_t amount[ITEM_COUNT]{}, wear[ITEM_COUNT]{};
    Armor armor{};
    recovery::Bag bag() {
        return {amount, wear, &armor};
    }
};
int main() {
    int lo, hi, b0, b1, who;
    while (std::cin >> lo >> hi >> b0 >> b1 >> who) {
        recovery::Ledger l{};
        Carry old, next;
        old.amount[Iwood] = lo;
        old.amount[Istone] = hi;
        next.amount[Iwood] = b0;
        next.amount[Istone] = b1;
        recovery::drop(l, 0, {11, -3, world::IronCave}, old.bag());
        if (who)
            recovery::reclaim(l, 0, {11, -3, world::IronCave}, next.bag());
        int a = 0, b = 0;
        for (auto &r : l.stacks)
            if (r.quantity) {
                if (r.item == Iwood)
                    a += r.quantity;
                else if (r.item == Istone)
                    b += r.quantity;
            }
        std::cout << next.amount[Iwood] << ' ' << next.amount[Istone] << ' ' << a << ' ' << b << ' '
                  << int(!l.markers[0].open) << '\n';
    }
}
