#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace coop;
int main() {
    for (unsigned seed : {0u, 1u, 2u, 3u, 42u, 128u, 255u, 256u, 257u, 512u, 65537u, 1234567u}) {
        Game g;
        g.start(seed);
        assert(g.s.count == 0 && g.s.layout == 1);
        for (int z = 0; z <= 5; z++)
            for (int y = -9; y <= 8; y++)
                for (int x = -7; x <= 17; x++)
                    putchar(g.tile(x, y, z));
    }
}
