#include "domain/chests.h"
#include <iostream>
using namespace play;
int main() {
    int a, b, n;
    while (std::cin >> a >> b >> n) {
        Chest chest;
        chest.slots[0] = {Iwood, uint16_t(a), 0};
        chest.slots[1] = {Iwood, uint16_t(b), 0};
        chest.slots[2] = {Iironpickaxe, 1, 9};
        chest.slots[3] = {Iironpickaxe, 1, 0};
        Item query = n == 0 ? Iwood : n == 1 ? Iironpickaxe : n == 2 ? Istone : ITEM_COUNT;
        std::cout << countInChest(chest, query) << '\n';
    }
}
