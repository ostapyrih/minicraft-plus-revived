#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <cstdlib>
using namespace coop;
Game g;
std::vector<Action> moves;
void key(Action a) {
    moves.push_back(a);
    if (a == Use)
        g.action();
    else
        g.move((a == Right) - (a == Left), (a == Down) - (a == Up));
}
static const char *buttonNames[] = {"", "LEFT", "RIGHT", "UP", "DOWN", "A"};
int main(int argc, char **argv) {
    if (argc == 3) {
        uint8_t bytes[MAX_IMAGE + 2];
        FILE *f = fopen(argv[2], "rb");
        assert(f);
        auto n = fread(bytes, 1, sizeof bytes, f);
        fclose(f);
        int sz = bytes[0] + 256 * bytes[1];
        View v;
        assert(n >= unsigned(sz) + 2 && decode(bytes + 2, sz, v) && v.state.recoverOnDeath);
        auto &m = v.state.graves.markers[0];
        auto &b = v.players[0];
        if (!strcmp(argv[1], "room")) {
            unsigned total = 0, winners = 0, acks = 0;
            for (auto &a : v.players) {
                std::fprintf(stderr, " player[%d,%d,depth%u,ack%u,wood%u]", a.x, a.y, a.depth, a.ack,
                             a.items[Iwood]);
                total += a.items[Iwood];
                winners += a.items[Iwood] > 0;
                acks += a.ack >= 3;
            }
            std::fprintf(stderr, "room: wood=%u winners=%u active=%u grave=%d\n", total, winners, acks,
                         m.open);
            assert(!m.open && total == 3 && winners == 1 && acks == 4);
            return 0;
        }
        if (!strcmp(argv[1], "dropped")) {
            assert(m.open && m.at.depth == IronCave && b.depth == Surface && !b.items[Iwood]);
        } else {
            assert(!m.open && b.depth == IronCave && b.items[Iwood] > 0);
        }
        return 0;
    }
    for (int pre = 0; pre < 20; pre++) {
        moves.clear();
        g.startSeeded(256);
        g.s.recoverOnDeath = true;
        for (int i = 0; i < pre; i++) {
            key(Right);
            key(Left);
        }
        key(Down);
        for (int i = 0; i < 12 && !g.s.items[Iwood]; ++i)
            key(Use);
        if (!g.s.items[Iwood])
            continue;
        int original[ITEM_COUNT];
        for (int i = 0; i < ITEM_COUNT; i++)
            original[i] = g.s.items[i];
        key(Up);
        key(Right);
        key(Use);
        if (g.s.depth != IronCave)
            continue;
        for (unsigned t = 0; t < 2000 && !g.s.graves.markers[0].open; t++)
            key(t % 2 ? Left : Right);
        auto grave = g.s.graves.markers[0];
        if (!grave.open || grave.at.depth != IronCave || g.s.depth != Surface)
            continue;
        for (auto i : g.s.items)
            assert(!i);
        size_t death = moves.size();
        key(Right);
        key(Use);
        for (unsigned t = 0; t < 48 && g.s.graves.markers[0].open && g.s.depth == IronCave; ++t) {
            if (g.s.x < grave.at.x)
                key(Right);
            else if (g.s.x > grave.at.x)
                key(Left);
            else if (g.s.y < grave.at.y)
                key(Down);
            else if (g.s.y > grave.at.y)
                key(Up);
            else {
                key(Right);
                key(Left);
            }
        }
        if (g.s.graves.markers[0].open || g.s.depth != IronCave)
            continue;
        for (unsigned i = 0; i < ITEM_COUNT; ++i)
            assert(g.s.items[i] == original[i]);
        if (argc == 2 && !strcmp(argv[1], "wasm")) {
            Session party;
            party.open(256);
            assert(party.g.startSeeded(256, 2));
            party.g.s.recoverOnDeath = true;
            auto join = [&](unsigned i) {
                assert(party.join(i, 100 + i));
                printf("JOIN %u\n", i);
            };
            auto step = [&](unsigned seat, Action op) {
                uint32_t seq = party.players[seat].ack + 1;
                assert(party.cmd(seat, seq, op));
                printf("CMD %u %u %u\n", seat, seq, op);
            };
            auto snapshot = [&]() {
                uint8_t b[MAX_IMAGE];
                int n = encode(party, b, MAX_IMAGE);
                assert(n > 0 && b[0] == 27 && b[1] == 2);
                printf("SNAP ");
                for (int j = 0; j < n; j++)
                    printf("%02x", b[j]);
                puts("");
            };
            join(0);
            for (unsigned i = 0; i < death; i++)
                step(0, moves[i]);
            assert(party.g.s.graves.markers[0].open && !party.players[0].items[Iwood]);
            snapshot();
            for (unsigned i = 1; i < 4; i++)
                join(i);
            for (Action act : {Right, Use, Left, Use})
                for (unsigned i = 0; i < 4; i++)
                    step(i, act);
            unsigned total = 0, winners = 0;
            for (auto &a : party.players) {
                total += a.items[Iwood];
                winners += a.items[Iwood] > 0;
            }
            assert(!party.g.s.graves.markers[0].open && total == 3 && winners == 1);
            snapshot();
            return 0;
        }
        for (unsigned i = 0; i < moves.size(); i++) {
            if (i == death)
                puts("#dropped");
            puts(buttonNames[moves[i]]);
        }
        fprintf(stderr,
                "Natural defeat after %zu ordinary actions; grave at %d,%d in iron; %zu total after reclaim, "
                "%u wood conserved.\n",
                death, grave.at.x, grave.at.y, moves.size(), g.s.items[Iwood]);
        return 0;
    }
    return 1;
}
