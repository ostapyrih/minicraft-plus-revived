#include "domain/level_features.h"
#include <iostream>
using namespace world;
struct Cells {
    int shift;
};
static Tile read(void *p, int x, int y) {
    std::cout << " R" << x << "," << y;
    auto n = (x + y + static_cast<Cells *>(p)->shift) % 3;
    return n == 0 ? stairsup : n == 1 ? stairsdown : rock;
}
static void put(void *, int x, int y, Tile, int data) {
    std::cout << " W" << x << "," << y << "," << data;
}
static bool checker(Tile t, int x, int y) {
    return t == rock || ((x - y) % 2) == 0;
}
int main() {
    char k;
    int x, y, r, data, a;
    while (std::cin >> k >> x >> y >> r >> data >> a) {
        Cells cells{a};
        TileRegion region{&cells, read, put};
        if (k == 'P')
            std::cout << stairsPass(a != 0);
        else if (k == 'D')
            areaTiles(region, x, y, r, dirt, data);
        else if (k == 'B')
            areaTiles(region, x, y, r, dirt, data, a != 0);
        else if (k == 'F')
            areaTiles(region, x, y, r, dirt, data, checker);
        else
            return 2;
        std::cout << '\n';
    }
}
