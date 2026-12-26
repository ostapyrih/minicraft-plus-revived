#include "domain/daylight.h"
#include "domain/game.h"
#include <iostream>
using namespace play;
int main(int argc, char **) {
    if (argc > 1) {
        WorldClock clock;
        Game game;
        game.start(256);
        unsigned ms, paused;
        while (std::cin >> ms >> paused) {
            if (!paused)
                for (auto n = clock.elapse(ms); n; --n) game.tick();
            auto day = dayAt(game.s.turn);
            std::cout << game.s.turn << " " << day.ticks << " " << int(day.phase)
                      << " " << day.pastFirst << "\n";
        }
        return 0;
    }
    int ticks, prev;
    while (std::cin >> ticks >> prev) {
        Daylight clock;
        clock.pastFirst = prev;
        setDayTime(clock, ticks);
        std::cout << clock.ticks << " " << int(clock.phase) << " " << clock.pastFirst << "\n";
    }
}
