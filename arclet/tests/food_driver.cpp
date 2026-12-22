#include "domain/food.h"
#include <iostream>
using namespace play;
struct Fixture {
    unsigned roll;
};
int main() {
    int x, y;
    unsigned lo, hi, roll, n;
    while (std::cin >> x >> y >> lo >> hi >> roll >> n) {
        Item bundle[] = {Ileather, Irawbeef};
        Fixture f{roll};
        rollMobDrops(
            x, y, lo, hi, bundle, n, &f,
            [](void *ctx, unsigned bound) {
                auto v = static_cast<Fixture *>(ctx)->roll;
                std::cout << " R" << bound;
                return v % bound;
            },
            [](void *, int x, int y, const Item *ids, unsigned n) {
                std::cout << " W" << x << "," << y;
                for (unsigned j = 0; j < n; ++j)
                    std::cout << "," << (ids[j] == Ileather ? "leather" : "raw beef");
            });
        std::cout << "\n";
    }
}
