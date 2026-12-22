#include "domain/lantern.h"
#include <iostream>
using namespace play;
int main() {
    char op;
    int f, k, x, y, torch;
    while (std::cin >> op >> f >> k >> x >> y >> torch) {
        if (op == 'L')
            std::cout << lampRadius(Lamp(k));
        else if (op == 'P')
            std::cout << carriedRadius(f == 2 ? k : 0);
        else {
            Lamps lights{};
            if (f)
                lights.entries[lights.count++] = {int16_t(x), int16_t(y), 0, Lamp(k)};
            std::cout << (torch || placedLampsLight(lights, 0, 0, 0));
        }
        std::cout << "\n";
    }
}
