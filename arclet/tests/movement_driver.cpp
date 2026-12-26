#include "domain/game.h"
#include <iostream>
#include "movement_pose.h"

int main() {
    using namespace play;
    int wx, wy, length;
    while (std::cin >> wx >> wy >> length) {
        Game game{};
        game.start(256);
        auto &s = game.s;
        for (auto &mob : s.mobs) mob.hp = 0;
        // Flat cardinal lanes, no entities. The Java start is tile (0,0)'s centre.
        if (s.x || s.y || s.depth || s.steps) return 2;
        for (int i = -length; i <= length; ++i)
            if (!set(s, i, 0, 0, grass) || !set(s, 0, i, 0, grass)) return 3;
        if ((wx || wy) && !set(s, wx, wy, 0, rock)) return 4;
        for (int i = 0; i < length; ++i) {
            int dx, dy;
            if (!(std::cin >> dx >> dy)) return 5;
            bool moved = game.move(dx, dy);
            // The port currently stores whole tiles. Compare displacements in Java pixels.
            std::cout << moved << ' ' << s.x * 16 << ' ' << s.y * 16 << ' '
                      << int(s.dx) << ' ' << int(s.dy) << ' ' << int(s.steps) << ' ' << pose(s) << '\n';
        }
    }
}
