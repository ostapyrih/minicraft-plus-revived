#include "domain/game.h"
#include <iostream>
using namespace play;
int main() {
    int hall, x, y, phase, st, count;
    while (std::cin >> hall >> x >> y >> phase >> st >> count) {
        Game g;
        g.start(256);
        g.s.depth = hall ? KnightHall : Surface;
        g.s.x = x;
        g.s.y = y;
        g.s.wizard.phase = WizardPhase::Beaten;
        g.s.knight.phase = KnightPhase(phase);
        g.s.knight.hp = phase == 2 ? 0 : KnightHealth;
        g.s.stamina = st;
        g.s.items[Iobsidianpoppet] = count;
        g.s.turn = 0;
        auto out = g.useItem(Iobsidianpoppet);
        std::cout << out << " " << int(g.s.stamina) << " " << g.s.items[Iobsidianpoppet] << " "
                  << (out ? g.s.knight.hp : 0) << " " << (out ? int(g.s.knight.x) : 0) << " "
                  << (out ? int(g.s.knight.y) : 0) << "\n";
    }
}
