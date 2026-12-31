// Produce only ordinary controller-equivalent commands for a NEW world. No mutation, injection or test mode.
#include "coop/session.h"
#include "domain/chests.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <queue>
#include <vector>
using namespace coop;
static Session host;
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
constexpr Action DIR[] = {Left, Right, Up, Down};
void act(Action a, unsigned item = 0, unsigned seat = 0) {
    unsigned seq = host.players[seat].ack + 1;
    assert(seq < 1500);
    assert(host.cmd(seat, seq, a, item));
    printf("%u %u %u %u\n", seat, seq, unsigned(a), item);
}
int recipe(Item item) {
    for (int i = 0; i < NR; i++)
        if (recipes[i].out == item)
            return i;
    return -1;
}
// Find a position on the connected surface or any reachable neighbor of a tree. The world is queried, not
// seeded.
struct Node {
    int x, y, first;
};
int route(bool treeSearch, int tx, int ty) {
    auto &g = host.g;
    std::queue<Node> q;
    enum { R = 38, W = 2 * R + 1 };
    bool seen[W][W]{};
    q.push({g.s.x, g.s.y, -1});
    if (abs(g.s.x) > R || abs(g.s.y) > R)
        return -2;
    seen[g.s.x + R][g.s.y + R] = true;
    while (!q.empty()) {
        auto n = q.front();
        q.pop();
        if (!treeSearch && n.x == tx && n.y == ty)
            return n.first;
        for (int i = 0; i < 4; i++) {
            int x = n.x + DX[i], y = n.y + DY[i];
            if (abs(x) > R || abs(y) > R)
                continue;
            Tile tile = g.tile(x, y, 0);
            if (treeSearch && tile == tree)
                return n.first < 0 ? 4 + i : n.first;
            if (seen[x + R][y + R] || !world::pass(tile, false) || g.mob(x, y))
                continue;
            seen[x + R][y + R] = true;
            q.push({x, y, n.first < 0 ? i : n.first});
        }
    }
    return -2;
}
void go(int x, int y) {
    auto &g = host.g;
    for (int i = 0; i < 240 && (g.s.x != x || g.s.y != y); i++) {
        auto step = route(false, x, y);
        if (step >= 0 && step < 4)
            act(DIR[step]);
        else
            act(Use);
    }
    assert(g.s.x == x && g.s.y == y);
}
void align(int x, int y, int dx, int dy) {
    auto &g = host.g;
    for (int j = 0; j < 20; j++) {
        go(x - dx, y - dy);
        act(dx == 1 ? Right : dx == -1 ? Left : dy == 1 ? Down : Up);
        if (g.s.x == x && g.s.y == y && g.s.dx == dx && g.s.dy == dy)
            return;
    }
    assert(false);
}
int main() {
    host.open(256);
    for (int i = 0; i < 4; i++)
        assert(host.join(i, 100 + i));
    auto &g = host.g;
    while (host.players[0].items[Iwood] < 31) {
        auto step = route(true, 0, 0);
        assert(step >= 0);
        if (step < 4) {
            act(DIR[step]);
            continue;
        }
        int d = step - 4;
        if (g.s.dx != DX[d] || g.s.dy != DY[d])
            act(DIR[d]);
        int x = g.s.x + DX[d], y = g.s.y + DY[d];
        for (int hits = 0; hits < 8 && g.tile(x, y, 0) == tree; hits++)
            act(Use);
        host.advance(36);
        puts("0 0 0 6");
        act(DIR[d]);
    }
    align(0, 0, 1, 0);
    act(Craft, recipe(Iworkbench));
    act(Place, Iworkbench);
    assert(g.tile(1, 0, 0) == workbench);
    act(Craft, recipe(Ichest));
    align(0, 0, 0, 1);
    act(Place, Ichest);
    assert(facingChest(g.s));
    act(Deposit, Iwood);
    assert(countInChest(*facingChest(g.s), Iwood) == 1);
    for (unsigned seat = 1; seat < 4; seat++)
        act(Withdraw, Iwood, seat);
    assert(host.players[1].items[Iwood] == 1 && !host.players[2].items[Iwood] &&
           !host.players[3].items[Iwood]);
    fprintf(stderr,
            "PASS: %u genuine host actions gathered wood, made + placed workbench/chest at spawn and shared "
            "one item with the three other actors.\n",
            host.players[0].ack);
}
