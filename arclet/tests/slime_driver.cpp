#include "domain/slime.h"
#include <iostream>
using namespace play;
struct Tape {
    unsigned i = 0, v[3];
};
unsigned draw(void *ctx, unsigned n) {
    auto &r = *static_cast<Tape *>(ctx);
    std::cout << n << ":";
    return r.v[r.i++] % n;
}
int main() {
    char op;
    int f;
    Hop h;
    Tape tape{};
    while (std::cin >> op >> h.jump >> h.x >> h.y >> h.wander >> f >> tape.v[0] >> tape.v[1] >> tape.v[2]) {
        tape.i = 0;
        RandomDraw r{&tape, draw};
        if (op == 'S')
            randomizeSlime(h, f, r);
        else if (op == 'M')
            randomWalk(h, f,
                       h.jump == 9     ? 200
                       : h.jump == -19 ? 1
                                       : 40,
                       h.jump == 9     ? 20
                       : h.jump == -19 ? 0
                                       : 60,
                       r);
        else if (op == 'T')
            advanceHop(h);
        else {
            auto k = slimeDrops(Difficulty(h.x), f, r);
            std::cout << " " << k << "\n";
            continue;
        }
        std::cout << " " << h.jump << " " << h.x << " " << h.y << " " << h.wander << "\n";
    }
}
