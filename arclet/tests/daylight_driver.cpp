#include "domain/daylight.h"
#include <iostream>
using namespace play;
int main() {
    int ticks, prev;
    while (std::cin >> ticks >> prev) {
        Daylight clock;
        clock.pastFirst = prev;
        setDayTime(clock, ticks);
        std::cout << clock.ticks << " " << int(clock.phase) << " " << clock.pastFirst << "\n";
    }
}
