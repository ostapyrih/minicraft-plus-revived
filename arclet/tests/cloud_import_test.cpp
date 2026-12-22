#include "domain/chests.h"
#include "storage/local_import.h"
#include "fake_world_services.h"
#include <vector>

using Bytes = std::vector<uint8_t>;
using namespace coop;
static constexpr Key destination{101, 60}, anotherOwner{404, 60};
static constexpr auto confirm = LocalCopyIntent::CreateNewCopy;

static Bytes slot(const Session &s) {
    Bytes b(2 + MAX_IMAGE);
    int n = coop::encode(s, b.data() + 2, MAX_IMAGE);
    assert(n > 0);
    b[0] = n & 255;
    b[1] = n >> 8;
    return b;
}
static Status copy(const Services &api, Key dest, const Bytes &src, Model &out, uint64_t lease = 7) {
    return importLocalCopy(api, dest, lease, confirm, src.data(), src.size(), out);
}
static Session source() {
    Session s;
    s.open(0x4242);
    s.g.startSeeded(0x1234abcd00004242ULL);
    assert(s.join(0, 777)); // local-only key, must NOT reach new realm
    auto &g = s.g;
    assert(set(g.s, 3, 2, Surface, tree) && placeChest(g, 1, 1));
    g.s.x = 1;
    g.s.y = 0;
    g.s.dx = 0;
    g.s.dy = 1;
    g.s.home = {3, 4, true};
    g.s.items[Iwood] = 4;
    g.s.items[Iplank] = 5;
    s.players[0].read(g.s);
    assert(s.cmd(0, 1, Deposit, Iwood) && s.cmd(0, 2, Deposit, Iwood));
    assert(g.s.items[Iwood] == 2 && countInChest(g.s.chests[0], Iwood) == 2);
    s.rev = 47;
    s.g.s.bedVotes = 1;
    return s;
}
static void checkCopy(const Model &m, Session s) {
    assert(m.session.g.s.fullSeed()==0x1234abcd00004242ULL && m.session.g.s.generator==2);
    assert(same(m.key, destination) && m.revision == 1 && m.session.ids[0] == destination.owner);
    for (unsigned i = 0; i < 4; i++) {
        assert(m.session.seatMap[i] == 255 && !m.session.players[i].ack && !m.verb[i] && !m.arg[i]);
        if (i)
            assert(!m.session.ids[i]);
        s.seatMap[i] = 255;
        s.players[i].ack = 0;
    }
    s.g.s.bedVotes = 0;
    s.rev = 1;
    assert(slot(s) == slot(m.session)); // all serialized semantic world and character data, not just the loot
}
// Force two worker processes past the read-only preflight before EITHER may publish.
// Both see NotFound; only the real file-locked CAS can now decide the winner.
struct Gate {
    Local store;
    int arrived, proceed;
    static Status current(void *ctx, Key k, Manifest &m) {
        auto &g = *static_cast<Gate *>(ctx);
        auto st = Local::readHead(&g.store, k, m);
        if (st == Status::NotFound) {
            char b = 'r';
            assert(write(g.arrived, &b, 1) == 1 && read(g.proceed, &b, 1) == 1);
        }
        return st;
    }
    static Status replace(void *ctx, Key k, uint64_t lease, uint64_t expected, const Manifest &m) {
        return Local::cas(&static_cast<Gate *>(ctx)->store, k, lease, expected, m);
    }
};
static void competingImports(const char *root) {
    int ready[2], go[2];
    assert(pipe(ready) == 0 && pipe(go) == 0);
    constexpr Key k{111, 91};
    pid_t workers[2];
    for (int i = 0; i < 2; ++i) {
        workers[i] = fork();
        assert(workers[i] >= 0);
        if (!workers[i]) {
            close(ready[0]);
            close(go[1]);
            Gate g{{root}, ready[1], go[0]};
            auto api = g.store.api();
            api.db = {&g, Gate::current, Gate::replace};
            auto s = source();
            s.players[0].items[Iplank] = 5 + i;
            Model out;
            auto result = copy(api, k, slot(s), out);
            _exit(result == Status::OK ? 20 : result == Status::Conflict ? 21 : 22);
        }
    }
    close(ready[1]);
    close(go[0]);
    for (int i = 0; i < 2; ++i) {
        char b;
        assert(read(ready[0], &b, 1) == 1);
    }
    assert(write(go[1], "go", 2) == 2);
    close(ready[0]);
    close(go[1]);
    int winner = -1, wins = 0;
    for (int i = 0; i < 2; ++i) {
        int rc;
        assert(waitpid(workers[i], &rc, 0) == workers[i] && WIFEXITED(rc));
        if (WEXITSTATUS(rc) == 20) {
            winner = i;
            ++wins;
        } else
            assert(WEXITSTATUS(rc) == 21);
    }
    Local disk{root};
    Model visible;
    assert(wins == 1 && load(disk.api(), k, visible) == Status::OK);
    assert(visible.revision == 1 && visible.session.players[0].items[Iplank] == 5 + winner);
}
int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "reopen")) {
        Local fresh{argv[2]};
        auto api = fresh.api();
        Model m;
        assert(load(api, destination, m) == Status::OK);
        checkCopy(m, source());
        assert(m.session.join(3, destination.owner) && m.session.seatMap[3] == 0);
        assert(apply(api, m, 7, 3, 1, Withdraw, Iwood) == Status::OK);
        return 0;
    }
    char tmp[] = "/tmp/minicraft-import-XXXXXX";
    assert(mkdtemp(tmp));
    Local local{tmp};
    auto api = local.api();
    auto src = source();
    auto bytes = slot(src);
    const auto original = bytes;
    Model out;
    out.revision = 1200;
    assert(copy(productionServices(), destination, bytes, out) == Status::Unavailable);
    assert(importLocalCopy(api, destination, 7, LocalCopyIntent::None, bytes.data(), bytes.size(), out) ==
           Status::Denied);
    assert(copy(api, {0, 1}, bytes, out) == Status::Invalid &&
           copy(api, {9, 0}, bytes, out) == Status::Invalid);
    auto absent = local.dir(destination);
    assert(!fs::exists(absent));
    auto bad = bytes;
    bad[0] = 255;
    bad[1] = 255;
    assert(copy(api, destination, bad, out) == Status::Invalid);
    bad = bytes;
    bad.back() = 7;
    assert(copy(api, destination, bad, out) == Status::Invalid);
    bad = bytes;
    bad[2] = 255;
    assert(copy(api, destination, bad, out) == Status::Invalid);
    auto stranger = src;
    stranger.g.s.bedVotes = 0;
    stranger.players[1].items[Iplank] = 1;
    assert(copy(api, destination, slot(stranger), out) == Status::Denied); // old unmapped guest with loot
    stranger = src;
    assert(stranger.join(2, 551));
    assert(copy(api, destination, slot(stranger), out) == Status::Denied); // mapped but empty guest
    stranger = src;
    stranger.seatMap[0] = 255;
    stranger.seatMap[2] = 0;
    assert(copy(api, destination, slot(stranger), out) == Status::Denied); // actor zero at a nonowner seat
    assert(out.revision == 1200 && !fs::exists(absent));
    local.failCAS = true;
    assert(copy(api, destination, bytes, out) == Status::Unavailable && out.revision == 1200 &&
           load(api, destination, out) == Status::NotFound);
    local.failCAS = false;
    assert(copy(api, destination, bytes, out, 9) == Status::Denied);
    assert(load(api, destination, out) == Status::NotFound && out.revision == 1200);
    // An existing similarly named but differently owned world is never replaced.
    Model other;
    assert(create(api, anotherOwner, 3, 7, other) == Status::OK);
    assert(copy(api, anotherOwner, bytes, out) == Status::Conflict && out.revision == 1200);
    assert(copy(api, destination, bytes, out) == Status::OK);
    checkCopy(out, src);
    assert(bytes == original);
    // Post-commit retry following a lost response must not change the world or mint a new revision.
    assert(copy(api, destination, bytes, out) == Status::Conflict && out.revision == 1);
    auto pid = fork();
    assert(pid >= 0);
    if (!pid) {
        execl(argv[0], argv[0], "reopen", tmp, nullptr);
        _exit(255);
    }
    int rc;
    assert(waitpid(pid, &rc, 0) == pid && WIFEXITED(rc) && !WEXITSTATUS(rc));
    assert(copy(api, destination, bytes, out) == Status::Conflict);
    assert(load(api, destination, out) == Status::OK && out.revision == 2 &&
           out.session.players[0].items[Iwood] == 3 && countInChest(out.session.g.s.chests[0], Iwood) == 1);
    assert(out.session.join(1, destination.owner));
    assert(apply(api, out, 7, 1, 1, Withdraw, Iwood) == Status::Replay);
    assert(countInChest(out.session.g.s.chests[0], Iwood) == 1 && bytes == original);
    assert(load(api, anotherOwner, other) == Status::OK && other.session.g.s.seed == 3 &&
           other.revision == 1);
    // Older singleplayer saves with ALL seats unmapped are legitimate; bind actor 0 from the trusted owner.
    src.seatMap[0] = 255;
    src.g.s.bedVotes = 0;
    assert(copy(api, {707, 61}, slot(src), out) == Status::OK && out.session.ids[0] == 707 &&
           out.session.players[0].items[Iplank] == 5);
    competingImports(tmp);
    fs::remove_all(tmp);
    puts("PASS approved fresh copy; exact gameplay state, no transport state; rejected anonymous guests or "
         "nonowner seat; failed CAS and lease, exactly one concurrent creator, duplicate and fresh-process "
         "restart; independent owner, original bytes unchanged. No live cloud.");
}
