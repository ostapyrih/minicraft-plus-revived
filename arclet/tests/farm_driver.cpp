#include "domain/farming.h"
#include <iostream>
using namespace play;
struct Rng {
    unsigned a, b, calls = 0, bounds[4]{};
};
unsigned draw(void *ctx, unsigned n) {
    auto &r = *static_cast<Rng *>(ctx);
    r.bounds[r.calls] = n;
    return (r.calls++ ? r.b : r.a) % n;
}
int main() {
    char op;
    int data, wet, fields, moist, same;
    unsigned a, b;
    while (std::cin >> op >> data >> wet >> fields >> moist >> same >> a >> b) {
        Rng r{a, b};
        FarmChange g{data};
        FarmRandom f{&r, draw};
        if (op == 'F')
            g = plainFieldTick(data, wet, f);
        else if (op == 'C')
            g = cropTick(data, {bool(wet), uint8_t(fields), uint8_t(moist), uint8_t(same)}, f);
        else if (op == 'N')
            g.data = fertilization(data);
        else
            return 2;
        std::cout << g.data << ' ' << g.dirt << ' ' << g.changed;
        for (unsigned i = 0; i < r.calls; i++)
            std::cout << ' ' << r.bounds[i];
        std::cout << '\n';
    }
}
