#include "coop/wire.h"
#include "domain/chests.h"
#include <cstdio>
using namespace coop;
int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    Session s;
    s.open(256);
    s.g.s.items[Ichest] = 1;
    if (!s.g.useItem(Ichest))
        return 3;
    s.g.s.items[Iwood] = 2;
    s.players[0].read(s.g.s);
    uint8_t bytes[2 + KEEP_IMAGE]{};
    int n = encode(s, bytes + 2, KEEP_IMAGE);
    if (!n)
        return 4;
    bytes[0] = n & 255;
    bytes[1] = n >> 8;
    auto *f = fopen(argv[1], "wb");
    if (!f)
        return 5;
    auto ok = fwrite(bytes, sizeof bytes, 1, f);
    fclose(f);
    return ok ? 0 : 6;
}
