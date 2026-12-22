// Collect a real acorn from a tree; no map, HP, inventory or age fixture.
#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace coop;
Game g;
void move(int x, int y, const char *button) {
    puts(button);
    g.move(x, y);
}
void use() {
    puts("A");
    g.action();
}
void snapshot(const char *dir, const char *tag) {
    Session room;
    room.open(g.s.seed);
    room.g.s = g.s;
    room.players[0].read(g.s);
    uint8_t bytes[2 + KEEP_IMAGE]{};
    int n = encode(room, bytes + 2, KEEP_IMAGE);
    bytes[0] = n & 255;
    bytes[1] = n >> 8;
    auto f = fopen((std::string(dir) + "/" + tag).c_str(), "wb");
    assert(n && f && fwrite(bytes, sizeof bytes, 1, f));
    fclose(f);
    printf("@%s\n", tag);
}
int main(int argc, char **argv) {
    assert(argc == 3 || argc == 4);
    if (!strcmp(argv[1], "room-held") || !strcmp(argv[1], "room-left")) {
        uint8_t bytes[2 + KEEP_IMAGE];
        auto f = fopen(argv[2], "rb");
        assert(f && fread(bytes, sizeof bytes, 1, f));
        fclose(f);
        View v{};
        assert(decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
        bool held = !strcmp(argv[1], "room-held");
        g.s = v.state;
        for (auto ix : v.map)
            assert(ix < 4);
        const auto &h = v.players[v.map[0]], &guest = v.players[v.map[1]];
        assert(h.x == 0 && h.y == 1 && h.ack == 1 && guest.x == 0 && guest.y == (held ? 2 : 1) &&
               guest.ack == (held ? 2u : 3u));
        for (unsigned i = 2; i < 4; i++)
            assert(v.players[v.map[i]].ack == 1);
        assert(g.tile(0, 2, Surface) == (held ? treesapling : tree));
        auto *plot = plotAt(g.s, 0, 2, Surface);
        assert(held ? (plot && plot->data == 110) : !plot);
        return 0;
    }
    if (!strcmp(argv[1], "legacy")) {
        uint8_t bytes[2 + KEEP_IMAGE];
        auto f = fopen(argv[2], "rb");
        assert(f && fread(bytes, sizeof bytes, 1, f));
        fclose(f);
        View v{};
        assert(bytes[2] == BASE_IMAGE && decode(bytes + 2, bytes[0] + 256 * bytes[1], v));
        g.s = v.state;
        v.players[0].apply(g.s);
        assert(g.s.fullSeed() == 0x100000100ULL);
        assert(g.tile(0, 2, Surface) == tree && !plotAt(g.s, 0, 2, Surface));
        return 0;
    }
    assert(g.startSeeded(strtoull(argv[2], nullptr, 0), argc == 4 ? std::atoi(argv[3]) : 2));
    move(0, 1, "DOWN");
    assert(g.s.y == 1);
    for (int i = 0; i < 32 && g.tile(0, 2, Surface) == tree; i++)
        use();
    assert(g.tile(0, 2, Surface) == grass && g.s.items[Iacorn]);
    snapshot(argv[1], "grass");
    puts("B\nRIGHT");
    for (int i = 0; i < int(Iacorn); i++)
        puts("DOWN");
    puts("A\nB");
    assert(g.useItem(Iacorn) && g.tile(0, 2, Surface) == treesapling);
    snapshot(argv[1], "planted");
    move(0, 1, "DOWN");
    assert(g.s.y == 2 && g.s.x == 0);
    for (int i = 0; i < 128; i++) {
        move(-1, 0, "LEFT");
        assert(g.s.y == 2 && g.s.x == 0);
    }
    const auto *p = plotAt(g.s, 0, 2, Surface);
    assert(p && p->data == 110);
    snapshot(argv[1], "held");
    move(0, -1, "UP");
    assert(g.s.y == 1 && g.tile(0, 2, Surface) == tree && !plotAt(g.s, 0, 2, Surface));
    move(0, 1, "DOWN");
    assert(g.s.y == 1);
    auto wood = g.s.items[Iwood];
    use();
    assert(g.tile(0, 2, Surface) == tree && g.s.items[Iwood] == wood);
    for (int i = 0; i < 50 && g.tile(0, 2, Surface) == tree; i++)
        use();
    assert(g.tile(0, 2, Surface) == grass && g.s.items[Iwood] > wood);
    snapshot(argv[1], "harvest");
}
