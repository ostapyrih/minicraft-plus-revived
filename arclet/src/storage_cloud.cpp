#include "storage/cloud_worlds.h"

namespace persistent {
bool same(Key a, Key b) {
    return a.owner == b.owner && a.world == b.world;
}

bool Services::available() const {
    return db.current && db.replaceIfCurrent && storage.createImmutable && storage.read;
}

Services productionServices() {
    return {};
}

void u64(coop::Write &w, uint64_t v) {
    w.u32(v);
    w.u32(v >> 32);
}

uint64_t u64(coop::Read &r) {
    uint64_t a = r.u32();
    return a | (uint64_t(r.u32()) << 32);
}

int encode(const Model &m, uint8_t *p) {
    coop::Write w{p, CAP};
    w.u32(0x3144574d);
    w.u8(SCHEMA);
    u64(w, m.key.owner);
    u64(w, m.key.world);
    u64(w, m.revision);
    for (int i = 0; i < 4; i++) {
        u64(w, m.session.ids[i]);
        w.u8(m.verb[i]);
        w.u8(m.arg[i]);
    }
    int n = coop::encode(m.session, p + w.n, CAP - w.n);
    return n ? w.n + n : 0;
}

bool decode(const Manifest &head, const uint8_t *p, unsigned n, Model &out) {
    if (n > CAP || n < 69)
        return false;
    coop::Read r{p, int(n)};
    if (r.u32() != 0x3144574d || r.u8() != SCHEMA)
        return false;
    Model m;
    m.key.owner = u64(r);
    m.key.world = u64(r);
    m.revision = u64(r);
    if (!same(m.key, head.key) || m.revision != head.revision || (head.generator!=1 && !world::seeded(head.generator)))
        return false;
    for (int i = 0; i < 4; i++) {
        m.session.ids[i] = u64(r);
        m.verb[i] = r.u8();
        m.arg[i] = r.u8();
        for (int j = 0; j < i; j++)
            if (m.session.ids[i] && m.session.ids[i] == m.session.ids[j])
                return false;
    }
    View v;
    if (!r.ok || !coop::decode(p + r.pos, int(n) - r.pos, v) || v.state.fullSeed() != head.seed || v.state.generator!=head.generator)
        return false;
    m.session.rev = v.rev;
    m.session.g.s = v.state;
    m.session.g.cache.clear();
    for (int i = 0; i < 4; i++) {
        m.session.players[i] = v.players[i];
        m.session.seatMap[i] = 255;
    }
    out = m;
    return true; // new authenticated connections, not saved transient UDP seats
}

Status load(const Services &svc, Key key, Model &out) {
    if (!svc.available())
        return Status::Unavailable;
    Manifest m;
    auto s = svc.db.current(svc.db.ctx, key, m);
    if (s != Status::OK)
        return s;
    if (!same(key, m.key) || !m.revision || (m.generator!=1 && !world::seeded(m.generator)))
        return Status::Invalid;
    uint8_t data[CAP];
    unsigned n = 0;
    s = svc.storage.read(svc.storage.ctx, key, m.blob, data, CAP, n);
    if (s != Status::OK)
        return s;
    return decode(m, data, n, out) ? Status::OK : Status::Invalid;
}

Status publish(const Services &svc, const Model &next, uint64_t expected, uint64_t lease) {
    if (!svc.available())
        return Status::Unavailable;
    if (!lease || next.revision != expected + 1 || !next.revision)
        return Status::Invalid;
    uint8_t bytes[CAP];
    auto n = encode(next, bytes);
    if (!n)
        return Status::Invalid;
    Manifest m{next.key, next.revision, next.session.g.s.fullSeed(), next.session.g.s.generator, {}};
    auto st = svc.storage.createImmutable(svc.storage.ctx, next.key, bytes, n, m.blob);
    if (st != Status::OK)
        return st;
    return svc.db.replaceIfCurrent(svc.db.ctx, next.key, lease, expected, m);
}

Status create(const Services &svc, Key key, uint32_t seed, uint64_t lease, Model &out) {
    if (!key.owner || !key.world)
        return Status::Invalid;
    Model candidate;
    candidate.key = key;
    candidate.revision = 1;
    candidate.session.open(seed);
    candidate.session.join(0, key.owner);
    auto st = publish(svc, candidate, 0, lease);
    if (st == Status::OK)
        out = candidate;
    return st;
}

Status apply(const Services &svc, Model &live, uint64_t lease, unsigned seat, uint32_t seq, Action key,
             unsigned arg) {
    if (!svc.available())
        return Status::Unavailable;
    if (seat >= 4 || live.session.seatMap[seat] >= 4 || !seq)
        return Status::Denied;
    unsigned id = live.session.seatMap[seat];
    auto ack = live.session.players[id].ack;
    if (seq == ack)
        return live.verb[id] == key && live.arg[id] == arg ? Status::Replay : Status::Conflict;
    if (seq != ack + 1u || live.revision == UINT64_MAX)
        return Status::Conflict;
    Model next = live;
    if (!next.session.cmd(seat, seq, key, arg))
        return Status::Invalid;
    next.verb[id] = key;
    next.arg[id] = arg;
    next.revision++;
    auto st = publish(svc, next, live.revision, lease);
    if (st == Status::OK)
        live = next;
    return st;
}
} // namespace persistent
