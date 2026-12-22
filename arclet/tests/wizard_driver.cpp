#include "domain/wizard.h"
#include <iostream>
int main() {
    int hp, hurt, removed, delay, burst, dmg, dx, dy;
    while (std::cin >> hp >> hurt >> removed >> delay >> burst >> dmg >> dx >> dy) {
        rules::Combat a{hp, hurt, -3, 2, removed != 0};
        play::wizardHurt(a, delay, burst, dmg, dx, dy);
        std::cout << a.hp << ' ' << a.hurtTime << ' ' << a.kx << ' ' << a.ky << ' ' << delay << ' ' << burst
                  << '\n';
    }
}
